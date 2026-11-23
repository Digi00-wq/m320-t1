#include "standard_ticket.hpp"
#include <format>

StandardTicket::StandardTicket(std::string _event_name, std::chrono::year_month_day _date,
                               double _base_price, uint64_t _seat, bool _sale)
    : Ticket(_event_name, _date, _base_price), seat(_seat), sale(_sale) {}

double StandardTicket::calculateFinalPrice() const {
    if (sale)
        return base_price * 0.7;
    else
        return base_price;
}

bool StandardTicket::canEnter(uint64_t num_people) const { return num_people < 2; }

std::string StandardTicket::info() const {
    return std::format(" * type: standard ticket\n"
                       " * seat: {}\n"
                       " * sale: {}\n"
                       "{}",
                       seat, sale, genericInfo());
}
