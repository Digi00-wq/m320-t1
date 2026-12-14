package ch.diego.delivery;

//Sends a push message as a desktop notification with notify-send and also prints it in the console
public class PushNotification implements NotificationService {
    public String getName() {
        return "Push";
    }

    public void send(Parcel parcel, String message) {
        System.out.println("[PUSH] Parcel " + parcel.id + ": " + message);
        try {
            new ProcessBuilder("notify-send", "Parcel " + parcel.id, message).start().waitFor();
        } catch (Exception e) {
            // no desktop notifications available, the console message is enough
        }
    }
}
