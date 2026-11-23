#include "ticket.hpp"

#include <cstdint>

class StandardTicket : public Ticket {
    uint64_t seat;
    bool sale;

  public:
    StandardTicket(std::string _event_name, std::chrono::year_month_day _date, double _base_price,
                   uint64_t _seat, bool _sale);

    double calculateFinalPrice() const override;
    bool canEnter(uint64_t num_people) const override;
    std::string info() const override;
};
