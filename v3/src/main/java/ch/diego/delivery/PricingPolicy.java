package ch.diego.delivery;

public interface PricingPolicy {

    String getName();

    /**
     * @param basePrice base price of the delivery method in CHF
     * @return final price in CHF
     */
    double calculatePrice(double basePrice);
}
