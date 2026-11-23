#include "ticket.hpp"

#include <map>
#include <memory>

class TicketManager {
    std::map<uint64_t, std::unique_ptr<Ticket>> tickets;

  public:
    void add(std::unique_ptr<Ticket>&& ticket);
    bool removeById(uint64_t id);
    const Ticket* findById(uint64_t id) const;
    Ticket* findById(uint64_t id);
    void print() const;
    double netWorth() const;
    bool checkAndUse(uint64_t id, uint64_t num_people);
};
