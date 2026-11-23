#pragma once

#include <chrono>
#include <cstdint>
#include <string>

class Ticket {
    uint64_t id;
    std::string event_name;
    std::chrono::year_month_day date;
    bool used;

  protected:
    double base_price;
    std::string genericInfo() const;

    Ticket(std::string _event_name, std::chrono::year_month_day _date, double _base_price);

  public:
    virtual double calculateFinalPrice() const = 0;
    virtual bool canEnter(uint64_t num_people) const = 0;
    virtual std::string info() const;

    void use();
    inline uint64_t getId() const { return id; }
    inline bool isUsed() const { return used; }

    virtual ~Ticket() = default;
};
