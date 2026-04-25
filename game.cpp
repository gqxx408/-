#include "game.h"
#include "player.h"
#include "island.h"
#include "bridge.h"
#include "factory.h"
#include <cmath>
#include <algorithm>
#include <random>
#include <iostream>

Game::Game(Difficulty difficulty, int level, bool isSinglePlayer)
    : difficulty(difficulty), currentLevel(level), singlePlayer(isSinglePlayer),
      gameOver(false), hasWinner_(false), winner(nullptr),
      nextIslandId(0), nextBridgeId(0), nextFactoryId(0),
      resourceTimer(0), taxTimer(0) {
    
    switch (difficulty) {
        case Difficulty::BEGINNER: totalLevels = 20; break;
        case Difficulty::MEDIUM:   totalLevels = 40; break;
        case Difficulty::HARD:     totalLevels = 60; break;
        case Difficulty::HELL:     totalLevels = 70; break;
        default: totalLevels = 20; break;
    }
    if (currentLevel < 1) currentLevel = 1;
    if (currentLevel > totalLevels) currentLevel = totalLevels;
}

bool Game::initialize() {
    createPlayers();
    generateNewMap();
    return true;
}

void Game::update(float deltaTime) {
    if (gameOver) return;
    
    resourceTimer += deltaTime;
    taxTimer += deltaTime;
    
    if (resourceTimer >= 5.0f) {
        processResourceIncome();
        resourceTimer = 0.0f;
    }
    
    if (taxTimer >= 10.0f) {
        collectTaxes();
        taxTimer = 0.0f;
    }
    
    for (auto& player : players) {
        if (!player->isDefeated() && player->getIslands().empty()) {
            player->setDefeated(true);
        }
    }
    
    int aliveCount = 0;
    Player* lastAlive = nullptr;
    for (auto& player : players) {
        if (!player->isDefeated()) {
            aliveCount++;
            lastAlive = player.get();
        }
    }
    
    if (aliveCount <= 1) {
        gameOver = true;
        hasWinner_ = (lastAlive != nullptr);
        winner = lastAlive;
    }
}

void Game::createPlayers() {
    players.clear();
    
    auto human = std::make_shared<Player>(0, "玩家", true);
    players.push_back(human);
    
    int aiCount = 3;
    const char* aiNames[] = { "电脑1", "电脑2", "电脑3" };
    for (int i = 0; i < aiCount; i++) {
        auto ai = std::make_shared<Player>(i + 1, aiNames[i], false);
        players.push_back(ai);
    }
}

void Game::generateNewMap() {
    islands.clear();
    bridges.clear();
    createIslands();
    assignInitialIslands();
    populateResources();
}

void Game::createIslands() {
    islands.clear();
    
    std::mt19937 gen(42 + currentLevel);
    std::uniform_real_distribution<float> posDist(-80.0f, 80.0f);
    
    for (int i = 0; i < 50; i++) {
        Vec3 pos(posDist(gen), 0.0f, posDist(gen));
        auto island = std::make_shared<Island>(getNextIslandId(), pos);
        islands.push_back(island);
    }
}

void Game::assignInitialIslands() {
    std::mt19937 gen(42);
    std::shuffle(islands.begin(), islands.end(), gen);
    
    for (size_t i = 0; i < islands.size() && i < players.size(); i++) {
        players[i]->addIsland(islands[i]);
    }
}

void Game::populateResources() {
    std::mt19937 gen(42 + currentLevel);
    std::uniform_real_distribution<float> rand(0.0f, 1.0f);
    
    ResourceType allTypes[] = {
        ResourceType::OIL, ResourceType::IRON, ResourceType::GOLD,
        ResourceType::COAL, ResourceType::URANIUM, ResourceType::RARE_EARTH
    };
    
    for (auto& island : islands) {
        int numResources = 1 + (int)(rand(gen) * 4);
        for (int r = 0; r < numResources; r++) {
            ResourceType type = allTypes[(int)(rand(gen) * 6)];
            int amount = 20 + (int)(rand(gen) * 80);
            island->addResource(type, amount);
        }
    }
}

Player* Game::getHumanPlayer() const {
    for (auto& p : players) {
        if (p->isHumanPlayer()) return p.get();
    }
    return nullptr;
}

bool Game::buildFactory(Player* player, std::shared_ptr<Island> island, FactoryType type) {
    if (!player || !island || island->getOwner() != player) return false;
    
    int cost = Factory::getBaseCost(type);
    if (!player->spendGold(cost)) return false;
    
    auto factory = std::make_shared<Factory>(getNextFactoryId(), type);
    player->addFactory(factory);
    
    return true;
}

bool Game::buildBridge(Player* player, std::shared_ptr<Island> from, std::shared_ptr<Island> to) {
    if (!player || !from || !to) return false;
    if (from->getOwner() != player && to->getOwner() != player) return false;
    
    Vec3 diff = from->getPosition() - to->getPosition();
    float dist = std::sqrt(diff.x * diff.x + diff.z * diff.z);
    int cost = (int)(dist * 5);
    if (!player->spendGold(cost)) return false;
    
    auto bridge = std::make_shared<Bridge>(getNextBridgeId(), from, to);
    bridge->setOwner(player);
    bridges.push_back(bridge);
    
    return true;
}

bool Game::attackIsland(Player* attacker, std::shared_ptr<Island> target) {
    if (!attacker || !target) return false;
    
    int attackPower = attacker->getMilitaryPower();
    int defensePower = target->getDefensePower();
    
    if (attackPower > defensePower) {
        Player* oldOwner = target->getOwner();
        if (oldOwner) {
            oldOwner->removeIsland(target);
            if (oldOwner->getIslands().empty()) {
                oldOwner->setDefeated(true);
            }
        }
        attacker->addIsland(target);
        return true;
    }
    return false;
}

bool Game::destroyBridge(std::shared_ptr<Bridge> bridge) {
    if (!bridge) return false;
    bridge->destroy();
    return true;
}

void Game::nextLevel() {
    currentLevel++;
    if (currentLevel > totalLevels) {
        currentLevel = totalLevels;
        gameOver = true;
        hasWinner_ = true;
        winner = getHumanPlayer();
        return;
    }
    gameOver = false;
    hasWinner_ = false;
    winner = nullptr;
    generateNewMap();
}

void Game::collectTaxes() {
    for (auto& player : players) {
        if (player->isDefeated()) continue;
        float rate = player->getTaxRate();
        if (rate <= 0.0f) continue;
        int income = 5;
        for (auto& island : player->getIslands()) {
            income += 10;
            for (auto& res : island->getResources()) {
                income += res.second / 20;
            }
        }
        int taxIncome = (int)(income * rate);
        if (taxIncome > 0) {
            player->addTaxIncome(taxIncome);
        }
    }
}

void Game::processResourceIncome() {
    for (auto& player : players) {
        if (player->isDefeated()) continue;
        player->addResourceIncome();
    }
}

void Game::setPlayerTaxRate(Player* player, float rate) {
    if (player && rate >= 0.0f && rate <= 1.0f) {
        player->setTaxRate(rate);
    }
}

std::shared_ptr<Island> Game::findNearestIsland(const Vec3& pos, std::shared_ptr<Island> exclude) {
    std::shared_ptr<Island> nearest = nullptr;
    float minDist = 999999.0f;
    
    for (auto& island : islands) {
        if (island == exclude) continue;
        Vec3 diff = pos - island->getPosition();
        float dist = std::sqrt(diff.x * diff.x + diff.z * diff.z);
        if (dist < minDist) {
            minDist = dist;
            nearest = island;
        }
    }
    return nearest;
}
