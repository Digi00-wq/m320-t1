package ch.flugzeug;

import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;
import java.util.ArrayList;

/**
 * This is the main flight class
 * 
 */
public class Flug {
    /**
     * name of the flight
     */
    String name;
    /**
     * list of Passagiere
     */
    ArrayList<Passagiere> passagiere = new ArrayList<Passagiere>();
    /**
     * Format of date time that gets displayed
     */
    static DateTimeFormatter timeFormat = DateTimeFormatter.ofPattern("dd-MM-yyyy HH:mm");
    /**
     * time of abflug
     */
    LocalDateTime abflugszeit;
    /**
     * time of ankunft
     */
    LocalDateTime ankunftszeit;

    public Flug(String name, ArrayList<Passagiere> passagiere, LocalDateTime abflugszeit, LocalDateTime ankunftszeit) {
        this.name = name;
        this.passagiere = passagiere;
        this.abflugszeit = abflugszeit;
        this.ankunftszeit = ankunftszeit;
    }

    public Flug(String name, LocalDateTime abfluhzeit, LocalDateTime ankunftszeit) {
        this.name = name;
        this.abflugszeit = abfluhzeit;
        this.ankunftszeit = ankunftszeit;
    }

    /**
     * prints the formatted abflugstime
     */
    void printAbflugszeit() {
        String formattedDate = abflugszeit.format(timeFormat);
        System.out.print(formattedDate);
    }

    /**
     * prints the formatted ankunftszeit
     */
    void printAnkuftszeit() {
        String formattedDate = ankunftszeit.format(timeFormat);
        System.out.print(formattedDate);
    }
}
