#include "ticket.hpp"

#include <cstdint>

class GroupTicket : public Ticket {
    uint64_t num_people;
    double sale_percent;

  public:
    GroupTicket(std::string _event_name, std::chrono::year_month_day _date, double _base_price,
                uint64_t _num_people, double _sale_percent);

    double calculateFinalPrice() const override;
    bool canEnter(uint64_t num_people) const override;
    std::string info() const override;
};
