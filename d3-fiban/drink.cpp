#include "drink.hpp"
#include <cstdint>

Drink::Drink(uint64_t _type) : type_id(_type) {
    static uint64_t id_ctr = 0;
    id = id_ctr++;
}

void Drink::stepTime() { time_in_fridge++; }
