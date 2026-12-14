package ch.diego.delivery;

//Simulates sending an email in the console
public class EmailNotification implements NotificationService {
    public String getName() {
        return "Email";
    }

    public void send(Parcel parcel, String message) {
        System.out.println("[EMAIL] To: customer of parcel " + parcel.id + " | Subject: Parcel to " + parcel.destination + " | " + message);
    }
}
