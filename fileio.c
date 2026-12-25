#include "parking.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

/* Checks whether a loaded ParkingLot struct contains valid, undamaged data. */
static int is_valid_lot(const struct ParkingLot *lot)
{
    int i;
    int j;

    if (lot->total_served < 0 || lot->total_earnings < 0) {
        return 0;
    }

    for (i = 0; i < MAX_SLOTS; i++) {
        const struct Slot *s = &lot->slots[i];

        if (s->slot_number != i + 1) {
            return 0;
        }

        if (s->status != FREE && s->status != OCCUPIED) {
            return 0;
        }

        if (s->status == OCCUPIED) {
            const struct Vehicle *v = &s->vehicle;

            /* Ensure both strings are safely null-terminated inside the buffer */
            if (v->number[VEH_NUM_LEN - 1] != '\0' ||
                v->owner[OWNER_NAME_LEN - 1] != '\0') {
                return 0;
            }

            if (!is_valid_vehicle_number(v->number) || v->owner[0] == '\0') {
                return 0;
            }

            switch (v->type) {
                case BIKE:
                    if (v->detail.helmets < MIN_HELMETS ||
                        v->detail.helmets > MAX_HELMETS) {
                        return 0;
                    }
                    break;
                case CAR:
                    if (v->detail.seats < MIN_SEATS ||
                        v->detail.seats > MAX_SEATS) {
                        return 0;
                    }
                    break;
                case TRUCK:
                    /* Checking x != x detects NaN values without math.h */
                    if (v->detail.load_tonnes != v->detail.load_tonnes ||
                        v->detail.load_tonnes < MIN_LOAD_TONNES ||
                        v->detail.load_tonnes > MAX_LOAD_TONNES) {
                        return 0;
                    }
                    break;
                default:
                    return 0;
            }

            /* Reject files that contain duplicate parked vehicle numbers */
            for (j = 0; j < i; j++) {
                if (lot->slots[j].status == OCCUPIED &&
                    equals_ignore_case(lot->slots[j].vehicle.number, v->number)) {
                    return 0;
                }
            }
        }
    }

    return 1;
}

/* Saves the complete ParkingLot structure to a binary file. */
int save_lot(const struct ParkingLot *lot, const char *filename)
{
    FILE *fp = fopen(filename, "wb");

    if (fp == NULL) {
        return -1;
    }

    if (fwrite(lot, sizeof(*lot), 1, fp) != 1) {
        fclose(fp);
        return -1;
    }

    if (fclose(fp) != 0) {
        return -1;
    }

    return 0;
}

/* Loads the ParkingLot structure from file and validates its integrity. */
int load_lot(struct ParkingLot *lot, const char *filename)
{
    struct ParkingLot temp;
    FILE *fp;
    int extra_byte;

    init_lot(lot);

    errno = 0;
    fp = fopen(filename, "rb");
    if (fp == NULL) {
        if (errno == ENOENT) {
            return 1; /* File does not exist yet (first run) */
        }
        return -2;
    }

    if (fread(&temp, sizeof(temp), 1, fp) != 1) {
        fclose(fp);
        return -1; /* File is empty or shorter than expected */
    }

    /* Extra bytes beyond sizeof(temp) indicate a corrupted or wrong file */
    extra_byte = fgetc(fp);
    fclose(fp);

    if (extra_byte != EOF || !is_valid_lot(&temp)) {
        return -1;
    }

    *lot = temp;
    return 0;
}
