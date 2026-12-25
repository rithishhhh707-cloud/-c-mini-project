#include "parking.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* Initializes all 20 slots as FREE and resets counters to zero. */
void init_lot(struct ParkingLot *lot)
{
    int i;

    for (i = 0; i < MAX_SLOTS; i++) {
        lot->slots[i].slot_number = i + 1;
        lot->slots[i].status = FREE;
        memset(&lot->slots[i].vehicle, 0, sizeof(lot->slots[i].vehicle));
    }

    lot->total_served = 0;
    lot->total_earnings = 0L;
}

/* Returns the hourly rate (in Rs.) based on the vehicle type. */
int get_hourly_rate(enum VehicleType type)
{
    switch (type) {
        case BIKE:
            return RATE_BIKE;
        case CAR:
            return RATE_CAR;
        case TRUCK:
            return RATE_TRUCK;
        default:
            return 0;
    }
}

/* Returns a display string for the given vehicle type. */
const char *get_type_name(enum VehicleType type)
{
    switch (type) {
        case BIKE:
            return "Bike";
        case CAR:
            return "Car";
        case TRUCK:
            return "Truck";
        default:
            return "Unknown";
    }
}

/* Converts a string to uppercase in place for consistent storage. */
void to_uppercase(char *str)
{
    size_t i;

    for (i = 0; str[i] != '\0'; i++) {
        /* Cast to unsigned char to avoid undefined behavior in toupper() */
        str[i] = (char)toupper((unsigned char)str[i]);
    }
}

/* Compares two strings without considering upper or lower case. */
int equals_ignore_case(const char *a, const char *b)
{
    size_t i = 0;

    while (a[i] != '\0' && b[i] != '\0') {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) {
            return 0;
        }
        i++;
    }

    return a[i] == b[i];
}

/* Checks that the vehicle number is 2 to 15 alphanumeric chars with no spaces. */
int is_valid_vehicle_number(const char *number)
{
    size_t len = strlen(number);
    size_t i;

    if (len < 2 || len > 15) {
        return 0;
    }

    for (i = 0; i < len; i++) {
        if (!isalnum((unsigned char)number[i])) {
            return 0;
        }
    }

    return 1;
}

/* Finds the 0-based index of the first FREE slot, or -1 if all are occupied. */
int find_free_slot(const struct ParkingLot *lot)
{
    int i;

    for (i = 0; i < MAX_SLOTS; i++) {
        if (lot->slots[i].status == FREE) {
            return i;
        }
    }

    return -1;
}

/* Finds the 0-based index of a parked vehicle (case-insensitive), or -1. */
int find_vehicle(const struct ParkingLot *lot, const char *number)
{
    int i;

    for (i = 0; i < MAX_SLOTS; i++) {
        if (lot->slots[i].status == OCCUPIED &&
            equals_ignore_case(lot->slots[i].vehicle.number, number)) {
            return i;
        }
    }

    return -1;
}

/* Parks a validated vehicle into the first available slot. */
int park_vehicle(struct ParkingLot *lot, const struct Vehicle *v)
{
    int slot_index;
    struct Vehicle copy;

    if (get_hourly_rate(v->type) == 0) {
        return -3;
    }

    if (find_vehicle(lot, v->number) != -1) {
        return -2;
    }

    slot_index = find_free_slot(lot);
    if (slot_index == -1) {
        return -1;
    }

    copy = *v;
    to_uppercase(copy.number);

    lot->slots[slot_index].vehicle = copy;
    lot->slots[slot_index].status = OCCUPIED;

    return lot->slots[slot_index].slot_number;
}

/* Removes a parked vehicle, computes its bill, updates totals, and frees the slot. */
int remove_vehicle(struct ParkingLot *lot, const char *number, int hours,
                   struct Vehicle *removed_out, int *slot_num_out, long *bill_out)
{
    int slot_index;
    long rate;
    long bill;

    if (hours < MIN_HOURS || hours > MAX_HOURS) {
        return -2;
    }

