// ==========================================
// RAILSMART C BACKEND
// Step 1: HTTP Server and Health API
// ==========================================

#include "mongoose.h"
#include <stdio.h>
#include <stdlib.h>

static void event_handler(
    struct mg_connection *c,
    int ev,
    void *ev_data
) {
    if (ev == MG_EV_HTTP_MSG) {

        struct mg_http_message *hm = ev_data;

        const char *cors =
            "Access-Control-Allow-Origin: *\r\n"
            "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
            "Access-Control-Allow-Headers: Content-Type\r\n"
            "Content-Type: application/json\r\n";

        // Handle browser preflight requests
        if (mg_match(hm->method, mg_str("OPTIONS"), NULL)) {
            mg_http_reply(c, 204, cors, "");
            return;
        }

        // Health-check API
        if (mg_match(hm->uri, mg_str("/api/health"), NULL)) {

            mg_http_reply(
                c,
                200,
                cors,
                "{"
                "\"success\":true,"
                "\"project\":\"RailSmart\","
                "\"backend\":\"C\","
                "\"message\":\"C backend is running successfully\""
                "}\n"
            );

            return;
        }

        // Unknown API route
        mg_http_reply(
            c,
            404,
            cors,
            "{\"success\":false,\"message\":\"API route not found\"}\n"
        );
    }
}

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

    if (mg_http_listen(
        &manager,
        address,
        event_handler,
        NULL
    ) == NULL) {

        printf("Could not start RailSmart server.\n");

        mg_mgr_free(&manager);

        return 1;
    }

    printf("=================================\n");
    printf("       RAILSMART C BACKEND       \n");
    printf("=================================\n");
    printf("Server running on port %s\n", port);
    printf("Backend Language: C\n");
    printf("Status: RUNNING\n");

    while (1) {
        mg_mgr_poll(&manager, 1000);
    }

    mg_mgr_free(&manager);

    return 0;
}
