#pragma once

#include <cstdint>

class Drink {
    uint64_t id;
    uint64_t time_in_fridge = 0;
    uint64_t type_id;

  public:
    Drink(uint64_t _type);

    inline uint64_t getId() const { return id; }
    inline uint64_t getTypeId() const { return type_id; }
    inline uint64_t getTimeInFridge() const { return time_in_fridge; }

    void stepTime();
};
