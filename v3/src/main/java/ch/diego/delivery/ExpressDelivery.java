package ch.diego.delivery;

//Express delivery: CHF 12 + CHF 4 per kg, max 10 kg, 1 day
public class ExpressDelivery implements DeliveryMethod {
    public String getName() {
        return "Express Delivery";
    }

    public double getBasePrice(double weightInKg) {
        return 12 + 4 * weightInKg;
    }

    public double getMaxWeightInKg() {
        return 10;
    }

    public int getDeliveryDays() {
        return 1;
    }
}
