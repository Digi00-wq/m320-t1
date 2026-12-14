package ch.diego.delivery;

/**
 * Business pricing: 15% discount on the base price
 */
public class BusinessPricing implements PricingPolicy {
    /**
     * discount in percent
     */
    static final double DISCOUNT = 0.15;

    public String getName() {
        return "Business Pricing (-15%)";
    }

    public double calculatePrice(double basePrice) {
        return basePrice * (1 - DISCOUNT);
    }
}
