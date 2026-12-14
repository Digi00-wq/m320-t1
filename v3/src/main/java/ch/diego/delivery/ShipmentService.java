package ch.diego.delivery;

import java.util.ArrayList;

/**
 * Business logic of the parcel delivery. It only knows the interfaces, so new
 * delivery methods, pricing policies, notification channels and repositories
 * work without changing this class.
 */
public class ShipmentService {
    private ShipmentRepository repository;
    private NotificationService notificationService;

    public ShipmentService(ShipmentRepository repository, NotificationService notificationService) {
        this.repository = repository;
        this.notificationService = notificationService;
    }

    /**
     * creates and stores a new parcel with the status NEW
     *
     * @param destination where the parcel goes
     * @param weightInKg weight of the parcel, must be greater than 0
     * @return the new parcel
     */
    public Parcel registerParcel(String destination, double weightInKg) {
        if (destination == null || destination.isBlank()) {
            throw new IllegalArgumentException("Destination can't be empty");
        }
        if (weightInKg <= 0) {
            throw new IllegalArgumentException("Weight must be greater than 0 kg");
        }
        Parcel parcel = new Parcel(getNextId(), destination.trim(), weightInKg);
        repository.save(parcel);
        return parcel;
    }

    /**
     * @param id id of the parcel
     * @return the parcel
     */
    public Parcel getParcel(int id) {
        Parcel parcel = repository.findById(id);
        if (parcel == null) {
            throw new IllegalArgumentException("No parcel with id " + id);
        }
        return parcel;
    }

    /**
     * @return all stored parcels
     */
    public ArrayList<Parcel> getAllParcels() {
        return repository.findAll();
    }

    /**
     * filters the delivery methods that can deliver the parcel
     *
     * @param parcel parcel to check
     * @param methods all available delivery methods
     */
    public ArrayList<DeliveryMethod> getEligibleMethods(Parcel parcel, ArrayList<DeliveryMethod> methods) {
        ArrayList<DeliveryMethod> eligible = new ArrayList<DeliveryMethod>();
        for (DeliveryMethod m : methods) {
            if (m.supportsWeight(parcel.weightInKg)) {
                eligible.add(m);
            }
        }
        return eligible;
    }

    /**
     * calculates the final price of a parcel
     *
     * @param parcel parcel to quote
     * @param method selected delivery method
     * @param pricingPolicy selected pricing policy
     * @return final price in CHF, rounded to 2 decimals
     */
    public double quote(Parcel parcel, DeliveryMethod method, PricingPolicy pricingPolicy) {
        if (!method.supportsWeight(parcel.weightInKg)) {
            throw new IllegalArgumentException(method.getName() + " only supports parcels up to " + method.getMaxWeightInKg() + " kg");
        }
        return round(pricingPolicy.calculatePrice(method.getBasePrice(parcel.weightInKg)));
    }

    /**
     * books a NEW parcel and notifies the customer
     *
     * @param id id of the parcel
     * @param method selected delivery method
     * @param pricingPolicy selected pricing policy
     * @return final price in CHF
     */
    public double book(int id, DeliveryMethod method, PricingPolicy pricingPolicy) {
        Parcel parcel = getParcel(id);
        if (parcel.status != ShipmentStatus.NEW) {
            throw new IllegalStateException("Parcel " + id + " is " + parcel.status + " and can't be booked again");
        }
        double price = quote(parcel, method, pricingPolicy);
        parcel.status = ShipmentStatus.BOOKED;
        parcel.deliveryMethod = method.getName();
        parcel.price = price;
        repository.update(parcel);
        notificationService.send(parcel, String.format("Your parcel to %s is booked with %s for CHF %.2f. Estimated delivery in %d day(s).", parcel.destination, method.getName(), price, method.getDeliveryDays()));
        return price;
    }

    /**
     * marks a BOOKED parcel as delivered and notifies the customer
     *
     * @param id id of the parcel
     */
    public void markDelivered(int id) {
        Parcel parcel = getParcel(id);
        if (parcel.status != ShipmentStatus.BOOKED) {
            throw new IllegalStateException("Parcel " + id + " is " + parcel.status + ", only booked parcels can be delivered");
        }
        parcel.status = ShipmentStatus.DELIVERED;
        repository.update(parcel);
        notificationService.send(parcel, "Your parcel to " + parcel.destination + " has been delivered.");
    }

    /**
     * @return highest id in the repository + 1
     */
    private int getNextId() {
        int max = 0;
        for (Parcel p : repository.findAll()) {
            max = Math.max(max, p.id);
        }
        return max + 1;
    }

    /**
     * @param price price to round
     * @return price rounded to 2 decimals
     */
    private double round(double price) {
        return Math.round(price * 100) / 100.0;
    }
}
