package ch.diego.delivery;

/**
 * Regular pricing: the customer pays the base price
 */
public class RegularPricing implements PricingPolicy {
    public String getName() {
        return "Regular Pricing";
    }

    public double calculatePrice(double basePrice) {
        return basePrice;
    }
}
