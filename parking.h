#ifndef PARKING_H
#define PARKING_H

/* Parking lot limits and charging rates (in Rs. per hour) */
#define MAX_SLOTS 20
#define VEH_NUM_LEN 20
#define OWNER_NAME_LEN 40
#define DATA_FILE "parking.dat"

#define RATE_BIKE 10
#define RATE_CAR 20
#define RATE_TRUCK 50

#define MIN_HOURS 1
#define MAX_HOURS 720

#define MIN_HELMETS 0
#define MAX_HELMETS 10
#define MIN_SEATS 1
#define MAX_SEATS 12
#define MIN_LOAD_TONNES 0.0f
#define MAX_LOAD_TONNES 100.0f

/* Types of vehicles allowed in the parking lot */
enum VehicleType {
    BIKE = 1,
    CAR,
    TRUCK
};

/* Current occupancy state of a parking slot */
enum SlotStatus {
    FREE = 0,
    OCCUPIED
};

/*
 * Union storing the one extra detail that depends on vehicle type.
 * Only the member matching Vehicle.type is valid at any time.
 */
union VehicleDetail {
    int helmets;       /* Used when type == BIKE  */
    int seats;         /* Used when type == CAR   */
    float load_tonnes; /* Used when type == TRUCK */
};

/* Details of a single parked vehicle */
struct Vehicle {
    char number[VEH_NUM_LEN];
    char owner[OWNER_NAME_LEN];
    enum VehicleType type;
    union VehicleDetail detail;
};

/* One numbered parking slot */
struct Slot {
    int slot_number;
    enum SlotStatus status;
    struct Vehicle vehicle;
};

/* Complete parking lot state saved to parking.dat */
struct ParkingLot {
    struct Slot slots[MAX_SLOTS];
    int total_served;
    long total_earnings;
};

/* --- Core parking operations (parking.c) --- */

/* Initializes all slots as FREE and resets totals to zero. */
void init_lot(struct ParkingLot *lot);

/* Returns the hourly rate (in Rs.) for the given vehicle type, or 0 if invalid. */
int get_hourly_rate(enum VehicleType type);

/* Returns a readable name ("Bike", "Car", "Truck") for the given vehicle type. */
const char *get_type_name(enum VehicleType type);

/* Converts all lowercase letters in a string to uppercase in place. */
void to_uppercase(char *str);

/* Returns 1 if two strings match ignoring letter case, otherwise 0. */
int equals_ignore_case(const char *a, const char *b);

/* Returns 1 if vehicle number has 2-15 letters/digits (no spaces), else 0. */
int is_valid_vehicle_number(const char *number);

/* Returns the 0-based index of the first FREE slot, or -1 if the lot is full. */
int find_free_slot(const struct ParkingLot *lot);

/* Returns the 0-based slot index matching a vehicle number, or -1 if not found. */
int find_vehicle(const struct ParkingLot *lot, const char *number);

/*
 * Parks a vehicle in the first free slot.
 * Returns slot number (1..MAX_SLOTS) on success,
 * -1 if full, -2 if duplicate vehicle number, -3 if invalid type.
 */
int park_vehicle(struct ParkingLot *lot, const struct Vehicle *v);

/*
 * Removes a parked vehicle, computes the bill, updates totals, and frees the slot.
 * Returns 0 on success, -1 if vehicle not found, -2 if hours out of range.
 */
int remove_vehicle(struct ParkingLot *lot, const char *number, int hours,
                   struct Vehicle *removed_out, int *slot_num_out, long *bill_out);

/* Prints the vehicle-type-specific union detail. */
void print_vehicle_detail(const struct Vehicle *v);

/* Displays a table of all 20 parking slots and their status. */
void display_all_slots(const struct ParkingLot *lot);

/* Displays free slot count and occupied counts grouped by vehicle type. */
void display_counts(const struct ParkingLot *lot);

/* Displays total vehicles served and total earnings collected. */
void display_summary(const struct ParkingLot *lot);

/* --- File handling operations (fileio.c) --- */

/*
 * Saves the ParkingLot struct to the binary file.
 * Returns 0 on success, -1 on failure.
 */
int save_lot(const struct ParkingLot *lot, const char *filename);

/*
 * Loads and validates the ParkingLot struct from the binary file.
 * Returns 0 if loaded, 1 if file is missing (fresh start),
 * -1 if file is damaged/invalid, -2 if file cannot be opened/read.
 */
int load_lot(struct ParkingLot *lot, const char *filename);

#endif /* PARKING_H */
