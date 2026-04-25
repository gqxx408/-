#include "player.h"
#include "island.h"
#include "factory.h"
#include <algorithm>

Player::Player(int id, const std::string& name, bool isHuman)
    : id(id), name(name), humanPlayer(isHuman), defeated(false),
      gold(1000), militaryPower(0), taxRate(0.1f) {
}

void Player::addIsland(std::shared_ptr<Island> island) {
    islands.push_back(island);
    island->setOwner(this);
}

void Player::removeIsland(std::shared_ptr<Island> island) {
    islands.erase(std::remove(islands.begin(), islands.end(), island), islands.end());
    island->setOwner(nullptr);
}

bool Player::spendGold(int amount) {
    if (gold >= amount) {
        gold -= amount;
        return true;
    }
    return false;
}

void Player::addGold(int amount) {
    gold += amount;
}

void Player::addTaxIncome(int amount) {
    gold += amount;
}

void Player::updateMilitaryPower() {
    militaryPower = 10;
    for (auto& factory : factories) {
        militaryPower += factory->getMilitaryBonus();
    }
    for (auto& island : islands) {
        militaryPower += island->getDefensePower() / 2;
    }
}

void Player::addFactory(std::shared_ptr<Factory> factory) {
    factories.push_back(factory);
    updateMilitaryPower();
}

void Player::addResourceIncome() {
    for (auto& factory : factories) {
        factory->produce();
        if (factory->getType() == FactoryType::COMPANY) {
            gold += factory->getProductionRate();
        }
    }
}
