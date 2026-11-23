#include "vip_ticket.hpp"
#include <format>

VipTicket::VipTicket(std::string _event_name, std::chrono::year_month_day _date, double _base_price,
                     bool _catering, bool _backstage)
    : Ticket(_event_name, _date, _base_price), catering(_catering), backstage(_backstage) {}

double VipTicket::calculateFinalPrice() const { return base_price; }

bool VipTicket::canEnter(uint64_t num_people) const { return num_people < 2; }

std::string VipTicket::info() const {
    return std::format(" * type: VIP ticket\n"
                       " * catering: {}\n"
                       " * backstage: {}\n"
                       "{}",
                       catering, backstage, genericInfo());
}
