#include "fridge.hpp"
#include <cstdint>

Fridge::Fridge() {
    static uint64_t id_ctr = 0;
    id = id_ctr++;
}

const Drink* Fridge::getDrinkById(uint64_t drink_id) const {
    if (drinks.contains(drink_id)) {
        return &drinks.at(drink_id);
    }
    return nullptr;
}

void Fridge::addDrink(Drink&& drink) { drinks.emplace(drink.getId(), drink); }

bool Fridge::removeDrinkById(uint64_t drink_id) {

    if (drinks.contains(drink_id)) {
        drinks.erase(drink_id);
        return true;
    }
    return false;
}

void Fridge::stepTime() {
    for (auto& [id, drink] : drinks) {
        drink.stepTime();
    }
}
