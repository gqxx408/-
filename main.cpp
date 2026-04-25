#include "game.h"
#include "island.h"
#include "player.h"
#include "renderer.h"
#include "factory.h"
#include "bridge.h"
#include <iostream>
#include <string>
#include <memory>
#include <cstdio>
#include <windows.h>

Game* game = nullptr;
Renderer* renderer = nullptr;
int selectedIsland = 0;
bool mouseDrag = false;
bool rightDrag = false;
double lastMX = 0, lastMY = 0;

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    (void)scancode; (void)mods;
    if (action != GLFW_PRESS) return;
    Player* hp = game->getHumanPlayer();
    if (!hp) return;
    switch (key) {
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(window, GLFW_TRUE);
            break;
        case GLFW_KEY_SPACE:
            if (game->isGameOver() && game->hasWinner()) {
                game->nextLevel();
            }
            break;
        case GLFW_KEY_TAB:
            selectedIsland = (selectedIsland + 1) % (int)game->getIslands().size();
            break;
        case GLFW_KEY_1: {
            auto isl = game->getIslands()[selectedIsland];
            if (isl->getOwner() == hp) {
                if (game->buildFactory(hp, isl, FactoryType::COMPANY))
                    std::cout << "建造公司成功! 花费200金币" << std::endl;
                else std::cout << "金币不足!" << std::endl;
            }
            break;
        }
        case GLFW_KEY_2: {
            auto isl = game->getIslands()[selectedIsland];
            if (isl->getOwner() == hp) {
                if (game->buildFactory(hp, isl, FactoryType::IRON_FACTORY))
                    std::cout << "建造炼铁厂成功! 花费400金币" << std::endl;
                else std::cout << "金币不足!" << std::endl;
            }
            break;
        }
        case GLFW_KEY_3: {
            auto isl = game->getIslands()[selectedIsland];
            if (isl->getOwner() == hp) {
                if (game->buildFactory(hp, isl, FactoryType::MILITARY_FACTORY))
                    std::cout << "建造军工厂成功! 花费600金币" << std::endl;
                else std::cout << "金币不足!" << std::endl;
            }
            break;
        }
        case GLFW_KEY_4: {
            auto isl = game->getIslands()[selectedIsland];
            if (isl->getOwner() == hp) {
                if (game->buildFactory(hp, isl, FactoryType::AIRCRAFT_FACTORY))
                    std::cout << "建造飞机厂成功! 花费800金币" << std::endl;
                else std::cout << "金币不足!" << std::endl;
            }
            break;
        }
        case GLFW_KEY_5: {
            auto isl = game->getIslands()[selectedIsland];
            if (isl->getOwner() == hp) {
                if (game->buildFactory(hp, isl, FactoryType::BOMB_FACTORY))
                    std::cout << "建造炸弹厂成功! 花费1000金币" << std::endl;
                else std::cout << "金币不足!" << std::endl;
            }
            break;
        }
        case GLFW_KEY_6: {
            auto isl = game->getIslands()[selectedIsland];
            if (isl->getOwner() == hp) {
                if (game->buildFactory(hp, isl, FactoryType::BARRACKS))
                    std::cout << "建造兵营成功! 花费500金币" << std::endl;
                else std::cout << "金币不足!" << std::endl;
            }
            break;
        }
        case GLFW_KEY_A: {
            auto isl = game->getIslands()[selectedIsland];
            if (isl->getOwner() != hp) {
                if (game->attackIsland(hp, isl))
                    std::cout << "攻占岛屿成功!" << std::endl;
                else std::cout << "军事力量不足，攻击失败!" << std::endl;
            }
            break;
        }
        case GLFW_KEY_B: {
            auto isl = game->getIslands()[selectedIsland];
            auto nearest = game->findNearestIsland(isl->getPosition(), isl);
            if (nearest && nearest->getOwner() == hp) {
                if (game->buildBridge(hp, isl, nearest))
                    std::cout << "建造桥梁成功!" << std::endl;
                else std::cout << "金币不足!" << std::endl;
            }
            break;
        }
        case GLFW_KEY_T: {
            float r = hp->getTaxRate() + 0.05f;
            if (r > 1.0f) r = 1.0f;
            game->setPlayerTaxRate(hp, r);
            std::cout << "税率: " << (int)(r * 100) << "%" << std::endl;
            break;
        }
        case GLFW_KEY_Y: {
            float r = hp->getTaxRate() - 0.05f;
            if (r < 0.0f) r = 0.0f;
            game->setPlayerTaxRate(hp, r);
            std::cout << "税率: " << (int)(r * 100) << "%" << std::endl;
            break;
        }
        case GLFW_KEY_D:
            for (auto& b : game->getBridges()) {
                if (!b->isDestroyed()) {
                    game->destroyBridge(b);
                    std::cout << "桥梁已摧毁!" << std::endl;
                    break;
                }
            }
            break;
    }
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    (void)mods;
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            mouseDrag = true;
            glfwGetCursorPos(window, &lastMX, &lastMY);
        } else if (action == GLFW_RELEASE) {
            mouseDrag = false;
        }
    } else if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        if (action == GLFW_PRESS) {
            rightDrag = true;
            glfwGetCursorPos(window, &lastMX, &lastMY);
        } else if (action == GLFW_RELEASE) {
            rightDrag = false;
        }
    }
}

void cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    if (mouseDrag) {
        renderer->rotateCamera((float)(xpos - lastMX), (float)(ypos - lastMY));
        lastMX = xpos; lastMY = ypos;
    } else if (rightDrag) {
        renderer->panCamera((float)(xpos - lastMX), (float)(ypos - lastMY));
        lastMX = xpos; lastMY = ypos;
    }
}

void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    (void)window; (void)xoffset;
    renderer->zoomCamera((float)yoffset);
}

int selectDifficulty() {
    printf("\n========================================\n");
    printf("         抢领土 3D 游戏\n");
    printf("========================================\n");
    printf("  1. 新手  (20关)\n");
    printf("  2. 中等  (40关)\n");
    printf("  3. 困难  (60关)\n");
    printf("  4. 地狱  (70关)\n");
    printf("========================================\n");
    printf("请选择难度 (1-4): ");
    int c; scanf("%d", &c);
    switch (c) {
        case 1: return 0;
        case 2: return 1;
        case 3: return 2;
        case 4: return 3;
        default: return 0;
    }
}

int main(int argc, char** argv) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    
    int diff = selectDifficulty();
    Difficulty d = (Difficulty)diff;
    int totalLvl = 20;
    switch (d) {
        case Difficulty::BEGINNER: totalLvl = 20; break;
        case Difficulty::MEDIUM: totalLvl = 40; break;
        case Difficulty::HARD: totalLvl = 60; break;
        case Difficulty::HELL: totalLvl = 70; break;
    }
    
    printf("难度: %d, 总关卡: %d\n", (int)d, totalLvl);
    
    game = new Game(d, 1, true);
    if (!game->initialize()) {
        std::cerr << "游戏初始化失败!" << std::endl;
        delete game;
        return -1;
    }
    
    renderer = new Renderer(1280, 720, "抢领土 3D");
    if (!renderer->init()) {
        std::cerr << "渲染器初始化失败!" << std::endl;
        delete game;
        delete renderer;
        return -1;
    }
    
    glfwSetKeyCallback(renderer->getWindow(), keyCallback);
    glfwSetMouseButtonCallback(renderer->getWindow(), mouseButtonCallback);
    glfwSetCursorPosCallback(renderer->getWindow(), cursorPosCallback);
    glfwSetScrollCallback(renderer->getWindow(), scrollCallback);
    
    renderer->setCameraAngles(0.5f, 0.7f);
    renderer->setCameraDistance(130.0f);
    
    double lastTime = glfwGetTime();
    double fpsTimer = 0;
    int frameCount = 0;
    
    printf("\n操作说明:\n");
    printf("  鼠标左键拖拽 - 旋转视角\n");
    printf("  鼠标右键拖拽 - 平移视角\n");
    printf("  滚轮 - 缩放\n");
    printf("  TAB - 切换选中岛屿\n");
    printf("  1-6 - 建造工厂 (公司/炼铁厂/军工厂/飞机厂/炸弹厂/兵营)\n");
    printf("  A - 攻击选中的岛屿\n");
    printf("  B - 在最近岛屿间建桥\n");
    printf("  D - 摧毁桥梁\n");
    printf("  T/Y - 提高/降低税率\n");
    printf("  空格 - 下一关 (通关后)\n");
    printf("  ESC - 退出\n\n");
    
    while (!renderer->shouldClose()) {
        double now = glfwGetTime();
        float dt = (float)(now - lastTime);
        lastTime = now;
        
        frameCount++;
        fpsTimer += dt;
        if (fpsTimer >= 1.0) {
            renderer->setFPS((float)frameCount);
            std::string title = "抢领土 3D - FPS:" + std::to_string(frameCount) +
                " - 关卡:" + std::to_string(game->getLevel()) + "/" + std::to_string(game->getTotalLevels());
            glfwSetWindowTitle(renderer->getWindow(), title.c_str());
            frameCount = 0;
            fpsTimer = 0;
        }
        
        game->update(dt);
        renderer->renderGame(game);
        renderer->pollEvents();
    }
    
    delete game;
    delete renderer;
    printf("\n游戏结束，感谢游玩!\n");
    return 0;
}
