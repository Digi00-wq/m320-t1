package ch.flugzeug;

import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;
import java.util.ArrayList;

public class Flug {
    String name;
    ArrayList<Passagiere> passagiere = new ArrayList<Passagiere>();
    static DateTimeFormatter timeFormat = DateTimeFormatter.ofPattern("dd-MM-yyyy HH:mm");
    LocalDateTime abflugszeit;
    LocalDateTime ankunftszeit;

    public Flug(String name, ArrayList<Passagiere> passagiere, LocalDateTime abflugszeit, LocalDateTime ankunftszeit) {
        this.name = name;
        this.passagiere = passagiere;
        this.abflugszeit = abflugszeit;
        this.ankunftszeit = ankunftszeit;
    }

    Flug(String name, LocalDateTime abfluhzeit, LocalDateTime ankunftszeit) {
        this.name = name;
        this.abflugszeit = abfluhzeit;
        this.ankunftszeit = ankunftszeit;
    }

    void printAbflugszeit() {
        String formattedDate = abflugszeit.format(timeFormat);
        System.out.print(formattedDate);
    }

    void printAnkuftszeit() {
        String formattedDate = ankunftszeit.format(timeFormat);
        System.out.print(formattedDate);
    }
}
