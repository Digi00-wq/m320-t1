#include "group_ticket.hpp"
#include <cmath>
#include <format>

GroupTicket::GroupTicket(std::string _event_name, std::chrono::year_month_day _date,
                         double _base_price, uint64_t _num_people, double _sale_percent)
    : Ticket(_event_name, _date, _base_price), num_people(_num_people),
      sale_percent(_sale_percent) {}

double GroupTicket::calculateFinalPrice() const {
    return base_price * std::pow(1.0 - sale_percent, num_people / 10 + 1);
}

bool GroupTicket::canEnter(uint64_t _num_people) const { return _num_people <= num_people; }

std::string GroupTicket::info() const {
    return std::format(" * type: group ticket\n"
                       " * num people: {}\n"
                       " * sale percent: {:.6g}%\n"
                       "{}",
                       num_people, sale_percent * 100, genericInfo());
}
