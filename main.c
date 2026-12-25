#include "parking.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Reads one line from stdin into buf and removes the trailing newline.
 * Discards extra characters if the line is longer than size - 1.
 * Returns 1 on success, or 0 on end-of-file / read error.
 */
static int read_line(char *buf, int size)
{
    size_t len;

    if (fgets(buf, size, stdin) == NULL) {
        return 0;
    }

    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
        len--;
    } else if (len == (size_t)(size - 1)) {
        /* Clear the rest of an overly long input line */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }

    /* Remove Windows carriage return if present */
    if (len > 0 && buf[len - 1] == '\r') {
        buf[len - 1] = '\0';
    }

    return 1;
}

/* Trims leading and trailing spaces from a string in place. */
static void trim_whitespace(char *str)
{
    size_t start = 0;
    size_t len = strlen(str);
    size_t i;

    while (str[start] != '\0' && isspace((unsigned char)str[start])) {
        start++;
    }

    while (len > start && isspace((unsigned char)str[len - 1])) {
        len--;
    }

    for (i = 0; i < len - start; i++) {
        str[i] = str[start + i];
    }
    str[len - start] = '\0';
}

/*
 * Prompts repeatedly until the user enters a whole number in [min_val, max_val].
 * Returns 1 on success, or 0 on EOF.
 */
static int read_int_in_range(const char *prompt, int min_val, int max_val, int *out)
{
    char line[64];

    for (;;) {
        char *endptr;
        long val;

        printf("%s", prompt);
        if (!read_line(line, (int)sizeof(line))) {
            return 0;
        }

        trim_whitespace(line);
        if (line[0] == '\0') {
            printf("Invalid input. Please enter a whole number from %d to %d.\n",
                   min_val, max_val);
            continue;
        }

        errno = 0;
        val = strtol(line, &endptr, 10);

        if (errno == ERANGE || *endptr != '\0' || val < min_val || val > max_val) {
            printf("Invalid input. Please enter a whole number from %d to %d.\n",
                   min_val, max_val);
            continue;
        }

        *out = (int)val;
        return 1;
    }
}

/*
 * Prompts repeatedly until the user enters a decimal number in [min_val, max_val].
 * Returns 1 on success, or 0 on EOF.
 */
static int read_float_in_range(const char *prompt, float min_val, float max_val, float *out)
{
    char line[64];

    for (;;) {
        char *endptr;
        double val;

        printf("%s", prompt);
        if (!read_line(line, (int)sizeof(line))) {
            return 0;
        }

        trim_whitespace(line);
        if (line[0] == '\0') {
            printf("Invalid input. Please enter a number from %.1f to %.1f.\n",
                   min_val, max_val);
            continue;
        }

        errno = 0;
        val = strtod(line, &endptr);

        /* Reject non-numeric text, overflow, NaN, and out-of-range values */
        if (errno == ERANGE || *endptr != '\0' || val != val ||
            val < (double)min_val || val > (double)max_val) {
            printf("Invalid input. Please enter a number from %.1f to %.1f.\n",
                   min_val, max_val);
            continue;
        }

        *out = (float)val;
        return 1;
    }
}

/* Prompts until a valid vehicle number (no spaces, 2-15 alphanumeric chars) is entered. */
static int read_vehicle_number(const char *prompt, char *out, int size)
{
    for (;;) {
        printf("%s", prompt);
        if (!read_line(out, size)) {
            return 0;
        }

        trim_whitespace(out);
        if (!is_valid_vehicle_number(out)) {
            printf("Invalid vehicle number. Use 2 to 15 letters/digits without spaces (e.g., TN38AB1234).\n");
            continue;
        }

        return 1;
    }
}

/* Prompts until a non-empty owner name is entered. */
static int read_owner_name(const char *prompt, char *out, int size)
{
    for (;;) {
        printf("%s", prompt);
        if (!read_line(out, size)) {
            return 0;
        }

        trim_whitespace(out);
        if (out[0] == '\0') {
            printf("Owner name cannot be empty.\n");
            continue;
        }

        return 1;
    }
}

/* Attempts to save the lot and alerts the user if saving fails. */
static void save_with_message(const struct ParkingLot *lot)
{
    if (save_lot(lot, DATA_FILE) != 0) {
        printf("Warning: Failed to save data to %s!\n", DATA_FILE);
    }
}

