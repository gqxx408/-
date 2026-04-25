#include "network.h"
#include "game.h"
#include <iostream>
#include <cstring>
#include <thread>
#include <chrono>

// ==================== NetworkManager ====================

NetworkManager::NetworkManager() : initialized(false), messageCallback(nullptr) {
#ifdef _WIN32
    memset(&wsaData, 0, sizeof(wsaData));
#endif
}

NetworkManager::~NetworkManager() {
    shutdown();
}

bool NetworkManager::initialize() {
    if (initialized) return true;

#ifdef _WIN32
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        lastError = "WSAStartup failed: " + std::to_string(result);
        return false;
    }
#endif

    initialized = true;
    return true;
}

void NetworkManager::shutdown() {
    if (!initialized) return;

#ifdef _WIN32
    WSACleanup();
#endif

    initialized = false;
}

bool NetworkManager::setNonBlocking(SocketType socket) {
#ifdef _WIN32
    u_long mode = 1;
    return ioctlsocket(socket, FIONBIO, &mode) == 0;
#else
    int flags = fcntl(socket, F_GETFL, 0);
    return fcntl(socket, F_SETFL, flags | O_NONBLOCK) != -1;
#endif
}

bool NetworkManager::sendMessage(SocketType socket, const NetworkMessage& msg) {
    if (socket == SOCKET_INVALID) return false;

    // 发送头部
    int sent = send(socket, reinterpret_cast<const char*>(&msg.header), sizeof(msg.header), 0);
    if (sent != sizeof(msg.header)) {
        return false;
    }

    // 发送数据
    if (!msg.data.empty()) {
        sent = send(socket, reinterpret_cast<const char*>(msg.data.data()), msg.data.size(), 0);
        if (sent != static_cast<int>(msg.data.size())) {
            return false;
        }
    }

    return true;
}

bool NetworkManager::receiveMessage(SocketType socket, NetworkMessage& msg) {
    if (socket == SOCKET_INVALID) return false;

    // 接收头部
    int received = recv(socket, reinterpret_cast<char*>(&msg.header), sizeof(msg.header), 0);
    if (received <= 0) {
        return false;
    }
    if (received != sizeof(msg.header)) {
        return false;
    }

    // 接收数据
    if (msg.header.size > 0) {
        msg.data.resize(msg.header.size);
        received = recv(socket, reinterpret_cast<char*>(msg.data.data()), msg.header.size, 0);
        if (received != static_cast<int>(msg.header.size)) {
            return false;
        }
    }

    return true;
}

void NetworkManager::setMessageCallback(std::function<void(const NetworkMessage&)> callback) {
    messageCallback = callback;
}

std::string NetworkManager::getLastError() const {
    return lastError;
}

// ==================== ServerManager ====================

ServerManager::ServerManager()
    : serverSocket(SOCKET_INVALID), maxPlayers(200), running(false), serverPort(0) {
}

ServerManager::~ServerManager() {
    stopServer();
}

bool ServerManager::startServer(uint16_t port) {
    if (!initialize()) {
        return false;
    }

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == SOCKET_INVALID) {
        lastError = "Failed to create server socket";
        return false;
    }

    // 允许地址重用
    int opt = 1;
#ifdef _WIN32
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));
#else
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

    sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);

    if (bind(serverSocket, reinterpret_cast<sockaddr*>(&serverAddr), sizeof(serverAddr)) != 0) {
        lastError = "Failed to bind server socket";
#ifdef _WIN32
        closesocket(serverSocket);
#else
        ::close(serverSocket);
#endif
        serverSocket = SOCKET_INVALID;
        return false;
    }

    if (listen(serverSocket, SOMAXCONN) != 0) {
        lastError = "Failed to listen on server socket";
#ifdef _WIN32
        closesocket(serverSocket);
#else
        ::close(serverSocket);
#endif
        serverSocket = SOCKET_INVALID;
        return false;
    }

    setNonBlocking(serverSocket);

    serverPort = port;
    running = true;

    std::cout << "服务器启动成功，端口: " << port << std::endl;
    std::cout << "最大玩家数: " << maxPlayers << std::endl;

    return true;
}

void ServerManager::stopServer() {
    running = false;

    // 断开所有玩家
    for (auto& player : players) {
        if (player.socket != SOCKET_INVALID) {
#ifdef _WIN32
            closesocket(player.socket);
#else
            ::close(player.socket);
#endif
        }
    }
    players.clear();

    if (serverSocket != SOCKET_INVALID) {
#ifdef _WIN32
        closesocket(serverSocket);
#else
        ::close(serverSocket);
#endif
        serverSocket = SOCKET_INVALID;
    }

    std::cout << "服务器已停止" << std::endl;
}

