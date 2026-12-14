package ch.diego.delivery;

//A parcel that a customer registers and ships
public class Parcel {
    int id;
    String destination;
    double weightInKg;
    ShipmentStatus status;
    String deliveryMethod;
    double price;

    public Parcel(int id, String destination, double weightInKg) {
        this.id = id;
        this.destination = destination;
        this.weightInKg = weightInKg;
        this.status = ShipmentStatus.NEW;
        this.deliveryMethod = "-";
        this.price = 0;
    }

    public Parcel(int id, String destination, double weightInKg, ShipmentStatus status, String deliveryMethod, double price) {
        this.id = id;
        this.destination = destination;
        this.weightInKg = weightInKg;
        this.status = status;
        this.deliveryMethod = deliveryMethod;
        this.price = price;
    }

    // prints the parcel in one line
    void printSelf() {
        System.out.printf("\t Id: %d Destination: %s Weight: %.2f kg Status: %s Delivery: %s Price: CHF %.2f%n", id, destination, weightInKg, status, deliveryMethod, price);
    }
}
