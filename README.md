# Parking Lot Management System

A menu-driven **Parking Lot Management System** written in C11 for the mini project of **26GE005 Problem Solving Using C** at **Bannari Amman Institute of Technology, Sathyamangalam** (B.E. Computer Science and Engineering, Academic Year 2026–27, Semester I).

## Features

- Manages **20 parking slots** numbered `1` to `20`.
- Supports three vehicle types with fixed hourly rates (printed as `Rs.` for Windows console compatibility):
  - **Bike:** Rs. 10 / hour (stores number of helmets left)
  - **Car:** Rs. 20 / hour (stores number of seats)
  - **Truck:** Rs. 50 / hour (stores load in tonnes)
- **Menu options:**
  1. Park a vehicle (assigns the first free slot)
  2. Remove a vehicle and print bill (whole hours `1` to `720`, frees the slot)
  3. Search by vehicle number (case-insensitive)
  4. Display all 20 slots in a formatted table
  5. Show free and occupied counts by vehicle type
  6. Show total vehicles served and total earnings
  7. Exit
- **Strong input validation:** Rejects duplicate parked vehicle numbers (case-insensitive), full lot, invalid vehicle types, spaces in vehicle numbers, negative/out-of-range/non-numeric input, and unknown vehicle numbers — without entering an infinite loop.
- **Automatic persistence:** Saves the entire `ParkingLot` structure to `parking.dat` after every change and loads/validates it at startup. Safely handles missing or corrupted files and reports failed saves.

## C Concepts Used

| Concept | Where It Is Used |
|---|---|
| `enum VehicleType` & `enum SlotStatus` | `parking.h`, `parking.c`, `main.c` (`BIKE = 1`, `CAR`, `TRUCK`; `FREE`, `OCCUPIED`) |
| `union VehicleDetail` | `parking.h` — stores helmets (bike), seats (car), or load in tonnes (truck) sharing the same memory |
| `struct Vehicle`, `struct Slot`, `struct ParkingLot` | `parking.h` — nested structures holding the 20-slot array, served count, and total earnings |
| Arrays of structures | `struct Slot slots[MAX_SLOTS]` inside `struct ParkingLot` |
| Strings & character handling | Vehicle numbers, owner names, `equals_ignore_case()`, `to_uppercase()`, `is_valid_vehicle_number()` |
| Pointers to structures | Passed to parking, display, search, removal, and file I/O functions |
| Functions & prototypes | Modular split across `parking.h`, `parking.c`, `fileio.c`, and `main.c` |
| Control statements | `switch`, `for`, `while`, `if-else` for menus, validation, and lookups |
| Binary file handling | `fopen`, `fread`, `fwrite`, `fgetc`, `fclose` in `fileio.c` with corruption checks |

No global variables and no dynamic memory allocation are used.

## File Structure

```text
c-mini-project/
├── main.c          # Main menu loop, user prompts, and safe input validation
├── parking.c       # Core parking, search, removal/billing, and display logic
├── fileio.c        # Binary save/load and integrity checks for parking.dat
├── parking.h       # Shared constants, enums, union, structs, and prototypes
├── screenshots/    # Real screenshots of the running console program
├── .gitignore      # Excludes compiled binary, parking.dat, VIVA_GUIDE.md, reports
└── README.md       # Project documentation
```

## How to Compile and Run (Windows)

Requires **GCC** (MinGW-w64 / WinLibs).

```powershell
# Compile with strict C11 warnings enabled (0 errors, 0 warnings)
gcc -std=c11 -Wall -Wextra -pedantic main.c parking.c fileio.c -o parking

# Run the program
.\parking.exe
```

## Screenshots

### 1. Main Menu
![Main Menu](screenshots/01_main_menu.png)

### 2. Park a Vehicle
![Park a Vehicle](screenshots/02_park_vehicle.png)

### 3. Remove Vehicle and Print Bill
![Remove Vehicle and Bill](screenshots/03_remove_bill.png)

### 4. Search by Vehicle Number (Case-Insensitive)
![Search Vehicle](screenshots/04_search_vehicle.png)

### 5. Display All 20 Slots
![Display All Slots](screenshots/05_display_slots.png)

### 6. Slot Counts and Total Earnings
![Counts and Earnings](screenshots/06_counts_earnings.png)

### 7. Error Handling (Duplicate Vehicle & Invalid Input)
![Error Case](screenshots/07_error_case.png)

## Team Members

| No. | Name | Register Number | Contribution |
|---|---|---|---|
| 1 | RITHISH B | 7376261CS345 | Program design, data structures, vehicle entry |
| 2 | NOORUL AFRIN S | 7376261CS314 | Vehicle exit, billing, file handling |
| 3 | RAKUL T | 7376261CS334 | Testing, report, GitHub repository |

**Course Faculty:** Dr. P. Rajesh Kanna  
**Submission Date:** 26.12.2026