void ServerManager::acceptConnections() {
    if (!running || serverSocket == SOCKET_INVALID) return;

    if (players.size() >= maxPlayers) return;

    sockaddr_in clientAddr;
#ifdef _WIN32
    int addrLen = sizeof(clientAddr);
#else
    socklen_t addrLen = sizeof(clientAddr);
#endif

    SocketType clientSocket = accept(serverSocket, reinterpret_cast<sockaddr*>(&clientAddr), &addrLen);
    if (clientSocket == SOCKET_INVALID) {
        return; // 没有新连接
    }

    setNonBlocking(clientSocket);

    NetworkPlayer newPlayer;
    newPlayer.id = static_cast<int>(players.size());
    newPlayer.name = "Player" + std::to_string(newPlayer.id);
    newPlayer.socket = clientSocket;
    newPlayer.connected = true;
    newPlayer.lastPing = static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());

    players.push_back(newPlayer);

    std::cout << "玩家 " << newPlayer.name << " 已连接 (ID: " << newPlayer.id << ")" << std::endl;
    std::cout << "当前玩家数: " << players.size() << "/" << maxPlayers << std::endl;

    // 发送连接确认
    NetworkMessage msg;
    msg.header.type = NetMessageType::CONNECT;
    msg.header.size = sizeof(int);
    msg.header.playerId = newPlayer.id;
    msg.header.timestamp = newPlayer.lastPing;
    msg.data.resize(sizeof(int));
    memcpy(msg.data.data(), &newPlayer.id, sizeof(int));
    sendMessage(clientSocket, msg);
}

void ServerManager::processClientMessages() {
    for (auto& player : players) {
        if (!player.connected || player.socket == SOCKET_INVALID) continue;

        NetworkMessage msg;
        while (receiveMessage(player.socket, msg)) {
            msg.header.playerId = player.id;
            handleClientMessage(msg, player.socket);

            if (messageCallback) {
                messageCallback(msg);
            }
        }
    }
}

void ServerManager::handleClientMessage(const NetworkMessage& msg, SocketType clientSocket) {
    switch (msg.header.type) {
        case NetMessageType::DISCONNECT:
            for (auto& player : players) {
                if (player.socket == clientSocket) {
                    player.connected = false;
                    std::cout << "玩家 " << player.name << " 断开连接" << std::endl;
                    break;
                }
            }
            break;

        case NetMessageType::BUILD_FACTORY:
        case NetMessageType::BUILD_BRIDGE:
        case NetMessageType::ATTACK_ISLAND:
        case NetMessageType::DESTROY_BRIDGE:
            // 转发给其他玩家
            for (const auto& player : players) {
                if (player.connected && player.socket != clientSocket) {
                    sendMessage(player.socket, msg);
                }
            }
            break;

        case NetMessageType::CHAT_MESSAGE:
            // 广播聊天消息
            broadcastMessage(msg);
            break;

        default:
            break;
    }
}

bool ServerManager::broadcastMessage(const NetworkMessage& msg) {
    bool success = true;
    for (const auto& player : players) {
        if (player.connected && player.socket != SOCKET_INVALID) {
            if (!sendMessage(player.socket, msg)) {
                success = false;
            }
        }
    }
    return success;
}

void ServerManager::disconnectPlayer(int playerId) {
    for (auto& player : players) {
        if (player.id == playerId) {
            player.connected = false;
            if (player.socket != SOCKET_INVALID) {
#ifdef _WIN32
                closesocket(player.socket);
#else
                ::close(player.socket);
#endif
                player.socket = SOCKET_INVALID;
            }

            // 通知其他玩家
            NetworkMessage msg;
            msg.header.type = NetMessageType::PLAYER_LEAVE;
            msg.header.size = sizeof(int);
            msg.header.playerId = playerId;
            broadcastMessage(msg);

            std::cout << "玩家 " << player.name << " 已被断开" << std::endl;
            break;
        }
    }
}

void ServerManager::broadcastGameState(Game* game) {
    if (!game) return;

    // 简化版：只发送关键游戏状态
    NetworkMessage msg;
    msg.header.type = NetMessageType::GAME_STATE;
    msg.header.playerId = 0;
    msg.header.timestamp = static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());

    // 序列化游戏状态（简化）
    // 实际实现需要更完整的序列化
    msg.data.resize(sizeof(int) * 3);
    int currentLevel = game->getCurrentLevel();
    int totalLevels = game->getTotalLevels();
    int islandCount = static_cast<int>(game->getIslands().size());

    memcpy(msg.data.data(), &currentLevel, sizeof(int));
    memcpy(msg.data.data() + sizeof(int), &totalLevels, sizeof(int));
    memcpy(msg.data.data() + sizeof(int) * 2, &islandCount, sizeof(int));

    msg.header.size = msg.data.size();
    broadcastMessage(msg);
}

