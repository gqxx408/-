#ifndef PLAYER_H
#define PLAYER_H

#include "game_types.h"
#include <string>
#include <vector>
#include <memory>

class Island;
class Factory;

class Player {
public:
    Player(int id, const std::string& name, bool isHuman);
    
    int getId() const { return id; }
    std::string getName() const { return name; }
    bool isHumanPlayer() const { return humanPlayer; }
    bool isDefeated() const { return defeated; }
    void setDefeated(bool d) { defeated = d; }
    int getGold() const { return gold; }
    int getMilitaryPower() const { return militaryPower; }
    float getTaxRate() const { return taxRate; }
    void setTaxRate(float rate) { taxRate = rate; }
    const std::vector<std::shared_ptr<Island>>& getIslands() const { return islands; }
    const std::vector<std::shared_ptr<Factory>>& getFactories() const { return factories; }
    
    void addIsland(std::shared_ptr<Island> island);
    void removeIsland(std::shared_ptr<Island> island);
    bool spendGold(int amount);
    void addGold(int amount);
    void addTaxIncome(int amount);
    void updateMilitaryPower();
    void addFactory(std::shared_ptr<Factory> factory);
    void addResourceIncome();
    
private:
    int id;
    std::string name;
    bool humanPlayer;
    bool defeated;
    int gold;
    int militaryPower;
    float taxRate;
    std::vector<std::shared_ptr<Island>> islands;
    std::vector<std::shared_ptr<Factory>> factories;
};

#endif
