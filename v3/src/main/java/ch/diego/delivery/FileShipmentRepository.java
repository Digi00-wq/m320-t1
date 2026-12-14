package ch.diego.delivery;

import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;

//Stores the parcels in a CSV file so they are still there after a restart
public class FileShipmentRepository implements ShipmentRepository {
    // separator between the columns of the file
    static final String SEPARATOR = ";";
    Path file;
    // parcels loaded from the file
    ArrayList<Parcel> parcels = new ArrayList<Parcel>();

    public FileShipmentRepository(String fileName) {
        this.file = Path.of(fileName);
        load();
    }

    public void save(Parcel parcel) {
        parcels.add(parcel);
        write();
    }

    public Parcel findById(int id) {
        for (Parcel p : parcels) {
            if (p.id == id) {
                return p;
            }
        }
        return null;
    }

    public ArrayList<Parcel> findAll() {
        return new ArrayList<Parcel>(parcels);
    }

    public void update(Parcel parcel) {
        for (int i = 0; i < parcels.size(); i++) {
            if (parcels.get(i).id == parcel.id) {
                parcels.set(i, parcel);
                write();
                return;
            }
        }
    }

    // reads all parcels from the file, lines that can't be read are skipped
    void load() {
        if (!Files.exists(file)) {
            return;
        }
        try {
            for (String line : Files.readAllLines(file)) {
                String[] parts = line.split(SEPARATOR);
                if (parts.length != 6) {
                    continue;
                }
                try {
                    parcels.add(new Parcel(Integer.parseInt(parts[0]), parts[1], Double.parseDouble(parts[2]), ShipmentStatus.valueOf(parts[3]), parts[4], Double.parseDouble(parts[5])));
                } catch (IllegalArgumentException e) {
                    System.out.println("Skipped invalid line in " + file + ": " + line);
                }
            }
        } catch (IOException e) {
            System.out.println("Could not read " + file + ": " + e.getMessage());
        }
    }

    // writes all parcels to the file, one parcel per line
    void write() {
        ArrayList<String> lines = new ArrayList<String>();
        for (Parcel p : parcels) {
            lines.add(p.id + SEPARATOR + p.destination.replace(SEPARATOR, ",") + SEPARATOR + p.weightInKg + SEPARATOR + p.status + SEPARATOR + p.deliveryMethod + SEPARATOR + p.price);
        }
        try {
            Files.write(file, lines);
        } catch (IOException e) {
            System.out.println("Could not write " + file + ": " + e.getMessage());
        }
    }
}