/* Prints the main menu options. */
static void print_menu(void)
{
    printf("\n========================================\n");
    printf("     PARKING LOT MANAGEMENT SYSTEM\n");
    printf("========================================\n");
    printf("1. Park a vehicle\n");
    printf("2. Remove a vehicle and print bill\n");
    printf("3. Search by vehicle number\n");
    printf("4. Display all slots\n");
    printf("5. Show free and occupied counts by type\n");
    printf("6. Show total vehicles served and earnings\n");
    printf("7. Exit\n");
    printf("========================================\n");
}

/* Handles Menu Option 1: park a new vehicle. */
static int handle_park(struct ParkingLot *lot)
{
    struct Vehicle v;
    int type_choice;
    int slot_number;

    memset(&v, 0, sizeof(v));

    if (find_free_slot(lot) == -1) {
        printf("\nError: Parking lot is FULL (all %d slots occupied).\n", MAX_SLOTS);
        return 1;
    }

    printf("\n--- Park a Vehicle ---\n");
    if (!read_vehicle_number("Enter vehicle number (no spaces, e.g. TN38AB1234): ",
                             v.number, VEH_NUM_LEN)) {
        return 0;
    }

    /* Check duplicate before asking remaining questions */
    if (find_vehicle(lot, v.number) != -1) {
        printf("Error: Vehicle %s is already parked in the lot.\n", v.number);
        return 1;
    }

    if (!read_owner_name("Enter owner name: ", v.owner, OWNER_NAME_LEN)) {
        return 0;
    }

    printf("Vehicle types: 1 = Bike (Rs. %d/hr), 2 = Car (Rs. %d/hr), 3 = Truck (Rs. %d/hr)\n",
           RATE_BIKE, RATE_CAR, RATE_TRUCK);
    if (!read_int_in_range("Select vehicle type (1-3): ", BIKE, TRUCK, &type_choice)) {
        return 0;
    }
    v.type = (enum VehicleType)type_choice;

    /* Read the union member that matches the chosen vehicle type */
    switch (v.type) {
        case BIKE:
            if (!read_int_in_range("Number of helmets left (0-10): ",
                                   MIN_HELMETS, MAX_HELMETS, &v.detail.helmets)) {
                return 0;
            }
            break;
        case CAR:
            if (!read_int_in_range("Number of seats (1-12): ",
                                   MIN_SEATS, MAX_SEATS, &v.detail.seats)) {
                return 0;
            }
            break;
        case TRUCK:
            if (!read_float_in_range("Load in tonnes (0.0-100.0): ",
                                     MIN_LOAD_TONNES, MAX_LOAD_TONNES, &v.detail.load_tonnes)) {
                return 0;
            }
            break;
    }

    slot_number = park_vehicle(lot, &v);
    if (slot_number > 0) {
        to_uppercase(v.number);
        printf("\nVehicle parked successfully!\n");
        printf("Assigned Slot : %d\n", slot_number);
        printf("Vehicle No.   : %s\n", v.number);
        printf("Type          : %s (Rs. %d/hr)\n",
               get_type_name(v.type), get_hourly_rate(v.type));
        printf("Extra Detail  : ");
        print_vehicle_detail(&v);
        printf("\n");
        save_with_message(lot);
    } else if (slot_number == -1) {
        printf("Error: Parking lot is FULL.\n");
    } else if (slot_number == -2) {
        printf("Error: Vehicle %s is already parked.\n", v.number);
    } else {
        printf("Error: Invalid vehicle type.\n");
    }

    return 1;
}

