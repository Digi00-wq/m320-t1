#include "management.hpp"
#include <cstdint>
#include <iostream>
#include <memory>

void TicketManager::add(std::unique_ptr<Ticket>&& ticket) {
    tickets.insert({ticket->getId(), std::move(ticket)});
}

bool TicketManager::removeById(uint64_t id) {
    if (!tickets.contains(id))
        return false;
    tickets.erase(id);
    return true;
}

const Ticket* TicketManager::findById(uint64_t id) const {
    if (!tickets.contains(id))
        return nullptr;

    return tickets.find(id)->second.get();
}

Ticket* TicketManager::findById(uint64_t id) {
    if (!tickets.contains(id))
        return nullptr;

    return tickets.find(id)->second.get();
}

void TicketManager::print() const {
    if (tickets.empty())
        std::cout << "No tickets.\n";

    for (const auto& [k, v] : tickets) {
        std::cout << v->info() << '\n';
    }
}

double TicketManager::netWorth() const {
    double sum = 0;
    for (const auto& [k, v] : tickets) {
        sum += v->calculateFinalPrice();
    }
    return sum;
}

bool TicketManager::checkAndUse(uint64_t id, uint64_t num_people) {
    if (Ticket* ticket = findById(id)) {
        if (!ticket->isUsed() && num_people > 0 && ticket->canEnter(num_people)) {
            ticket->use();
            return true;
        }
    }
    return false;
}
