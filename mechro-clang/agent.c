#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <signal.h>
#include <ctype.h>

#define SOCKET_PATH "/tmp/mechro.sock"
#define BUFFER_SIZE 1024

// Diagnostic Rule Structure
typedef struct {
    const char *keyword;
    const char *summary;
    const char *root_cause;
    const char *urgency;
} DiagRule;

DiagRule rules[] = {
    {"pressure", "Hydraulic seal degradation detected. Pressure loss consistent with CYL-4401 wear.", "Cylinder Seals", "Immediate"},
    {"leak", "Visual fluid leak reported. Check hydraulic line integrity.", "Line Leak", "Immediate"},
    {"temp", "Heater plate temperature instability. RTD sensor signal jitter detected.", "RTD Sensor", "Soon"},
    {"heat", "Heater plate temperature instability. RTD sensor signal jitter detected.", "RTD Sensor", "Soon"},
    {"rtd", "Heater plate temperature instability. RTD sensor signal jitter detected.", "RTD Sensor", "Soon"},
    {"trimmer", "Trimmer motor overload. Dull blades or physical obstruction suspected.", "Blades/Motor", "Soon"},
    {"blade", "Trimmer motor overload. Dull blades or physical obstruction suspected.", "Blades/Motor", "Soon"},
    {"bead", "Asymmetric bead formation. Likely heater alignment or contamination issue.", "Alignment", "Soon"},
    {"alignment", "Asymmetric bead formation. Likely heater alignment or contamination issue.", "Alignment", "Soon"}
};

#define RULE_COUNT (sizeof(rules) / sizeof(DiagRule))

void cleanup(int sig) {
    unlink(SOCKET_PATH);
    exit(0);
}

void to_lowercase(char *s) {
    for (; *s; ++s) *s = tolower(*s);
}

int main() {
    int server_fd, client_fd;
    struct sockaddr_un addr;
    char buffer[BUFFER_SIZE];
    char response[BUFFER_SIZE];

    signal(SIGINT, cleanup);
    signal(SIGTERM, cleanup);

    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd == -1) { perror("socket"); exit(1); }

    memset(&addr, 0, sizeof(struct sockaddr_un));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);
    unlink(SOCKET_PATH);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(struct sockaddr_un)) == -1) {
        perror("bind"); exit(1);
    }

    if (listen(server_fd, 5) == -1) { perror("listen"); exit(1); }
    printf("✓ Mechro C-Agent (Reasoning Engine) active at %s\n", SOCKET_PATH);

    while (1) {
        client_fd = accept(server_fd, NULL, NULL);
        if (client_fd == -1) continue;

        memset(buffer, 0, BUFFER_SIZE);
        ssize_t n = read(client_fd, buffer, BUFFER_SIZE - 1);
        if (n > 0) {
            buffer[n] = '\0';
            to_lowercase(buffer);

            const char *res_summary = "General machine anomaly detected.";
            const char *res_cause = "Unknown / Calibration";
            const char *res_urgency = "Monitor";

            for (size_t i = 0; i < RULE_COUNT; i++) {
                if (strstr(buffer, rules[i].keyword)) {
                    res_summary = rules[i].summary;
                    res_cause = rules[i].root_cause;
                    res_urgency = rules[i].urgency;
                    break;
                }
            }

            snprintf(response, BUFFER_SIZE, 
                "{\"summary\": \"%s\", \"likely_root_cause\": \"%s\", \"urgency\": \"%s\", \"source\": \"C-Agent Core\"}",
                res_summary, res_cause, res_urgency);
            
            write(client_fd, response, strlen(response));
        }

        close(client_fd);
    }
    return 0;
}
