package ch.diego.delivery;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;

import java.nio.file.Path;
import java.util.ArrayList;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

/**
 * Tests the acceptance criteria of the task
 */
public class ShipmentServiceTest {
    /**
     * counts the sent notifications instead of printing them
     */
    static class CountingNotification implements NotificationService {
        int sent = 0;

        public String getName() {
            return "Counter";
        }

        public void send(Parcel parcel, String message) {
            sent++;
        }
    }

    CountingNotification notification;
    ShipmentService service;
    Parcel parcel;

    @BeforeEach
    void setUp() {
        notification = new CountingNotification();
        service = new ShipmentService(new InMemoryShipmentRepository(), notification);
        parcel = service.registerParcel("Bern", 2);
    }

    @Test
    void quotesTwoKgParcel() {
        assertEquals(9, service.quote(parcel, new StandardDelivery(), new RegularPricing()));
        assertEquals(20, service.quote(parcel, new ExpressDelivery(), new RegularPricing()));
        assertEquals(7.65, service.quote(parcel, new StandardDelivery(), new BusinessPricing()));
        assertEquals(17, service.quote(parcel, new ExpressDelivery(), new BusinessPricing()));
        assertEquals(2, service.quote(parcel, new EcoDelivery(), new PromotionPricing()));
    }

    @Test
    void promotionNeverBelowZero() {
        assertEquals(0, new PromotionPricing().calculatePrice(3));
    }

    @Test
    void rejectsUnsupportedWeights() {
        Parcel heavy = service.registerParcel("Basel", 12);
        assertThrows(IllegalArgumentException.class, () -> service.quote(heavy, new ExpressDelivery(), new RegularPricing()));
        assertThrows(IllegalArgumentException.class, () -> service.registerParcel("Basel", 0));
        assertThrows(IllegalArgumentException.class, () -> service.registerParcel("Basel", -1));

        ArrayList<DeliveryMethod> all = new ArrayList<DeliveryMethod>();
        all.add(new StandardDelivery());
        all.add(new ExpressDelivery());
        all.add(new EcoDelivery());
        assertEquals(2, service.getEligibleMethods(heavy, all).size());
    }

    @Test
    void rejectsUnknownIds() {
        assertThrows(IllegalArgumentException.class, () -> service.getParcel(99));
        assertThrows(IllegalArgumentException.class, () -> service.markDelivered(99));
    }

    @Test
    void bookAndDeliverUpdateStatusAndNotify() {
        assertThrows(IllegalStateException.class, () -> service.markDelivered(parcel.id));

        service.book(parcel.id, new StandardDelivery(), new BusinessPricing());
        assertEquals(ShipmentStatus.BOOKED, service.getParcel(parcel.id).status);
        assertEquals(7.65, service.getParcel(parcel.id).price);
        assertEquals(1, notification.sent);
        assertThrows(IllegalStateException.class, () -> service.book(parcel.id, new StandardDelivery(), new RegularPricing()));

        service.markDelivered(parcel.id);
        assertEquals(ShipmentStatus.DELIVERED, service.getParcel(parcel.id).status);
        assertEquals(2, notification.sent);
        assertThrows(IllegalStateException.class, () -> service.markDelivered(parcel.id));
    }

    @Test
    void fileRepositoryKeepsStatusAfterRestart(@TempDir Path dir) {
        String file = dir.resolve("parcels.csv").toString();
        ShipmentService first = new ShipmentService(new FileShipmentRepository(file), notification);
        Parcel p = first.registerParcel("Zürich", 2);
        first.book(p.id, new EcoDelivery(), new PromotionPricing());

        ShipmentService restarted = new ShipmentService(new FileShipmentRepository(file), notification);
        Parcel loaded = restarted.getParcel(p.id);
        assertEquals(ShipmentStatus.BOOKED, loaded.status);
        assertEquals("Zürich", loaded.destination);
        assertEquals("Eco Delivery", loaded.deliveryMethod);
        assertEquals(2, loaded.price);
    }
}
