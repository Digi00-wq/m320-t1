package ch.diego.delivery;

//A way to deliver a parcel, e.g. standard or express
public interface DeliveryMethod {
    String getName();

    /**
     * @param weightInKg weight of the parcel
     * @return base price in CHF before the pricing policy is applied
     */
    double getBasePrice(double weightInKg);

    /**
     * @return heaviest weight in kg this method can deliver
     */
    double getMaxWeightInKg();

    /**
     * @return estimated delivery time in days
     */
    int getDeliveryDays();

    /**
     * checks if a parcel with this weight can be delivered
     *
     * @param weightInKg weight of the parcel
     * @return true if the weight is supported
     */
    default boolean supportsWeight(double weightInKg) {
        return weightInKg > 0 && weightInKg <= getMaxWeightInKg();
    }
}
