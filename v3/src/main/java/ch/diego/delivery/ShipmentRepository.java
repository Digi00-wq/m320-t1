package ch.diego.delivery;

import java.util.ArrayList;

//Storage for all parcels
public interface ShipmentRepository {
    /**
     * stores a new parcel
     *
     * @param parcel parcel to store
     */
    void save(Parcel parcel);

    /**
     * @param id id of the parcel
     * @return the parcel or null if the id is unknown
     */
    Parcel findById(int id);

    /**
     * @return all stored parcels
     */
    ArrayList<Parcel> findAll();

    /**
     * overwrites a stored parcel with the same id
     *
     * @param parcel parcel with the new values
     */
    void update(Parcel parcel);
}
