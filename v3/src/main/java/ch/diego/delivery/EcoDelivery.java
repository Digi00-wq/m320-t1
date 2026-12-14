package ch.diego.delivery;

//Eco delivery: CHF 4 + CHF 1.50 per kg, max 15 kg, 5 days
public class EcoDelivery implements DeliveryMethod {
    public String getName() {
        return "Eco Delivery";
    }

    public double getBasePrice(double weightInKg) {
        return 4 + 1.5 * weightInKg;
    }

    public double getMaxWeightInKg() {
        return 15;
    }

    public int getDeliveryDays() {
        return 5;
    }
}