    slot_index = find_vehicle(lot, number);
    if (slot_index == -1) {
        return -1;
    }

    rate = (long)get_hourly_rate(lot->slots[slot_index].vehicle.type);
    bill = rate * (long)hours;

    /* Copy details out so main() can print the receipt after freeing the slot */
    *removed_out = lot->slots[slot_index].vehicle;
    *slot_num_out = lot->slots[slot_index].slot_number;
    *bill_out = bill;

    lot->slots[slot_index].status = FREE;
    memset(&lot->slots[slot_index].vehicle, 0, sizeof(lot->slots[slot_index].vehicle));

    lot->total_served += 1;
    lot->total_earnings += bill;

    return 0;
}

/* Prints the active union field matching the vehicle's type. */
void print_vehicle_detail(const struct Vehicle *v)
{
    switch (v->type) {
        case BIKE:
            printf("Helmets: %d", v->detail.helmets);
            break;
        case CAR:
            printf("Seats: %d", v->detail.seats);
            break;
        case TRUCK:
            printf("Load: %.2f t", v->detail.load_tonnes);
            break;
        default:
            printf("N/A");
            break;
    }
}

/* Prints a formatted table showing all 20 parking slots. */
void display_all_slots(const struct ParkingLot *lot)
{
    int i;

    printf("\n==============================================================================\n");
    printf("%-5s %-9s %-14s %-18s %-7s %-16s\n",
           "Slot", "Status", "Vehicle No.", "Owner", "Type", "Extra Detail");
    printf("------------------------------------------------------------------------------\n");

    for (i = 0; i < MAX_SLOTS; i++) {
        const struct Slot *s = &lot->slots[i];

        if (s->status == FREE) {
            printf("%-5d %-9s %-14s %-18s %-7s %-16s\n",
                   s->slot_number, "FREE", "-", "-", "-", "-");
        } else {
            printf("%-5d %-9s %-14s %-18.18s %-7s ",
                   s->slot_number,
                   "OCCUPIED",
                   s->vehicle.number,
                   s->vehicle.owner,
                   get_type_name(s->vehicle.type));
            print_vehicle_detail(&s->vehicle);
            printf("\n");
        }
    }

    printf("==============================================================================\n");
}

/* Counts and displays free slots and occupied slots grouped by vehicle type. */
void display_counts(const struct ParkingLot *lot)
{
    int i;
    int free_count = 0;
    int bike_count = 0;
    int car_count = 0;
    int truck_count = 0;
    int occupied_total;

    for (i = 0; i < MAX_SLOTS; i++) {
        if (lot->slots[i].status == FREE) {
            free_count++;
        } else {
            switch (lot->slots[i].vehicle.type) {
                case BIKE:
                    bike_count++;
                    break;
                case CAR:
                    car_count++;
                    break;
                case TRUCK:
                    truck_count++;
                    break;
                default:
                    break;
            }
        }
    }

    occupied_total = bike_count + car_count + truck_count;

    printf("\n--- Slot Availability & Vehicle Counts ---\n");
    printf("Total slots       : %d\n", MAX_SLOTS);
    printf("Free slots        : %d\n", free_count);
    printf("Occupied slots    : %d\n", occupied_total);
    printf("  Bikes  (Rs. %2d) : %d occupied\n", RATE_BIKE, bike_count);
    printf("  Cars   (Rs. %2d) : %d occupied\n", RATE_CAR, car_count);
    printf("  Trucks (Rs. %2d) : %d occupied\n", RATE_TRUCK, truck_count);
    printf("------------------------------------------\n");
}

/* Displays lifetime vehicles served and total earnings collected. */
void display_summary(const struct ParkingLot *lot)
{
    printf("\n--- Parking Lot Summary ---\n");
    printf("Total vehicles served : %d\n", lot->total_served);
    printf("Total earnings        : Rs. %ld\n", lot->total_earnings);
    printf("---------------------------\n");
}
