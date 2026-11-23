#include "group_ticket.hpp"
#include "management.hpp"
#include "standard_ticket.hpp"
#include "vip_ticket.hpp"

#include <chrono>
#include <cstdint>
#include <format>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

template <typename T> static T readValue(const char* prompt) {
    std::cout << prompt;
    T val;
    std::cin >> val;
    return val;
}

static void addTicket(TicketManager& manager) {
    int type = readValue<int>("Enter ticket type:\n"
                              "1: Standard\n"
                              "2: VIP\n"
                              "3: Group\n");
    if (type < 1 || type > 3) {
        std::cout << "Unknown ticket type.\n";
        return;
    }

    std::string event_name = readValue<std::string>("Enter event name:\n");
    int year = readValue<int>("Enter year:\n");
    int month = readValue<int>("Enter month:\n");
    int day = readValue<int>("Enter day:\n");

    std::chrono::year_month_day date = std::chrono::year(year) / month / day;

    double base_price = readValue<double>("Enter base price:\n");

    std::unique_ptr<Ticket> ticket;
    if (type == 1) {
        uint64_t seat = readValue<uint64_t>("Enter seat number:\n");
        bool sale = readValue<bool>("Apply sale discount? (0: No, 1: Yes)\n");
        ticket = std::make_unique<StandardTicket>(event_name, date, base_price, seat, sale);
    } else if (type == 2) {
        bool catering = readValue<bool>("Include catering? (0: No, 1: Yes)\n");
        bool backstage = readValue<bool>("Include backstage access? (0: No, 1: Yes)\n");
        ticket = std::make_unique<VipTicket>(event_name, date, base_price, catering, backstage);
    } else {
        uint64_t num_people = readValue<uint64_t>("Enter group size:\n");
        double sale_percent = readValue<double>("Enter discount percentage (0-100):\n");
        if (sale_percent > 100) {
            std::cout << "Invalid sale percent" << std::endl;
            return;
        }
        ticket = std::make_unique<GroupTicket>(event_name, date, base_price, num_people,
                                               sale_percent / 100);
    }

    uint64_t id = ticket->getId();
    manager.add(std::move(ticket));
    std::cout << "Added ticket with ID " << id << ".\n";
}

int main() try {
    std::cin.exceptions(std::ios::failbit | std::ios::badbit);
    TicketManager manager;
    while (true) {
        int input = readValue<int>("Enter option:\n"
                                   "1: Add ticket\n"
                                   "2: List tickets\n"
                                   "3: Find by ID\n"
                                   "4: Calculate final price\n"
                                   "5: Check and use ticket\n"
                                   "6: Show ticket net worth\n"
                                   "7: Remove ticket\n"
                                   "8: Exit\n");
        switch (input) {
        case 1:
            addTicket(manager);
            break;
        case 2:
            manager.print();
            break;
        case 3:
        case 4: {
            uint64_t id = readValue<uint64_t>("Enter ticket ID:\n");
            const Ticket* ticket = manager.findById(id);
            if (!ticket)
                std::cout << "Ticket not found.\n";
            else if (input == 3)
                std::cout << ticket->info();
            else
                std::cout << std::format("Final price: {}\n", ticket->calculateFinalPrice());
            break;
        }
        case 5: {
            uint64_t id = readValue<uint64_t>("Enter ticket ID:\n");
            const Ticket* ticket = manager.findById(id);
            if (!ticket) {
                std::cout << "Ticket not found.\n";
                break;
            }
            if (ticket->isUsed()) {
                std::cout << "Ticket already used.\n";
                break;
            }

            uint64_t num_people = readValue<uint64_t>("Enter number of people:\n");
            if (manager.checkAndUse(id, num_people))
                std::cout << "Ticket used.\n";
            else
                std::cout << "Ticket does not admit that many people.\n";
            break;
        }
        case 6:
            std::cout << std::format("Ticket net worth: {:.2f}\n", manager.netWorth());
            break;
        case 7: {
            uint64_t id = readValue<uint64_t>("Enter ticket ID:\n");
            if (manager.removeById(id))
                std::cout << "Ticket removed.\n";
            else
                std::cout << "Ticket not found.\n";
            break;
        }
        case 8:
            return 0;
        default:
            std::cout << "Unknown option.\n";
        }
    }
} catch (const std::ios_base::failure&) {
    return 0;
}
