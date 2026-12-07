#pragma once

#include "drink.hpp"
#include <cstdint>
#include <map>

class Fridge {
    std::map<uint64_t, Drink> drinks;

    uint64_t id;

  public:
    Fridge();

    inline const decltype(drinks)& getDrinks() const { return drinks; }

    inline uint64_t getId() const { return id; }

    const Drink* getDrinkById(uint64_t drink_id) const;

    void addDrink(Drink&& drink);

    bool removeDrinkById(uint64_t drink_id);

    void stepTime();
};
