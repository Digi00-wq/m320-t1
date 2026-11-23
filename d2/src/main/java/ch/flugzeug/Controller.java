package ch.flugzeug;

import java.time.LocalDateTime;
import java.time.format.DateTimeParseException;

public class Controller extends ny.Controller {
    Zeitplan z = new Zeitplan();

    public void run() {
        z.initFlugs();

        boolean isRunning = true;

        String[] options = { "Print all flights", "get passager of flight by id", "get flight by departure time", "Exit" };
        while (isRunning) {
            int choice = Banner.getBannerChoice(options, "Enter your choice: ");
            int intInput;
            switch (choice) {
            case 1:
                z.printFlugs();
                break;
            case 2:
                intInput = Input.readInt("Enter flug id: ");
                z.printPassagiereOfFlug(z.getFlugbyId(intInput));
                break;
            case 3:
                LocalDateTime abflug = null;
                while (abflug == null) {
                    String text = Input.readString("Enter departure time (dd-MM-yyyy HH:mm): ");
                    try {
                        abflug = LocalDateTime.parse(text, Flug.timeFormat);
                    } catch (DateTimeParseException e) {
                        Print.printError("Invalid format, use e.g. 01-12-2026 07:00");
                    }
                }
                Flug flug = z.getFlugByAbflugszeit(abflug);
                if (flug == null) {
                    Print.printError("No flight departs at that time");
                } else {
                    System.out.print(flug.name + " Abflug: ");
                    flug.printAbflugszeit();
                    System.out.print(" Ankunft: ");
                    flug.printAnkuftszeit();
                    System.out.println();
                }
                break;
            case 4:
                System.exit(0);
            }
        }
    }
}
