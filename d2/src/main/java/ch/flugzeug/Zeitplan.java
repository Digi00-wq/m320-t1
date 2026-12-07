package ch.flugzeug;

import java.time.LocalDateTime;
import java.util.ArrayList;
import java.util.List;

/**
 * Zeiplan class to ineract with the flugs array
 */
public class Zeitplan {
    /**
     * ArrayList of all flugs
     */
    ArrayList<Flug> flugs = new ArrayList<Flug>();

    /**
     * add demo flights to flugs
     */
    void initFlugs() {
        flugs.add(new Flug("LX318 Zürich - London", new ArrayList<Passagiere>(List.of(new Passagiere(1, "Anna Meier"), new Passagiere(2, "Luca Keller"), new Passagiere(3, "Sara Huber"))), LocalDateTime.of(2026, 12, 1, 7, 0),
                LocalDateTime.of(2026, 12, 1, 8, 40)));

        flugs.add(new Flug("LX1612 Zürich - Wien", new ArrayList<Passagiere>(List.of(new Passagiere(4, "Noah Schmid"), new Passagiere(5, "Lea Fischer"), new Passagiere(6, "Jonas Weber"))), LocalDateTime.of(2026, 12, 1, 9, 0),
                LocalDateTime.of(2026, 12, 1, 10, 25)));

        flugs.add(new Flug("LX40 Zürich - Los Angeles", new ArrayList<Passagiere>(List.of(new Passagiere(7, "Mia Brunner"), new Passagiere(8, "Elias Baumann"), new Passagiere(9, "Lena Frei"))), LocalDateTime.of(2026, 12, 1, 11, 0),
                LocalDateTime.of(2026, 12, 1, 23, 30)));

        flugs.add(new Flug("LX2088 Genf - Lissabon", new ArrayList<Passagiere>(List.of(new Passagiere(10, "David Zimmermann"), new Passagiere(11, "Nina Moser"), new Passagiere(12, "Tim Steiner"))), LocalDateTime.of(2026, 12, 1, 13, 0),
                LocalDateTime.of(2026, 12, 1, 15, 45)));

        flugs.add(new Flug("LX1820 Zürich - Barcelona", new ArrayList<Passagiere>(List.of(new Passagiere(13, "Laura Graf"), new Passagiere(14, "Simon Wyss"), new Passagiere(15, "Julia Roth"))), LocalDateTime.of(2026, 12, 1, 15, 0),
                LocalDateTime.of(2026, 12, 1, 16, 55)));

        flugs.add(new Flug("LX14 Zürich - New York", new ArrayList<Passagiere>(List.of(new Passagiere(16, "Marco Bianchi"), new Passagiere(17, "Chiara Rossi"), new Passagiere(18, "Fabian Suter"))), LocalDateTime.of(2026, 12, 1, 17, 0),
                LocalDateTime.of(2026, 12, 2, 1, 55)));

        flugs.add(new Flug("LX162 Zürich - Singapur", new ArrayList<Passagiere>(List.of(new Passagiere(19, "Elena Gerber"), new Passagiere(20, "Nico Kuhn"), new Passagiere(21, "Alina Hofmann"))), LocalDateTime.of(2026, 12, 1, 19, 0),
                LocalDateTime.of(2026, 12, 2, 7, 10)));

        flugs.add(new Flug("LX1072 Zürich - Berlin", new ArrayList<Passagiere>(List.of(new Passagiere(22, "Robin Widmer"), new Passagiere(23, "Sophie Lehmann"), new Passagiere(24, "Jan Marti"))), LocalDateTime.of(2026, 12, 1, 21, 0),
                LocalDateTime.of(2026, 12, 1, 22, 30)));
    }

    /**
     * print all flugs in the list
     */
    void printFlugs() {
        System.out.println("Flüge: ");
        for (int i = 0; i < flugs.size(); i++) {
            Flug f = flugs.get(i);
            System.out.print("\t Id:" + i + " Name: " + f.name + " Abflug: ");
            f.printAbflugszeit();
            System.out.print(" Ankunft: ");
            f.printAnkuftszeit();
            System.out.println();
        }
    }

    /**
     * return a flug by the array id
     *
     * @param id id of the flight
     * @return flug or null
     */
    Flug getFlugbyId(int id) {
        try {
            if (id < 0 || id > flugs.size() - 1) {
                throw new Exception();
            }
            return flugs.get(id);
        } catch (Exception e) {
            return null;
        }
    }

    /**
     * Returns the flight based on the abflugszeit
     *
     * @param abflugszeit time to check
     * @return either the flight or null
     */
    Flug getFlugByAbflugszeit(LocalDateTime abflugszeit) {
        for (Flug f : flugs) {
            if (f.abflugszeit.equals(abflugszeit)) {
                return f;
            }
        }
        return null;
    }

    /**
     * Prints the formatted flug
     * 
     * @param flug flug to print
     */
    void printPassagiereOfFlug(Flug flug) {
        System.out.println("Passagiere: ");
        for (Passagiere p : flug.passagiere) {
            System.out.println("\t" + p.name);
        }
    }
}
