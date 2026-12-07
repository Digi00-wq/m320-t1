#include "manager.hpp"
#include <cstdint>

const std::string* Manager::getDrinkTypeName(uint64_t type_id) const {
    if (type_names.contains(type_id)) {
        return &(type_names.at(type_id));
    }

    return nullptr;
}

std::optional<uint64_t> Manager::getDrinkTypeId(std::string_view string) const {
    for (const auto& [id, name] : type_names) {
        if (name == string)
            return id;
    }
    return std::nullopt;
}

uint64_t Manager::addDrinkType(std::string_view name) {
    if (auto id = getDrinkTypeId(name))
        return *id;

    static uint64_t id_ctr = 0;
    type_names.insert({id_ctr, std::string(name)});

    return id_ctr++;
}

bool Manager::addDrinkToFridge(uint64_t fridge_id, Drink&& drink) {
    if (fridges.contains(fridge_id)) {
        fridges[fridge_id].addDrink(std::move(drink));
        return true;
    }
    return false;
}

const Drink* Manager::getDrinkByIdInFridge(uint64_t fridge_id, uint64_t drink_id) const {
    if (fridges.contains(fridge_id)) {
        return fridges.at(fridge_id).getDrinkById(drink_id);
    }
    return nullptr;
}

bool Manager::removeDrinkByIdInFridge(uint64_t fridge_id, uint64_t drink_id) {
    if (fridges.contains(fridge_id)) {
        return fridges[fridge_id].removeDrinkById(drink_id);
    }
    return false;
}

void Manager::addFridge(Fridge&& fridge) { fridges.emplace(fridge.getId(), std::move(fridge)); }

bool Manager::removeFridgeById(uint64_t fridge_id) {
    if (fridges.contains(fridge_id)) {
        fridges.erase(fridge_id);
        return true;
    }
    return false;
}

const Drink* Manager::getColdestDrinkOfType(uint64_t type_id) const {
    const Drink* res = nullptr;
    uint64_t max_time = 0;

    for (const auto& [fridge_id, fridge] : fridges) {
        for (const auto& [drink_id, drink] : fridge.getDrinks()) {
            if (drink.getTypeId() == type_id &&
                (drink.getTimeInFridge() > max_time || max_time == 0)) {
                res = &drink;
                max_time = drink.getTimeInFridge();
            }
        }
    }

    return res;
}

void Manager::stepTime() {
    for (auto& [id, fridge] : fridges) {
        fridge.stepTime();
    }
}