/* Handles Menu Option 2: remove a vehicle and print the bill. */
static int handle_remove(struct ParkingLot *lot)
{
    char veh_num[VEH_NUM_LEN];
    struct Vehicle removed;
    int hours;
    int slot_number;
    long bill;
    int result;

    printf("\n--- Remove a Vehicle ---\n");
    if (!read_vehicle_number("Enter vehicle number to remove: ", veh_num, VEH_NUM_LEN)) {
        return 0;
    }

    /* Stop early if the vehicle is not currently parked */
    if (find_vehicle(lot, veh_num) == -1) {
        printf("Error: Vehicle %s was not found in the parking lot.\n", veh_num);
        return 1;
    }

    if (!read_int_in_range("Enter hours parked (1-720): ", MIN_HOURS, MAX_HOURS, &hours)) {
        return 0;
    }

    result = remove_vehicle(lot, veh_num, hours, &removed, &slot_number, &bill);
    if (result == 0) {
        printf("\n================ PARKING BILL ================\n");
        printf("Slot Number   : %d\n", slot_number);
        printf("Vehicle No.   : %s\n", removed.number);
        printf("Owner Name    : %s\n", removed.owner);
        printf("Vehicle Type  : %s\n", get_type_name(removed.type));
        printf("Extra Detail  : ");
        print_vehicle_detail(&removed);
        printf("\n");
        printf("Hourly Rate   : Rs. %d\n", get_hourly_rate(removed.type));
        printf("Hours Parked  : %d\n", hours);
        printf("----------------------------------------------\n");
        printf("Total Charge  : Rs. %ld\n", bill);
        printf("==============================================\n");
        printf("Slot %d is now FREE.\n", slot_number);
        save_with_message(lot);
    } else if (result == -1) {
        printf("Error: Vehicle %s was not found.\n", veh_num);
    } else {
        printf("Error: Hours must be between %d and %d.\n", MIN_HOURS, MAX_HOURS);
    }

    return 1;
}

/* Handles Menu Option 3: search for a parked vehicle by number. */
static int handle_search(const struct ParkingLot *lot)
{
    char veh_num[VEH_NUM_LEN];
    int slot_index;

    printf("\n--- Search Vehicle ---\n");
    if (!read_vehicle_number("Enter vehicle number to search: ", veh_num, VEH_NUM_LEN)) {
        return 0;
    }

    slot_index = find_vehicle(lot, veh_num);
    if (slot_index == -1) {
        printf("Vehicle %s is not currently parked in the lot.\n", veh_num);
    } else {
        const struct Slot *s = &lot->slots[slot_index];
        printf("\nVehicle found!\n");
        printf("Slot Number   : %d\n", s->slot_number);
        printf("Vehicle No.   : %s\n", s->vehicle.number);
        printf("Owner Name    : %s\n", s->vehicle.owner);
        printf("Vehicle Type  : %s (Rs. %d/hr)\n",
               get_type_name(s->vehicle.type), get_hourly_rate(s->vehicle.type));
        printf("Extra Detail  : ");
        print_vehicle_detail(&s->vehicle);
        printf("\n");
    }

    return 1;
}

/* Program entry point: loads saved data and runs the main menu loop. */
int main(void)
{
    struct ParkingLot lot;
    int load_status;
    int choice;

    load_status = load_lot(&lot, DATA_FILE);
    if (load_status == 0) {
        printf("Loaded existing parking data from %s.\n", DATA_FILE);
    } else if (load_status == 1) {
        printf("No saved file (%s) found. Starting with an empty parking lot.\n",
               DATA_FILE);
    } else if (load_status == -1) {
        printf("Warning: %s is damaged or invalid. Starting with an empty lot.\n",
               DATA_FILE);
    } else {
        printf("Warning: Could not read %s. Starting with an empty lot.\n",
               DATA_FILE);
    }

    for (;;) {
        int keep_going = 1;

        print_menu();
        if (!read_int_in_range("Enter your choice (1-7): ", 1, 7, &choice)) {
            printf("\nEnd of input reached. Exiting.\n");
            break;
        }

        switch (choice) {
            case 1:
                keep_going = handle_park(&lot);
                break;
            case 2:
                keep_going = handle_remove(&lot);
                break;
            case 3:
                keep_going = handle_search(&lot);
                break;
            case 4:
                display_all_slots(&lot);
                break;
            case 5:
                display_counts(&lot);
                break;
            case 6:
                display_summary(&lot);
                break;
            case 7:
                save_with_message(&lot);
                printf("Thank you for using Parking Lot Management System. Goodbye!\n");
                return 0;
            default:
                printf("Invalid choice.\n");
                break;
        }

        if (!keep_going) {
            printf("\nEnd of input reached. Exiting.\n");
            break;
        }
    }

    return 0;
}
