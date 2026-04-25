#ifndef FACTORY_H
#define FACTORY_H

#include "game_types.h"
#include <string>

class Factory {
public:
    Factory(int id, FactoryType type);
    
    int getId() const { return id; }
    FactoryType getType() const { return type; }
    int getLevel() const { return level; }
    int getGoldCost() const { return goldCost; }
    int getMilitaryBonus() const { return militaryBonus; }
    int getProductionRate() const { return productionRate; }
    
    static int getBaseCost(FactoryType ftype);
    static std::string getTypeName(FactoryType ftype);
    void upgrade();
    int getUpgradeCost() const;
    void produce();
    
private:
    int id;
    FactoryType type;
    int level;
    int goldCost;
    int militaryBonus;
    int productionRate;
};

#endif
