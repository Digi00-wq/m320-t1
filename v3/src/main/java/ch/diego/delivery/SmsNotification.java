package ch.diego.delivery;

//Simulates sending an sms in the console
public class SmsNotification implements NotificationService {
    public String getName() {
        return "SMS";
    }

    public void send(Parcel parcel, String message) {
        System.out.println("[SMS] Parcel " + parcel.id + ": " + message);
    }
}
