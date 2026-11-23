#include "ticket.hpp"

#include <cstdint>

class VipTicket : public Ticket {
    bool catering;
    bool backstage;

  public:
    VipTicket(std::string _event_name, std::chrono::year_month_day _date, double _base_price,
              bool _catering, bool _backstage);

    double calculateFinalPrice() const override;
    bool canEnter(uint64_t num_people) const override;
    std::string info() const override;
};
