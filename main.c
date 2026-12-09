// ==============================================
// RAILSMART 5.0 - C BACKEND
// Railway Reservation and Waiting List System
//
// Data Structures:
// 1. Array - Confirmed Passengers
// 2. Circular FIFO Queue - Waiting Passengers
// 3. Array - Cancelled Passengers
//
// API Server: Mongoose
// ==============================================

#include "mongoose.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <ctype.h>

#define TOTAL_SEATS 4
#define MAX_PASSENGERS 200
#define NAME_SIZE 100
#define STATION_SIZE 50
#define PNR_SIZE 20

// ==============================================
// PASSENGER STRUCTURE
// ==============================================

typedef struct {
    char name[NAME_SIZE];
    int age;
    char from[STATION_SIZE];
    char to[STATION_SIZE];
    char pnr[PNR_SIZE];
    char journeyDate[30];
    char status[20];
    int seatNumber;
    int waitingNumber;
    int fare;
    char cancelledAt[30];
} Passenger;

// ==============================================
// DATA STRUCTURES
// ==============================================

Passenger confirmedPassengers[MAX_PASSENGERS];
int confirmedCount = 0;

Passenger waitingQueue[MAX_PASSENGERS];
int queueFront = 0;
int waitingCount = 0;

Passenger cancelledPassengers[MAX_PASSENGERS];
int cancelledCount = 0;

// ==============================================
// STATION LIST
// ==============================================

const char *stations[] = {
    "Mysuru",
    "Mandya",
    "Maddur",
    "Ramanagara",
    "Bengaluru",
    "Tumakuru",
    "Arsikere",
    "Hassan",
    "Mangaluru"
};

#define STATION_COUNT 9

// ==============================================
// COMMON CORS HEADERS
// ==============================================

static const char *HEADERS =
    "Content-Type: application/json\r\n"
    "Access-Control-Allow-Origin: *\r\n"
    "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
    "Access-Control-Allow-Headers: Content-Type\r\n";

// ==============================================
// HELPER FUNCTIONS
// ==============================================

int isBlank(const char *text) {
    if (text == NULL || *text == '\0') {
        return 1;
    }

    while (*text) {
        if (!isspace((unsigned char)*text)) {
            return 0;
        }
        text++;
    }

    return 1;
}

// ==============================================
// CANCELLATION TIMESTAMP
// ==============================================

void setCancellationTime(Passenger *p) {
    time_t now = time(NULL);
    struct tm *local = localtime(&now);

    if (local != NULL) {
        strftime(
            p->cancelledAt,
            sizeof(p->cancelledAt),
            "%d-%m-%Y %I:%M:%S %p",
            local
        );
    } else {
        strcpy(p->cancelledAt, "Time unavailable");
    }
}

// ==============================================
// FIFO QUEUE OPERATIONS
// ==============================================

int enqueue(Passenger passenger) {

    if (waitingCount >= MAX_PASSENGERS) {
        return 0;
    }

    int index = (queueFront + waitingCount) % MAX_PASSENGERS;

    waitingQueue[index] = passenger;

    waitingCount++;

    return 1;
}

int dequeue(Passenger *passenger) {

    if (waitingCount == 0) {
        return 0;
    }

    *passenger = waitingQueue[queueFront];

    queueFront = (queueFront + 1) % MAX_PASSENGERS;

    waitingCount--;

    if (waitingCount == 0) {
        queueFront = 0;
    }

    return 1;
}

// ==============================================
// ARRAY OPERATIONS
// ==============================================

int insertConfirmed(Passenger *passenger) {

    if (confirmedCount >= TOTAL_SEATS) {
        return 0;
    }

    passenger->seatNumber = confirmedCount + 1;
    passenger->waitingNumber = 0;

    strcpy(passenger->status, "CONFIRMED");

    confirmedPassengers[confirmedCount] = *passenger;

    confirmedCount++;

    return 1;
}

void deleteConfirmed(int index) {

    if (index < 0 || index >= confirmedCount) {
        return;
    }

    for (int i = index; i < confirmedCount - 1; i++) {
        confirmedPassengers[i] = confirmedPassengers[i + 1];
    }

    confirmedCount--;

    for (int i = 0; i < confirmedCount; i++) {
        confirmedPassengers[i].seatNumber = i + 1;
    }
}

// ==============================================
// SEARCH PASSENGER
// ==============================================

