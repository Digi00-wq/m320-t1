#pragma once

#include "fridge.hpp"
#include <cstdint>
#include <map>
#include <optional>
#include <string>

class Manager {

    // Type id to name
    std::map<uint64_t, std::string> type_names;

    std::map<uint64_t, Fridge> fridges;

  public:
    inline const decltype(type_names)& getTypeNames() const { return type_names; }

    inline const decltype(fridges)& getFridges() const { return fridges; }

    const std::string* getDrinkTypeName(uint64_t type_id) const;

    std::optional<uint64_t> getDrinkTypeId(std::string_view string) const;

    uint64_t addDrinkType(std::string_view name);

    bool addDrinkToFridge(uint64_t fridge_id, Drink&& drink);

    const Drink* getDrinkByIdInFridge(uint64_t fridge_id, uint64_t drink_id) const;

    bool removeDrinkByIdInFridge(uint64_t fridge_id, uint64_t drink_id);

    void addFridge(Fridge&& fridge);

    bool removeFridgeById(uint64_t fridge_id);

    const Drink* getColdestDrinkOfType(uint64_t type_id) const;

    void stepTime();
};
