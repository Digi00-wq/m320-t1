package ch.diego.delivery;

import java.util.ArrayList;

//Stores the parcels in a list, everything is lost after a restart
public class InMemoryShipmentRepository implements ShipmentRepository {
    // ArrayList of all parcels
    ArrayList<Parcel> parcels = new ArrayList<Parcel>();

    public void save(Parcel parcel) {
        parcels.add(parcel);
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
                return;
            }
        }
    }
}
