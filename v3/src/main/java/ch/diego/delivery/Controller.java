package ch.diego.delivery;

import java.util.ArrayList;
import java.util.List;

public class Controller extends ny.Controller {
    // all available delivery methods
    ArrayList<DeliveryMethod> deliveryMethods = new ArrayList<DeliveryMethod>(List.of(new StandardDelivery(), new ExpressDelivery(), new EcoDelivery()));

    // all available pricing policies
    ArrayList<PricingPolicy> pricingPolicies = new ArrayList<PricingPolicy>(List.of(new RegularPricing(), new BusinessPricing(), new PromotionPricing()));

    // all available notification channels
    ArrayList<NotificationService> notificationServices = new ArrayList<NotificationService>(List.of(new EmailNotification(), new SmsNotification(), new PushNotification()));

    // selected storage (file or in memory)
    ShipmentRepository repository;

    // selected notification channel
    NotificationService notificationService = notificationServices.get(0);

    // business logic
    ShipmentService service;

    private static String[] mainOptions = { "Register parcel", "Compare quotes", "Book shipment", "Mark parcel as delivered", "List parcels", "Select notification channel", "Exit" };

    public void run() {
        selectRepository();
        service = new ShipmentService(repository, notificationService);
        initParcels();

        boolean isRunning = true;
        while (isRunning) {
            System.out.println();
            System.out.println("Notification channel: " + notificationService.getName());
            int choice = Banner.getBannerChoice(mainOptions, "Enter your choice: ");
            try {
                switch (choice) {
                case 1:
                    registerParcel();
                    break;
                case 2:
                    compareQuotes();
                    break;
                case 3:
                    bookShipment();
                    break;
                case 4:
                    markDelivered();
                    break;
                case 5:
                    printParcels();
                    break;
                case 6:
                    selectNotificationService();
                    break;
                case 7:
                    System.out.println("Goodbye!");
                    isRunning = false;
                    break;
                default:
                    Print.printError("Invalid choice");
                }
            } catch (IllegalArgumentException | IllegalStateException e) {
                Print.printError(e.getMessage());
            }
        }
    }

    // lets the user choose where the parcels are stored
    void selectRepository() {
        String[] options = { "In memory (lost after restart)", "File (parcels.csv)" };
        int choice = choose(options, "Select storage: ");
        if (choice == 1) {
            repository = new InMemoryShipmentRepository();
        } else {
            repository = new FileShipmentRepository("parcels.csv");
        }
    }

    // add demo parcels if the repository is empty
    void initParcels() {
        if (!service.getAllParcels().isEmpty()) {
            return;
        }
        service.registerParcel("Bern", 2);
        service.registerParcel("Basel", 12);
        service.registerParcel("Luzern", 25);
    }

    /**
     * asks for destination and weight and registers the parcel
     */
    void registerParcel() {
        String destination = Input.readString("Enter destination: ");
        double weight = Input.readDouble("Enter weight in kg: ");
        Parcel parcel = service.registerParcel(destination, weight);
        System.out.println("Registered parcel with id " + parcel.id);
    }

    /**
     * prints the price of every delivery method and pricing policy for a parcel
     */
    void compareQuotes() {
        Parcel parcel = readParcel();
        System.out.printf("Quotes for parcel %d (%.2f kg to %s):%n", parcel.id, parcel.weightInKg, parcel.destination);
        for (DeliveryMethod m : deliveryMethods) {
            if (!m.supportsWeight(parcel.weightInKg)) {
                System.out.printf("\t %s: not available (max %.0f kg)%n", m.getName(), m.getMaxWeightInKg());
                continue;
            }
            System.out.printf("\t %s (%d day(s)):%n", m.getName(), m.getDeliveryDays());
            for (PricingPolicy p : pricingPolicies) {
                System.out.printf("\t\t %s: CHF %.2f%n", p.getName(), service.quote(parcel, m, p));
            }
        }
    }

    /**
     * lets the user choose delivery method and pricing policy, shows the final
     * price and books the parcel
     */
    void bookShipment() {
        Parcel parcel = readParcel();
        if (parcel.status != ShipmentStatus.NEW) {
            Print.printError("Parcel " + parcel.id + " is " + parcel.status + " and can't be booked again");
            return;
        }

        ArrayList<DeliveryMethod> eligible = service.getEligibleMethods(parcel, deliveryMethods);
        if (eligible.isEmpty()) {
            Print.printError("No delivery method supports " + parcel.weightInKg + " kg");
            return;
        }
        String[] methodOptions = new String[eligible.size()];
        for (int i = 0; i < eligible.size(); i++) {
            DeliveryMethod m = eligible.get(i);
            methodOptions[i] = String.format("%s - CHF %.2f, %d day(s)", m.getName(), m.getBasePrice(parcel.weightInKg), m.getDeliveryDays());
        }
        DeliveryMethod method = eligible.get(choose(methodOptions, "Select delivery method: ") - 1);

        String[] policyOptions = new String[pricingPolicies.size()];
        for (int i = 0; i < pricingPolicies.size(); i++) {
            PricingPolicy p = pricingPolicies.get(i);
            policyOptions[i] = String.format("%s - CHF %.2f", p.getName(), service.quote(parcel, method, p));
        }
        PricingPolicy policy = pricingPolicies.get(choose(policyOptions, "Select pricing policy: ") - 1);

        System.out.printf("Final price: CHF %.2f (%s, %s, notification via %s)%n", service.quote(parcel, method, policy), method.getName(), policy.getName(), notificationService.getName());
        String[] confirmOptions = { "Book", "Cancel" };
        if (choose(confirmOptions, "Book this shipment? ") == 1) {
            service.book(parcel.id, method, policy);
            System.out.println("Parcel " + parcel.id + " booked");
        } else {
            System.out.println("Booking cancelled");
        }
    }

    /**
     * marks a booked parcel as delivered
     */
    void markDelivered() {
        Parcel parcel = readParcel();
        service.markDelivered(parcel.id);
        System.out.println("Parcel " + parcel.id + " delivered");
    }

    /**
     * prints all stored parcels
     */
    void printParcels() {
        System.out.println("Parcels: ");
        for (Parcel p : service.getAllParcels()) {
            p.printSelf();
        }
    }

    /**
     * lets the user choose the notification channel, the service gets recreated
     * with the new channel
     */
    void selectNotificationService() {
        String[] options = new String[notificationServices.size()];
        for (int i = 0; i < notificationServices.size(); i++) {
            options[i] = notificationServices.get(i).getName();
        }
        notificationService = notificationServices.get(choose(options, "Select notification channel: ") - 1);
        service = new ShipmentService(repository, notificationService);
        System.out.println("Notifications are now sent via " + notificationService.getName());
    }

    /**
     * asks for a parcel id
     */
    Parcel readParcel() {
        return service.getParcel(Input.readInt("Enter parcel id: "));
    }

    /**
     * prints the options and reads a choice until it is valid
     */
    int choose(String[] options, String prompt) {
        Banner.printBanner(options);
        return Input.readInt(prompt, 1, options.length);
    }
}
