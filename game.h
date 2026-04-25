#ifndef GAME_H
#define GAME_H

#include "game_types.h"
#include <vector>
#include <memory>
#include <string>
#include <map>

class Player;
class Island;
class Bridge;
class Factory;

class Game {
public:
    Game(Difficulty difficulty, int level, bool isSinglePlayer);
    
    bool initialize();
    void update(float deltaTime);
    
    Difficulty getDifficulty() const { return difficulty; }
    int getLevel() const { return currentLevel; }
    int getTotalLevels() const { return totalLevels; }
    bool isSinglePlayer() const { return singlePlayer; }
    bool isGameOver() const { return gameOver; }
    bool hasWinner() const { return hasWinner_; }
    Player* getHumanPlayer() const;
    Player* getWinner() const { return winner; }
    
    const std::vector<std::shared_ptr<Player>>& getPlayers() const { return players; }
    const std::vector<std::shared_ptr<Island>>& getIslands() const { return islands; }
    const std::vector<std::shared_ptr<Bridge>>& getBridges() const { return bridges; }
    
    bool buildFactory(Player* player, std::shared_ptr<Island> island, FactoryType type);
    bool buildBridge(Player* player, std::shared_ptr<Island> from, std::shared_ptr<Island> to);
    bool attackIsland(Player* attacker, std::shared_ptr<Island> target);
    bool destroyBridge(std::shared_ptr<Bridge> bridge);
    std::shared_ptr<Island> findNearestIsland(const Vec3& pos, std::shared_ptr<Island> exclude);
    
    void nextLevel();
    void collectTaxes();
    void processResourceIncome();
    void setPlayerTaxRate(Player* player, float rate);
    void generateNewMap();
    
    int getNextIslandId() { return nextIslandId++; }
    int getNextBridgeId() { return nextBridgeId++; }
    int getNextFactoryId() { return nextFactoryId++; }
    
private:
    Difficulty difficulty;
    int currentLevel;
    int totalLevels;
    bool singlePlayer;
    bool gameOver;
    bool hasWinner_;
    Player* winner;
    
    std::vector<std::shared_ptr<Player>> players;
    std::vector<std::shared_ptr<Island>> islands;
    std::vector<std::shared_ptr<Bridge>> bridges;
    
    int nextIslandId;
    int nextBridgeId;
    int nextFactoryId;
    
    float resourceTimer;
    float taxTimer;
    
    void createPlayers();
    void createIslands();
    void assignInitialIslands();
    void populateResources();
};

#endif