int findPassenger(const char *pnr, int *isWaiting) {

    for (int i = 0; i < confirmedCount; i++) {

        if (strcasecmp(confirmedPassengers[i].pnr, pnr) == 0) {

            *isWaiting = 0;

            return i;
        }
    }

    for (int i = 0; i < waitingCount; i++) {

        int actualIndex = (queueFront + i) % MAX_PASSENGERS;

        if (strcasecmp(waitingQueue[actualIndex].pnr, pnr) == 0) {

            *isWaiting = 1;

            return i;
        }
    }

    return -1;
}

// ==============================================
// PNR GENERATION
// ==============================================

void generatePNR(char *pnr) {

    static unsigned int counter = 100000;

    snprintf(
        pnr,
        PNR_SIZE,
        "RS%06u",
        counter++
    );
}

// ==============================================
// STATION VALIDATION
// ==============================================

int getStationIndex(const char *station) {

    for (int i = 0; i < STATION_COUNT; i++) {

        if (strcasecmp(stations[i], station) == 0) {
            return i;
        }
    }

    return -1;
}

int validateJourney(const char *from, const char *to) {

    int fromIndex = getStationIndex(from);
    int toIndex = getStationIndex(to);

    if (fromIndex == -1 || toIndex == -1) {
        return 0;
    }

    return fromIndex < toIndex;
}

// ==============================================
// BOOK TICKET
//
// Return:
// 1 = Confirmed
// 2 = Waiting
// 0 = Failed
// ==============================================

int bookTicket(Passenger *passenger) {

    if (
        confirmedCount >= TOTAL_SEATS &&
        waitingCount >= MAX_PASSENGERS
    ) {
        return 0;
    }

    generatePNR(passenger->pnr);

    passenger->fare = 250;

    if (confirmedCount < TOTAL_SEATS) {

        if (!insertConfirmed(passenger)) {
            return 0;
        }

        return 1;
    }

    strcpy(passenger->status, "WAITING");

    passenger->seatNumber = 0;
    passenger->waitingNumber = waitingCount + 1;

    if (!enqueue(*passenger)) {
        return 0;
    }

    return 2;
}

// ==============================================
// CANCEL WAITING PASSENGER
// ==============================================

int cancelWaiting(int index) {

    if (index < 0 || index >= waitingCount) {
        return 0;
    }

    int actualIndex = (queueFront + index) % MAX_PASSENGERS;

    Passenger cancelled = waitingQueue[actualIndex];

    setCancellationTime(&cancelled);

    strcpy(cancelled.status, "CANCELLED");

    if (cancelledCount < MAX_PASSENGERS) {
        cancelledPassengers[cancelledCount++] = cancelled;
    }

    // Shift remaining queue elements.

    for (int i = index; i < waitingCount - 1; i++) {

        int current = (queueFront + i) % MAX_PASSENGERS;

        int next = (queueFront + i + 1) % MAX_PASSENGERS;

        waitingQueue[current] = waitingQueue[next];
    }

    waitingCount--;

    if (waitingCount == 0) {
        queueFront = 0;
    }

    return 1;
}

// ==============================================
// UPDATE WAITING NUMBERS
// ==============================================

void updateWaitingNumbers(void) {

    for (int i = 0; i < waitingCount; i++) {

        int index = (queueFront + i) % MAX_PASSENGERS;

        waitingQueue[index].waitingNumber = i + 1;
    }
}

// ==============================================
// CANCEL TICKET
// ==============================================

int cancelTicket(const char *pnr) {

    int isWaiting = 0;

    int index = findPassenger(pnr, &isWaiting);

    if (index == -1) {
        return 0;
    }

    // Cancel waiting passenger.

    if (isWaiting) {

        if (!cancelWaiting(index)) {
            return 0;
        }

        updateWaitingNumbers();

        return 1;
    }

    // Cancel confirmed passenger.

    Passenger cancelled = confirmedPassengers[index];

    setCancellationTime(&cancelled);

    strcpy(cancelled.status, "CANCELLED");

    if (cancelledCount < MAX_PASSENGERS) {
        cancelledPassengers[cancelledCount++] = cancelled;
    }

    deleteConfirmed(index);

    // Promote the first waiting passenger.

    if (waitingCount > 0) {

        Passenger nextPassenger;

        if (dequeue(&nextPassenger)) {

            insertConfirmed(&nextPassenger);
        }
    }

    updateWaitingNumbers();

    return 1;
}

