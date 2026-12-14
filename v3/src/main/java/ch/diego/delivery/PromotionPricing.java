package ch.diego.delivery;

//Promotion pricing: CHF 5 off the base price, never below CHF 0
public class PromotionPricing implements PricingPolicy {
    // amount in CHF that gets deducted
    static final double DEDUCTION = 5;

    public String getName() {
        return "Promotion Pricing (-CHF 5)";
    }

    public double calculatePrice(double basePrice) {
        return Math.max(0, basePrice - DEDUCTION);
    }
}
