#include "factory.h"
#include <cmath>

Factory::Factory(int id, FactoryType type)
    : id(id), type(type), level(1) {
    goldCost = getBaseCost(type);
    switch (type) {
        case FactoryType::COMPANY:
            militaryBonus = 10; productionRate = 5; break;
        case FactoryType::IRON_FACTORY:
            militaryBonus = 30; productionRate = 8; break;
        case FactoryType::MILITARY_FACTORY:
            militaryBonus = 60; productionRate = 12; break;
        case FactoryType::AIRCRAFT_FACTORY:
            militaryBonus = 100; productionRate = 15; break;
        case FactoryType::BOMB_FACTORY:
            militaryBonus = 150; productionRate = 18; break;
        case FactoryType::BARRACKS:
            militaryBonus = 50; productionRate = 8; break;
        default:
            militaryBonus = 0; productionRate = 0; break;
    }
}

int Factory::getBaseCost(FactoryType ftype) {
    switch (ftype) {
        case FactoryType::COMPANY: return 200;
        case FactoryType::IRON_FACTORY: return 400;
        case FactoryType::MILITARY_FACTORY: return 600;
        case FactoryType::AIRCRAFT_FACTORY: return 800;
        case FactoryType::BOMB_FACTORY: return 1000;
        case FactoryType::BARRACKS: return 500;
        default: return 0;
    }
}

std::string Factory::getTypeName(FactoryType ftype) {
    switch (ftype) {
        case FactoryType::COMPANY: return "公司";
        case FactoryType::IRON_FACTORY: return "炼铁厂";
        case FactoryType::MILITARY_FACTORY: return "军工厂";
        case FactoryType::AIRCRAFT_FACTORY: return "飞机厂";
        case FactoryType::BOMB_FACTORY: return "炸弹厂";
        case FactoryType::BARRACKS: return "兵营";
        default: return "未知";
    }
}

void Factory::upgrade() {
    if (type == FactoryType::BARRACKS) {
        if (level == 1) { level = 2; productionRate = 10; militaryBonus = 70; }
        else if (level == 2) { level = 3; productionRate = 20; militaryBonus = 120; }
    } else {
        if (level < 5) {
            level++;
            productionRate = (int)(productionRate * 1.5f);
            militaryBonus = (int)(militaryBonus * 1.4f);
        }
    }
}

int Factory::getUpgradeCost() const {
    if (type == FactoryType::BARRACKS) {
        if (level == 1) return 500;
        if (level == 2) return 1000;
        return 0;
    }
    return goldCost * level;
}

void Factory::produce() {
    productionRate += (level > 1) ? 1 : 0;
}
