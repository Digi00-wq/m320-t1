package ch.diego.delivery;

//Standard delivery: CHF 5 + CHF 2 per kg, max 20 kg, 3 days
public class StandardDelivery implements DeliveryMethod {
    public String getName() {
        return "Standard Delivery";
    }

    public double getBasePrice(double weightInKg) {
        return 5 + 2 * weightInKg;
    }

    public double getMaxWeightInKg() {
        return 20;
    }

    public int getDeliveryDays() {
        return 3;
    }
}
