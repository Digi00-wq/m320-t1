package ch.diego.delivery;

//Channel that informs the customer about their shipment
public interface NotificationService {
    String getName();

    /**
     * sends a message about a parcel to the customer
     *
     * @param parcel parcel the message is about
     * @param message text of the message
     */
    void send(Parcel parcel, String message);
}
