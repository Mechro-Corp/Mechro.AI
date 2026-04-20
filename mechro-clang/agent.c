/*

- Mechro x McElroy — C Diagnostic Agent v2
- ==========================================
- Loads 100 problems from kb.json at startup.
- Uses multi-keyword scoring to find the best match.
- Zero external dependencies — pure C standard library.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <signal.h>
#include <ctype.h>

#define SOCKET_PATH "/tmp/mechro.sock"
#define BUFFER_SIZE 4096
#define MAX_PROBLEMS 100
#define MAX_KEYWORDS 10
#define MAX_STR 256

typedef struct {
char keywords[MAX_KEYWORDS][MAX_STR];
int keyword_count;
char summary[MAX_STR * 2];
char root_cause[MAX_STR];
char urgency[32];
char machine[MAX_STR];
char phase[MAX_STR];
char parts[MAX_STR];
} Problem;

static Problem kb[MAX_PROBLEMS];
static int kb_size = 0;

/* ─── Minimal JSON Field Extractor ───────────────────────────── */

static int extract_field(const char *json, const char *key, char *out, int out_len) {
char search[MAX_STR];
snprintf(search, sizeof(search), "\"%s\"", key);
const char *p = strstr(json, search);
if (!p) return 0;
p += strlen(search);
while (*p == ' ' || *p == ':') p++;
if (*p != '"') return 0;
p++;
int i = 0;
while (*p && *p != '"' && i < out_len - 1) {
if (*p == '\\') p++;
out[i++] = *p++;
}
out[i] = '\0';
return 1;
}

static int extract_keywords(const char *json, Problem *prob) {
const char *p = strstr(json, "\"keywords\"");
if (!p) return 0;
p = strchr(p, '[');
if (!p) return 0;
p++;
prob->keyword_count = 0;
while (*p && *p != ']' && prob->keyword_count < MAX_KEYWORDS) {
while (*p == ' ' || *p == ',') p++;
if (*p == '"') {
p++;
int i = 0;
while (*p && *p != '"' && i < MAX_STR - 1)
prob->keywords[prob->keyword_count][i++] = *p++;
prob->keywords[prob->keyword_count][i] = '\0';
prob->keyword_count++;
if (*p == '"') p++;
} else p++;
}
return prob->keyword_count;
}

/* ─── KB Loader ───────────────────────────────────────────────── */

static int load_kb(const char *path) {
FILE *f = fopen(path, "r");
if (!f) { fprintf(stderr, "[KB] Could not open %s\n", path); return 0; }

fseek(f, 0, SEEK_END);
long fsize = ftell(f);
rewind(f);

char *raw = (char *)malloc(fsize + 1);
if (!raw) { fclose(f); return 0; }
fread(raw, 1, fsize, f);
raw[fsize] = '\0';
fclose(f);

const char *p = raw;
kb_size = 0;

while ((p = strchr(p, '{')) != NULL && kb_size < MAX_PROBLEMS) {
int depth = 0;
const char *start = p, *end = p;
while (*end) {
if (*end == '{') depth++;
else if (*end == '}') { depth--; if (depth == 0) break; }
end++;
}
if (depth != 0) break;

int len = (int)(end - start) + 1;
char *obj = (char *)malloc(len + 1);
if (!obj) break;
strncpy(obj, start, len);
obj[len] = '\0';

Problem *pr = &kb[kb_size];
memset(pr, 0, sizeof(Problem));

extract_keywords(obj, pr);
extract_field(obj, "summary", pr->summary, sizeof(pr->summary));
extract_field(obj, "root_cause", pr->root_cause, sizeof(pr->root_cause));
extract_field(obj, "urgency", pr->urgency, sizeof(pr->urgency));
extract_field(obj, "machine", pr->machine, sizeof(pr->machine));
extract_field(obj, "phase", pr->phase, sizeof(pr->phase));
extract_field(obj, "parts", pr->parts, sizeof(pr->parts));

if (pr->keyword_count > 0) kb_size++;
free(obj);
p = end + 1;
}

free(raw);
printf("[KB] Loaded %d problems from %s\n", kb_size, path);
return kb_size;
}

/* ─── Multi-Keyword Scoring ───────────────────────────────────── */

static const Problem *best_match(const char *input) {
const Problem *best = NULL;
int best_score = 0;

for (int i = 0; i < kb_size; i++) {
int score = 0;
for (int k = 0; k < kb[i].keyword_count; k++) {
if (strstr(input, kb[i].keywords[k])) score++;
}
if (score > best_score) {
best_score = score;
best = &kb[i];
}
}
return best;
}

static void to_lowercase(char *s) {
for (; *s; ++s) *s = (char)tolower((unsigned char)*s);
}

static void cleanup(int sig) {
(void)sig;
unlink(SOCKET_PATH);
exit(0);
}

static void json_write_str(char *out, int out_len, const char *in) {
int j = 0;
for (int i = 0; in[i] && j < out_len - 2; i++) {
if (in[i] == '"' || in[i] == '\\') out[j++] = '\\';
out[j++] = in[i];
}
out[j] = '\0';
}

/* ─── Main ────────────────────────────────────────────────────── */

int main(int argc, char **argv) {
const char *kb_path = (argc > 1) ? argv[1] : "../kb.json";
load_kb(kb_path);

signal(SIGINT, cleanup);
signal(SIGTERM, cleanup);

int server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
if (server_fd == -1) { perror("socket"); exit(1); }

struct sockaddr_un addr;
memset(&addr, 0, sizeof(addr));
addr.sun_family = AF_UNIX;
strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);
unlink(SOCKET_PATH);

if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) { perror("bind"); exit(1); }
if (listen(server_fd, 5) == -1) { perror("listen"); exit(1); }

printf("✓ Mechro C-Agent v2 active — %d problems loaded — %s\n", kb_size, SOCKET_PATH);

char buffer[BUFFER_SIZE];
char response[BUFFER_SIZE];

while (1) {
int client_fd = accept(server_fd, NULL, NULL);
if (client_fd == -1) continue;

memset(buffer, 0, BUFFER_SIZE);
ssize_t n = read(client_fd, buffer, BUFFER_SIZE - 1);

if (n > 0) {
buffer[n] = '\0';
to_lowercase(buffer);

const Problem *match = best_match(buffer);

char s[MAX_STR * 2], rc[MAX_STR], urg[32], mach[MAX_STR], ph[MAX_STR], pts[MAX_STR];

if (match) {
json_write_str(s, sizeof(s), match->summary);
json_write_str(rc, sizeof(rc), match->root_cause);
json_write_str(urg, sizeof(urg), match->urgency);
json_write_str(mach, sizeof(mach), match->machine);
json_write_str(ph, sizeof(ph), match->phase);
json_write_str(pts, sizeof(pts), match->parts);
} else {
snprintf(s, sizeof(s), "General machine anomaly. No KB match found.");
snprintf(rc, sizeof(rc), "Unknown / Calibration");
snprintf(urg, sizeof(urg), "Monitor");
snprintf(mach, sizeof(mach), "All");
snprintf(ph, sizeof(ph), "Unknown");
snprintf(pts, sizeof(pts), "");
}

snprintf(response, BUFFER_SIZE,
"{\"summary\":\"%s\",\"likely_root_cause\":\"%s\","
"\"urgency\":\"%s\",\"machine\":\"%s\","
"\"phase\":\"%s\",\"parts\":\"%s\","
"\"source\":\"C-Agent v2 KB\",\"kb_size\":%d}",
s, rc, urg, mach, ph, pts, kb_size);

write(client_fd, response, strlen(response));
}

close(client_fd);
}

return 0;
}
