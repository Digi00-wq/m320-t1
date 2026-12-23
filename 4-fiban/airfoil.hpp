#include <string>

class IAirfoil {
  public:
    virtual ~IAirfoil() = default;

    virtual std::string serialize() const = 0;
};

class Airfoil : public IAirfoil {
  public:
    std::string serialize() const override;
};

class SeligAirfoil : public IAirfoil {
  public:
    std::string serialize() const override;
};