// ==============================================
// SEND PASSENGER JSON RESPONSE
// ==============================================

void sendPassenger(
    struct mg_connection *c,
    Passenger *p
) {

    mg_http_reply(
        c,
        200,
        HEADERS,
        "{"
        "\"success\":true,"
        "\"passenger\":{"
        "\"name\":%m,"
        "\"age\":%d,"
        "\"from\":%m,"
        "\"to\":%m,"
        "\"pnr\":%m,"
        "\"journeyDate\":%m,"
        "\"status\":%m,"
        "\"seatNumber\":%d,"
        "\"waitingNumber\":%d,"
        "\"fare\":%d"
        "}"
        "}\n",

        MG_ESC(p->name),
        p->age,
        MG_ESC(p->from),
        MG_ESC(p->to),
        MG_ESC(p->pnr),
        MG_ESC(p->journeyDate),
        MG_ESC(p->status),
        p->seatNumber,
        p->waitingNumber,
        p->fare
    );
}

// ==============================================
// HTTP EVENT HANDLER
// ==============================================

static void event_handler(
    struct mg_connection *c,
    int ev,
    void *ev_data
) {

    if (ev != MG_EV_HTTP_MSG) {
        return;
    }

    struct mg_http_message *hm = ev_data;

    // OPTIONS PREFLIGHT

    if (mg_match(hm->method, mg_str("OPTIONS"), NULL)) {

        mg_http_reply(c, 204, HEADERS, "");

        return;
    }

    // ==========================================
    // HEALTH API
    // GET /api/health
    // ==========================================

    if (
        mg_match(hm->uri, mg_str("/api/health"), NULL) &&
        mg_match(hm->method, mg_str("GET"), NULL)
    ) {

        mg_http_reply(
            c,
            200,
            HEADERS,
            "{"
            "\"success\":true,"
            "\"project\":\"RailSmart\","
            "\"backend\":\"C\","
            "\"message\":\"C backend running\""
            "}\n"
        );

        return;
    }

    // ==========================================
    // BOOKING API
    // POST /api/book
    // ==========================================

    if (
        mg_match(hm->uri, mg_str("/api/book"), NULL) &&
        mg_match(hm->method, mg_str("POST"), NULL)
    ) {

        struct mg_str body = hm->body;

        Passenger p = {0};

        char *name = mg_json_get_str(body, "$.name");
        char *from = mg_json_get_str(body, "$.from");
        char *to = mg_json_get_str(body, "$.to");
        char *date = mg_json_get_str(body, "$.journeyDate");

        double age = 0;

        int validAge = mg_json_get_num(body, "$.age", &age);

        if (
            name == NULL ||
            from == NULL ||
            to == NULL ||
            !validAge ||
            isBlank(name) ||
            isBlank(from) ||
            isBlank(to) ||
            age < 1 ||
            age > 120 ||
            age != (int) age ||
            strlen(name) >= NAME_SIZE ||
            strlen(from) >= STATION_SIZE ||
            strlen(to) >= STATION_SIZE ||
            (date != NULL && strlen(date) >= sizeof(p.journeyDate))
        ) {

            mg_free(name);
            mg_free(from);
            mg_free(to);
            mg_free(date);

            mg_http_reply(
                c,
                400,
                HEADERS,
                "{\"success\":false,\"message\":\"Invalid passenger details\"}\n"
            );

            return;
        }

        strcpy(p.name, name);
        strcpy(p.from, from);
        strcpy(p.to, to);

        if (date != NULL) {
            strcpy(p.journeyDate, date);
        }

        p.age = (int) age;

        mg_free(name);
        mg_free(from);
        mg_free(to);
        mg_free(date);

        if (!validateJourney(p.from, p.to)) {

            mg_http_reply(
                c,
                400,
                HEADERS,
                "{\"success\":false,\"message\":\"Invalid journey stations or route\"}\n"
            );

            return;
        }

        int result = bookTicket(&p);

        if (result == 0) {

            mg_http_reply(
                c,
                400,
                HEADERS,
                "{\"success\":false,\"message\":\"Reservation capacity full\"}\n"
            );

            return;
        }

        sendPassenger(c, &p);

        return;
    }

    // ==========================================
    // CANCELLATION API
    // POST /api/cancel
    // ==========================================

    if (
        mg_match(hm->uri, mg_str("/api/cancel"), NULL) &&
        mg_match(hm->method, mg_str("POST"), NULL)
    ) {

        char *pnr = mg_json_get_str(hm->body, "$.pnr");

        if (pnr == NULL || isBlank(pnr) || strlen(pnr) >= PNR_SIZE) {

            mg_free(pnr);

            mg_http_reply(
                c,
                400,
                HEADERS,
                "{\"success\":false,\"message\":\"Valid PNR required\"}\n"
            );

            return;
        }

        int result = cancelTicket(pnr);

        mg_free(pnr);

        if (result) {

            mg_http_reply(
                c,
                200,
                HEADERS,
                "{\"success\":true,\"message\":\"Ticket cancelled successfully\"}\n"
            );

        } else {

            mg_http_reply(
                c,
                404,
                HEADERS,
                "{\"success\":false,\"message\":\"PNR not found\"}\n"
            );
        }

        return;
    }

    // ==========================================
    // SEARCH API
    // GET /api/search?pnr=RS100000
    // ==========================================

    if (
        mg_match(hm->uri, mg_str("/api/search"), NULL) &&
        mg_match(hm->method, mg_str("GET"), NULL)
    ) {

        char pnr[PNR_SIZE] = "";

        mg_http_get_var(
            &hm->query,
            "pnr",
            pnr,
            sizeof(pnr)
        );

        int isWaiting = 0;

        int index = findPassenger(pnr, &isWaiting);

        if (index == -1) {

            mg_http_reply(
                c,
                404,
                HEADERS,
                "{\"success\":false,\"message\":\"PNR not found\"}\n"
            );

            return;
        }

        if (isWaiting) {

            int actualIndex = (queueFront + index) % MAX_PASSENGERS;

            sendPassenger(c, &waitingQueue[actualIndex]);

        } else {

            sendPassenger(c, &confirmedPassengers[index]);
        }

        return;
    }

    // ==========================================
    // DISPLAY BOOKINGS API
    // GET /api/bookings
    // ==========================================

    if (
        mg_match(hm->uri, mg_str("/api/bookings"), NULL) &&
        mg_match(hm->method, mg_str("GET"), NULL)
    ) {

        char *json = mg_mprintf(
            "{"
            "\"success\":true,"
            "\"totalSeats\":%d,"
            "\"confirmedCount\":%d,"
            "\"waitingCount\":%d,"
            "\"cancelledCount\":%d,"
            "\"confirmed\":[",

            TOTAL_SEATS,
            confirmedCount,
            waitingCount,
            cancelledCount
        );

        if (json == NULL) {
            mg_http_reply(c, 500, HEADERS,
                "{\"success\":false,\"message\":\"Memory error\"}\n");
            return;
        }

        // CONFIRMED PASSENGERS

        for (int i = 0; i < confirmedCount; i++) {

            Passenger *p = &confirmedPassengers[i];

            char *item = mg_mprintf(
                "%s{"
                "\"name\":%m,"
                "\"age\":%d,"
                "\"from\":%m,"
                "\"to\":%m,"
                "\"pnr\":%m,"
                "\"journeyDate\":%m,"
                "\"status\":%m,"
                "\"seatNumber\":%d,"
                "\"fare\":%d"
                "}",

                i ? "," : "",
                MG_ESC(p->name),
                p->age,
                MG_ESC(p->from),
                MG_ESC(p->to),
                MG_ESC(p->pnr),
                MG_ESC(p->journeyDate),
                MG_ESC(p->status),
                p->seatNumber,
                p->fare
            );

            if (item == NULL) {
                mg_free(json);
                mg_http_reply(c, 500, HEADERS,
                    "{\"success\":false,\"message\":\"Memory error\"}\n");
                return;
            }

            char *next = mg_mprintf("%s%s", json, item);

            mg_free(json);
            mg_free(item);

            json = next;

            if (json == NULL) {
                mg_http_reply(c, 500, HEADERS,
                    "{\"success\":false,\"message\":\"Memory error\"}\n");
                return;
            }
        }

        char *next = mg_mprintf("%s],\"waiting\":[", json);

        mg_free(json);
        json = next;

        if (json == NULL) {
            mg_http_reply(c, 500, HEADERS,
                "{\"success\":false,\"message\":\"Memory error\"}\n");
            return;
        }

        // WAITING PASSENGERS

        for (int i = 0; i < waitingCount; i++) {

            int index = (queueFront + i) % MAX_PASSENGERS;

            Passenger *p = &waitingQueue[index];

            char *item = mg_mprintf(
                "%s{"
                "\"name\":%m,"
                "\"age\":%d,"
                "\"from\":%m,"
                "\"to\":%m,"
                "\"pnr\":%m,"
                "\"journeyDate\":%m,"
                "\"status\":%m,"
                "\"waitingNumber\":%d,"
                "\"fare\":%d"
                "}",

                i ? "," : "",
                MG_ESC(p->name),
                p->age,
                MG_ESC(p->from),
                MG_ESC(p->to),
                MG_ESC(p->pnr),
                MG_ESC(p->journeyDate),
                MG_ESC(p->status),
                p->waitingNumber,
                p->fare
            );

            if (item == NULL) {
                mg_free(json);
                mg_http_reply(c, 500, HEADERS,
                    "{\"success\":false,\"message\":\"Memory error\"}\n");
                return;
            }

            next = mg_mprintf("%s%s", json, item);

            mg_free(json);
            mg_free(item);

            json = next;

            if (json == NULL) {
                mg_http_reply(c, 500, HEADERS,
                    "{\"success\":false,\"message\":\"Memory error\"}\n");
                return;
            }
        }

        // CANCELLATION HISTORY

        next = mg_mprintf("%s],\"cancellations\":[", json);

        mg_free(json);
        json = next;

        if (json == NULL) {
            mg_http_reply(c, 500, HEADERS,
                "{\"success\":false,\"message\":\"Memory error\"}\n");
            return;
        }

        for (int i = 0; i < cancelledCount; i++) {

            Passenger *p = &cancelledPassengers[i];

            char *item = mg_mprintf(
                "%s{"
                "\"name\":%m,"
                "\"pnr\":%m,"
                "\"train\":\"RailSmart Express\","
                "\"seatNumber\":%d,"
                "\"cancelledAt\":%m"
                "}",

                i ? "," : "",
                MG_ESC(p->name),
                MG_ESC(p->pnr),
                p->seatNumber,
                MG_ESC(p->cancelledAt)
            );

            if (item == NULL) {
                mg_free(json);
                mg_http_reply(c, 500, HEADERS,
                    "{\"success\":false,\"message\":\"Memory error\"}\n");
                return;
            }

            next = mg_mprintf("%s%s", json, item);

            mg_free(json);
            mg_free(item);

            json = next;

            if (json == NULL) {
                mg_http_reply(c, 500, HEADERS,
                    "{\"success\":false,\"message\":\"Memory error\"}\n");
                return;
            }
        }

        // CLOSE JSON RESPONSE

        next = mg_mprintf("%s]}", json);

        mg_free(json);
        json = next;

        if (json == NULL) {
            mg_http_reply(c, 500, HEADERS,
                "{\"success\":false,\"message\":\"Memory error\"}\n");
            return;
        }

        mg_http_reply(c, 200, HEADERS, "%s\n", json);

        mg_free(json);

        return;
    }

    // ==========================================
    // UNKNOWN ROUTE
    // ==========================================

    mg_http_reply(
        c,
        404,
        HEADERS,
        "{\"success\":false,\"message\":\"API route not found\"}\n"
    );
}

// ==============================================
// MAIN FUNCTION
// ==============================================

int main(void) {

    struct mg_mgr manager;

    char address[100];

    const char *port = getenv("PORT");

    if (port == NULL) {
        port = "8000";
    }

    snprintf(
        address,
        sizeof(address),
        "http://0.0.0.0:%s",
        port
    );

    mg_mgr_init(&manager);

    if (
        mg_http_listen(
            &manager,
            address,
            event_handler,
            NULL
        ) == NULL
    ) {

        printf("Failed to start RailSmart C backend.\n");

        mg_mgr_free(&manager);

        return 1;
    }

    printf("\n");
    printf("====================================\n");
    printf("       RAILSMART C BACKEND          \n");
    printf("====================================\n");
    printf("Backend Language : C\n");
    printf("Data Structure   : Array + FIFO Queue\n");
    printf("Total Seats      : %d\n", TOTAL_SEATS);
    printf("Server Port      : %s\n", port);
    printf("Cancellation     : History Enabled\n");
    printf("Status           : RUNNING\n");
    printf("====================================\n");

    while (1) {
        mg_mgr_poll(&manager, 1000);
    }

    mg_mgr_free(&manager);

    return 0;
}
