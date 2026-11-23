#include "ticket.hpp"
#include <cstdint>
#include <format>

void Ticket::use() { used = true; }

std::string Ticket::info() const { return genericInfo(); }

std::string Ticket::genericInfo() const {
    return std::format(" * id: {}\n"
                       " * event name: {}\n"
                       " * date: {}\n"
                       " * used: {}\n"
                       " * base price: {}\n",
                       id, event_name, date, used, base_price);
}

Ticket::Ticket(std::string _event_name, std::chrono::year_month_day _date, double _base_price)
    : event_name(_event_name), date(_date), used(false), base_price(_base_price) {
    static uint64_t id_ctr = 0;
    id = id_ctr++;
}