void ServerManager::update(Game* game) {
    if (!running) return;

    acceptConnections();
    processClientMessages();

    // 定期广播游戏状态
    static auto lastBroadcast = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();
    if (std::chrono::duration_cast<std::chrono::seconds>(now - lastBroadcast).count() >= 1) {
        broadcastGameState(game);
        lastBroadcast = now;
    }
}

// ==================== ClientManager ====================

ClientManager::ClientManager()
    : serverSocket(SOCKET_INVALID), connected(false), playerId(-1), serverPort(0) {
}

ClientManager::~ClientManager() {
    disconnect();
}

bool ClientManager::connectToServer(const std::string& ip, uint16_t port) {
    if (!initialize()) {
        return false;
    }

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == SOCKET_INVALID) {
        lastError = "Failed to create client socket";
        return false;
    }

    sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);

    safe_inet_pton(AF_INET, ip.c_str(), &serverAddr.sin_addr);

    if (connect(serverSocket, reinterpret_cast<sockaddr*>(&serverAddr), sizeof(serverAddr)) != 0) {
        lastError = "Failed to connect to server";
#ifdef _WIN32
        closesocket(serverSocket);
#else
        ::close(serverSocket);
#endif
        serverSocket = SOCKET_INVALID;
        return false;
    }

    setNonBlocking(serverSocket);

    serverIP = ip;
    serverPort = port;
    connected = true;

    std::cout << "已连接到服务器 " << ip << ":" << port << std::endl;

    // 等待服务器分配ID
    NetworkMessage msg;
    auto start = std::chrono::steady_clock::now();
    while (std::chrono::duration_cast<std::chrono::seconds>(
               std::chrono::steady_clock::now() - start).count() < 5) {
        if (receiveMessage(serverSocket, msg)) {
            if (msg.header.type == NetMessageType::CONNECT) {
                playerId = msg.header.playerId;
                std::cout << "分配的玩家ID: " << playerId << std::endl;
                break;
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    return connected;
}

void ClientManager::disconnect() {
    if (connected && serverSocket != SOCKET_INVALID) {
        NetworkMessage msg;
        msg.header.type = NetMessageType::DISCONNECT;
        msg.header.size = 0;
        msg.header.playerId = playerId;
        sendMessage(serverSocket, msg);

#ifdef _WIN32
        closesocket(serverSocket);
#else
        ::close(serverSocket);
#endif
        serverSocket = SOCKET_INVALID;
    }

    connected = false;
    playerId = -1;
    std::cout << "已断开与服务器的连接" << std::endl;
}

bool ClientManager::sendPlayerAction(NetMessageType action, const std::vector<uint8_t>& data) {
    if (!connected || serverSocket == SOCKET_INVALID) return false;

    NetworkMessage msg;
    msg.header.type = action;
    msg.header.size = data.size();
    msg.header.playerId = playerId;
    msg.header.timestamp = static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
    msg.data = data;

    return sendMessage(serverSocket, msg);
}

bool ClientManager::sendTaxRate(float taxRate) {
    if (!connected || serverSocket == SOCKET_INVALID) return false;

    NetworkMessage msg;
    msg.header.type = NetMessageType::SET_TAX_RATE;
    msg.header.size = sizeof(float);
    msg.header.playerId = playerId;
    msg.header.timestamp = static_cast<uint32_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
    msg.data.resize(sizeof(float));
    memcpy(msg.data.data(), &taxRate, sizeof(float));

    return sendMessage(serverSocket, msg);
}

void ClientManager::processServerMessages() {
    if (!connected || serverSocket == SOCKET_INVALID) return;

    NetworkMessage msg;
    while (receiveMessage(serverSocket, msg)) {
        handleServerMessage(msg);

        if (messageCallback) {
            messageCallback(msg);
        }
    }
}

void ClientManager::handleServerMessage(const NetworkMessage& msg) {
    switch (msg.header.type) {
        case NetMessageType::GAME_STATE:
            // 更新游戏状态
            break;

        case NetMessageType::PLAYER_JOIN:
            std::cout << "玩家 " << msg.header.playerId << " 加入游戏" << std::endl;
            break;

        case NetMessageType::PLAYER_LEAVE:
            std::cout << "玩家 " << msg.header.playerId << " 离开游戏" << std::endl;
            break;

        case NetMessageType::CHAT_MESSAGE:
            if (!msg.data.empty()) {
                std::string chatMsg(reinterpret_cast<const char*>(msg.data.data()), msg.data.size());
                std::cout << "[聊天] " << chatMsg << std::endl;
            }
            break;

        case NetMessageType::GAME_OVER:
            std::cout << "游戏结束！" << std::endl;
            break;

        default:
            break;
    }
}

void ClientManager::update() {
    if (!connected) return;
    processServerMessages();
}
