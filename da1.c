#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <emscripten.h>

#define ROWS 5
#define COLS 10
#define MAX_SHOWS 3
#define PRICE 150

// ---------- INPUT ----------
int getInt(const char *msg) {
    int x = EM_ASM_INT({
        var val = prompt(UTF8ToString($0));
        if (val === null) return -1;
        val = val.trim();
        if (val === "") return -1;
        var num = parseInt(val);
        if (isNaN(num)) return -1;
        return num;
    }, msg);
    return x;
}

void getString(char *str) {
    EM_ASM({
        var val = prompt("Enter name:");
        if (val === null) val = "";

        // limit length strictly
        val = val.substring(0, 49);

        // write char by char safely
        for (var i = 0; i < val.length; i++) {
            HEAPU8[$0 + i] = val.charCodeAt(i);
        }

        HEAPU8[$0 + val.length] = 0; // null terminate
    }, str);
}

// ---------- STRUCTS ----------
struct Show {
    int id;
    char name[50];
    int seats[ROWS][COLS];
};

struct Booking {
    int bookingID;
    char customerName[50];
    int showID;
    int seatCount;
    int seats[10];
    float totalAmount;
};

// ---------- GLOBAL ----------
struct Show shows[MAX_SHOWS];
int bookingCounter = 100;

// ---------- INIT ----------
void initializeShows() {
    char *names[MAX_SHOWS] = {"Avengers", "Interstellar", "Barbie"};

    for (int i = 0; i < MAX_SHOWS; i++) {
        shows[i].id = i + 1;
        strcpy(shows[i].name, names[i]);

        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++)
                shows[i].seats[r][c] = 0;
    }
}

// ---------- DISPLAY ----------
void displayShows() {
    printf("\nAvailable Shows:\n");
    for (int i = 0; i < MAX_SHOWS; i++)
        printf("%d. %s\n", shows[i].id, shows[i].name);
}

void displaySeats(int showIndex) {
    printf("\nSeat Layout:\n");

    int seat = 1;
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            printf("%2d(%c) ", seat, shows[showIndex].seats[r][c] ? 'X' : 'O');
            seat++;
        }
        printf("\n");
    }
}

// ---------- BOOK ----------
void bookTicket() {
    displayShows();

    int showID = getInt("Enter Show ID:");
    if (showID == -1) return;

    if (showID < 1 || showID > MAX_SHOWS) {
        printf("Invalid Show!\n");
        return;
    }

    int idx = showID - 1;
    displaySeats(idx);

    int count = getInt("Enter number of seats:");
    if (count == -1) return;

    if (count <= 0 || count > 10) {
        printf("Invalid seat count!\n");
        return;
    }

    struct Booking b;
    b.bookingID = bookingCounter++;
    b.showID = showID;
    b.seatCount = count;

    getString(b.customerName);

    for (int i = 0; i < count; i++) {
        int s = getInt("Enter seat number:");
        if (s == -1) return;

        int r = (s - 1) / COLS;
        int c = (s - 1) % COLS;

        if (s < 1 || s > 50 || shows[idx].seats[r][c]) {
            printf("Invalid or booked seat!\n");
            i--;
            continue;
        }

        shows[idx].seats[r][c] = 1;
        b.seats[i] = s;
    }

    b.totalAmount = count * PRICE;

    printf("\nBooking ID: %d\n", b.bookingID);
    printf("Name: %s\n", b.customerName);
    printf("Total: %.2f\n", b.totalAmount);
}

// ---------- VIEW ----------
void viewBooking() {
    int id = getInt("Enter Booking ID:");
    if (id == -1) return;

    printf("Searching booking...\n");
}

// ---------- REPORT ----------
void occupancyReport() {
    for (int i = 0; i < MAX_SHOWS; i++) {
        int booked = 0;

        for (int r = 0; r < ROWS; r++)
            for (int c = 0; c < COLS; c++)
                if (shows[i].seats[r][c]) booked++;

        printf("\n%s: %d/%d booked (%.2f%%)\n",
               shows[i].name,
               booked,
               ROWS * COLS,
               (booked * 100.0) / (ROWS * COLS));
    }
}

// ---------- MAIN ----------
int main() {
    setbuf(stdout, NULL);
    initializeShows();

    int running = 1;

    while (running) {
        printf("\n===== MOVIE BOOKING SYSTEM =====\n");
        printf("1. View Shows\n");
        printf("2. Book Ticket\n");
        printf("3. View Booking\n");
        printf("4. Occupancy Report\n");
        printf("5. Exit\n");

        int choice = getInt("Enter your choice:");

        if (choice == -1) {
            printf("Cancelled.\n");
            continue;
        }

        switch (choice) {
            case 1: displayShows(); break;
            case 2: bookTicket(); break;
            case 3: viewBooking(); break;
            case 4: occupancyReport(); break;
            case 5: running = 0; break;
            default: printf("Invalid choice!\n");
        }
    }

    printf("Program exited.\n");
    return 0;
}