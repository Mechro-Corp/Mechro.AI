/*
 * Mechro x McElroy — C++ REST API Backend
 * =========================================
 * Full agentic diagnostic pipeline server
 *
 * Endpoints:
 *   POST /api/cases            — Submit new case (intake)
 *   GET  /api/cases            — List all cases
 *   GET  /api/cases/:id        — Get single case
 *   PATCH /api/cases/:id       — Update case status
 *   POST /api/diagnose         — Run AI diagnosis on a case
 *   POST /api/chat             — AI diagnostic chat (multi-turn)
 *   GET  /api/parts            — List parts catalog
 *   GET  /api/parts/search     — Search parts by query/machine
 *   POST /api/escalate         — Escalate a case
 *   GET  /api/kb               — List knowledge base entries
 *   POST /api/kb               — Add KB entry (confirmed fix)
 *   GET  /api/dashboard        — Dashboard stats
 *
 * Dependencies: Crow (header-only), nlohmann/json, libcurl
 * Build: see Makefile
 */

#define CROW_MAIN
#include "../crow-src/include/crow/app.h"
#include <nlohmann/json.hpp>
#include <curl/curl.h>

#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <atomic>
#include <cstdlib>

using json = nlohmann::json;

// ─────────────────────────────────────────────
// Helpers
// ─────────────────────────────────────────────

std::string now_iso() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::ostringstream ss;
    ss << std::put_time(std::gmtime(&t), "%Y-%m-%dT%H:%M:%SZ");
    return ss.str();
}

std::string make_id(const std::string& prefix, int n) {
    std::ostringstream ss;
    ss << prefix << std::setw(4) << std::setfill('0') << n;
    return ss.str();
}

std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

bool contains_ci(const std::string& haystack, const std::string& needle) {
    return to_lower(haystack).find(to_lower(needle)) != std::string::npos;
}

// ─────────────────────────────────────────────
// CURL helper — blocking HTTP POST
// ─────────────────────────────────────────────

static size_t curl_write_cb(char* ptr, size_t size, size_t nmemb, std::string* out) {
    out->append(ptr, size * nmemb);
    return size * nmemb;
}

std::string http_post(const std::string& url,
                      const std::string& body,
                      const std::vector<std::string>& headers)
{
    CURL* curl = curl_easy_init();
    std::string response;
    if (!curl) return "";

    struct curl_slist* hlist = nullptr;
    for (auto& h : headers)
        hlist = curl_slist_append(hlist, h.c_str());

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, hlist);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curl_write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);

    CURLcode res = curl_easy_perform(curl);
    if (res != CURLE_OK)
        response = "{\"error\":\"curl: " + std::string(curl_easy_strerror(res)) + "\"}";

    curl_slist_free_all(hlist);
    curl_easy_cleanup(curl);
    return response;
}

// ─────────────────────────────────────────────
// Anthropic API client
// ─────────────────────────────────────────────

class AnthropicClient {
public:
    explicit AnthropicClient(std::string api_key)
        : api_key_(std::move(api_key)) {}

    // Single-turn completion — returns assistant message text
    std::string complete(const std::string& system_prompt,
                         const std::string& user_message,
                         int max_tokens = 1024)
    {
        json payload = {
            {"model", "claude-sonnet-4-20250514"},
            {"max_tokens", max_tokens},
            {"system", system_prompt},
            {"messages", json::array({
                {{"role", "user"}, {"content", user_message}}
            })}
        };
        return call(payload);
    }

    // Multi-turn chat — messages is array of {role, content}
    std::string chat(const std::string& system_prompt,
                     const json& messages,
                     int max_tokens = 1024)
    {
        json payload = {
            {"model", "claude-sonnet-4-20250514"},
            {"max_tokens", max_tokens},
            {"system", system_prompt},
            {"messages", messages}
        };
        return call(payload);
    }

private:
    std::string api_key_;

    std::string call(const json& payload) {
        std::vector<std::string> headers = {
            "Content-Type: application/json",
            "x-api-key: " + api_key_,
            "anthropic-version: 2023-06-01"
        };
        std::string raw = http_post(
            "https://api.anthropic.com/v1/messages",
            payload.dump(),
            headers
        );
        try {
            auto resp = json::parse(raw);
            if (resp.contains("content") && resp["content"].is_array()) {
                std::string text;
                for (auto& block : resp["content"])
                    if (block.value("type","") == "text")
                        text += block.value("text","");
                return text;
            }
            if (resp.contains("error"))
                return "ERROR: " + resp["error"]["message"].get<std::string>();
        } catch (...) {}
        return "ERROR: Failed to parse Anthropic response";
    }
};

// ─────────────────────────────────────────────
// Domain types
// ─────────────────────────────────────────────

struct Case {
    std::string id;
    std::string machine;
    std::string serial;
    std::string phase;
    std::string description;
    std::string technician;
    std::string pipe_size;
    std::string location;
    std::string status;   // open | diagnosing | diagnosed | resolved | escalated
    std::string created_at;
    std::string updated_at;
    json diagnosis = nullptr;  // filled by /api/diagnose
    std::string escalation_level;
    std::string notes;

    json to_json() const {
        json j = {
            {"id", id}, {"machine", machine}, {"serial", serial},
            {"phase", phase}, {"description", description},
            {"technician", technician}, {"pipe_size", pipe_size},
            {"location", location}, {"status", status},
            {"created_at", created_at}, {"updated_at", updated_at},
            {"notes", notes}
        };
        if (!diagnosis.is_null()) j["diagnosis"] = diagnosis;
        if (!escalation_level.empty()) j["escalation_level"] = escalation_level;
        return j;
    }
};

struct Part {
    std::string number;
    std::string name;
    std::string machine;
    std::string category;
    int qty_in_stock;
    std::string stock_status; // in | low | out
    std::string description;

    json to_json() const {
        return {
            {"number", number}, {"name", name}, {"machine", machine},
            {"category", category}, {"qty_in_stock", qty_in_stock},
            {"stock_status", stock_status}, {"description", description}
        };
    }
};

struct KBEntry {
    std::string id;
    std::string title;
    std::string machine;
    std::string failure_mode;
    std::string fix;
    int reference_count;
    std::string created_at;
    std::string case_id;

    json to_json() const {
        return {
            {"id", id}, {"title", title}, {"machine", machine},
            {"failure_mode", failure_mode}, {"fix", fix},
            {"reference_count", reference_count},
            {"created_at", created_at}, {"case_id", case_id}
        };
    }
};

// ─────────────────────────────────────────────
// In-memory data store (thread-safe)
// ─────────────────────────────────────────────

class DataStore {
public:
    std::mutex mtx;
    std::vector<Case> cases;
    std::vector<Part> parts;
    std::vector<KBEntry> kb;
    std::atomic<int> case_counter{10};
    std::atomic<int> kb_counter{0};

    DataStore() {
        seed_parts();
        seed_kb();
    }

private:
    void seed_parts() {
        parts = {
            {"HYD-4401", "Hydraulic Cylinder Seal Kit",    "TracStar 412/618",    "Hydraulic", 4,  "in",  "Full seal rebuild kit for carriage hydraulic cylinders"},
            {"HYD-2201", "Hydraulic Pump Rebuild Kit",     "TracStar 250/500",    "Hydraulic", 1,  "low", "Complete pump rebuild with all seals and o-rings"},
            {"HYD-6601", "Hydraulic Fluid 5 gal",          "All models",          "Consumable",20, "in",  "McElroy-approved AW46 hydraulic fluid"},
            {"PRV-5501", "Pressure Relief Valve",          "All HPU models",      "Hydraulic", 8,  "in",  "Factory-set PRV — do not adjust; replace as assembly"},
            {"FCR-1102", "Facer Blade Set (4-pack)",       "All models",          "Facer",     12, "in",  "Standard carbide facer blades — all pipe sizes"},
            {"FCR-1103", "Facer Motor Assembly 110V",      "PitBull 14",          "Facer",     3,  "in",  "Complete facer motor with chain drive"},
            {"HTR-3301", "Heater Thermocouple Sensor",     "TracStar / Acrobat",  "Heater",    6,  "in",  "Type-J thermocouple — replace if temp variance >10F"},
            {"HTR-3302", "Heater Plate Assembly 500/618",  "TracStar 500/618",    "Heater",    2,  "low", "Full coated heater plate with element and leads"},
            {"HTR-3303", "Heater Plate Assembly 412",      "TracStar 412",        "Heater",    4,  "in",  "Full coated heater plate — 12-16 inch pipe range"},
            {"CLK-7701", "Clamp Insert Set 12 inch",       "TracStar 412/618",    "Clamping",  5,  "in",  "Upper and lower jaw inserts for 12 IPS pipe"},
            {"CLK-7702", "Clamp Insert Set 8 inch",        "TracStar 250/412",    "Clamping",  0,  "out", "Upper and lower jaw inserts for 8 IPS pipe"},
            {"CLK-7703", "Centerline Guide Rod Kit",       "TracStar all",        "Clamping",  7,  "in",  "Replacement guide rods for centerline guidance system"},
            {"CTL-8801", "Control Board Assembly",         "TracStar 618i",       "Electrical",1,  "low", "Main control PCB with firmware — factory programmed"},
            {"CTL-8802", "Fusion Control Pendant",         "TracStar Auto series","Electrical",3,  "in",  "Operator pendant with display and control buttons"},
            {"TRK-9901", "Track Tension Kit",              "TracStar 28/412/618", "Drive",     7,  "in",  "Track tensioner springs and adjustment hardware"},
            {"DLG-0101", "DataLogger USB Cable",           "All Auto models",     "DataLogger",9,  "in",  "USB-A to DataLogger port for data download"},
            {"DLG-0102", "DataLogger Battery Pack",        "DataLogger 6000",     "DataLogger",4,  "in",  "Rechargeable battery pack for field DataLogger unit"},
            {"ENG-1101", "Engine Oil Filter",              "TracStar diesel",     "Engine",    15, "in",  "OEM spec oil filter for Kubota diesel engine"},
            {"ENG-1102", "Air Filter Element",             "TracStar gas/diesel", "Engine",    10, "in",  "Primary air filter — replace every 100 hrs"},
            {"SLD-2201", "Saddle Fusion Clamp Kit",        "TracStar 28CU",       "Saddle",    4,  "in",  "Full saddle clamping hardware for branch connections"},
        };
    }

    void seed_kb() {
        kb_counter = 7;
        kb = {
            {"KB-001","Hydraulic cylinder seal wear — TracStar pressure loss","TracStar 412/618","Pressure loss during cooling",
             "Replace seal kit HYD-4401. Verify by checking drag pressure baseline — if drag reads normal but hold pressure drops, cylinder seals confirmed. Rebuild per service manual section 10. Check for scoring on cylinder bore before installing new seals.",
             18, "2026-03-28", ""},
            {"KB-002","Heater thermocouple drift — inconsistent melt pattern","TracStar / Acrobat","Inconsistent melt / temp",
             "Re-seat thermocouple probe in heater body. Clean heater surface with Scotch-Brite pad and re-season (heat empty to temp, wipe with dry cloth) before next fusion cycle. Replace HTR-3301 if temperature variance across plate exceeds 10°F. Perform thermal scan to confirm.",
             14, "2026-03-15", ""},
            {"KB-003","Facer blade installation angle error after replacement","All models","Rough pipe face surface",
             "Verify blade rake angle against model-specific spec sheet before installing. New blades at wrong angle produce worse surface than worn blades. Always wipe pipe ends with isopropyl alcohol on contaminated jobsites before facing. Let facer self-feed — never apply hand pressure.",
             11, "2026-02-20", ""},
            {"KB-004","Pipe clamp misalignment — asymmetric bead on large dia.","TracStar 500/618","Asymmetric fusion bead",
             "Zero the Centerline Guidance system on both clamps before starting fusion run. Verify roller and pipe stand heights are equal on both ends. Even 1-2mm offset on 12-inch pipe produces visible bead asymmetry. Use CLK-7703 guide rod kit if rods show wear.",
             9, "2026-03-01", ""},
            {"KB-005","Hydraulic fluid water intrusion after rain exposure","All HPU models","Milky fluid / pressure instability",
             "Pull fluid sample from sight gauge — milky or discolored fluid confirms water intrusion. Full flush and refill required before any repair work. Common cause is overnight outdoor storage with reservoir vent exposed. Refill with HYD-6601. Check all vent caps.",
             7, "2026-01-18", ""},
            {"KB-006","PitBull pipe insert slipping during fusion","PitBull 14/26","Insert slippage",
             "Check spring pins on jaw inserts — worn pins are the primary cause of slippage. Clean jaw faces and verify insert size matches pipe ID exactly. Replace spring pins if compressed height is below spec. Do not exceed clamp pressure — it will not compensate for worn pins.",
             5, "2026-03-10", ""},
            {"KB-007","Cold weather fusion — procedure changes below freezing","All models","Joint failure in cold weather",
             "Never raise heater temperature above 400°F in cold weather — this causes degradation. Instead, extend heat soak time by approximately 20% per 10°F below freezing. Shield the fusion zone from wind. Cap both pipe ends when not fusing. Allow machine to warm up 15 min before first joint.",
             6, "2026-02-05", ""},
        };
    }
};

// ─────────────────────────────────────────────
// Diagnostic AI prompts
// ─────────────────────────────────────────────

const std::string DIAGNOSTIC_SYSTEM = R"(
You are Mechro's McElroy diagnostic AI, trained on official McElroy service manuals
for the full product line: TracStar (28, 250, 412, 500, 618, 618i), PitBull (14, 26),
Acrobat (160, 180, 250), DynaMc Auto, Tritan 560, Rolling 28, MegaMc, and all accessories.

You know fusion theory, hydraulic systems, heater/facer operation, alignment, maintenance
schedules, and field failure patterns from McElroy University troubleshooting protocols.

When given a case, respond with a JSON object ONLY — no markdown, no preamble:
{
  "summary": "2-sentence diagnostic summary",
  "hypotheses": [
    {
      "rank": 1,
      "title": "Failure hypothesis title",
      "confidence": 85,
      "action": "Specific step-by-step action for the technician",
      "parts": ["PART-NUM: Part description"]
    },
    {"rank":2,"title":"...","confidence":62,"action":"...","parts":[]},
    {"rank":3,"title":"...","confidence":38,"action":"...","parts":[]}
  ],
  "signals": {
    "machine": "...",
    "phase": "...",
    "failure_mode": "...",
    "likely_root_cause": "...",
    "downtime_risk": "High|Medium|Low",
    "urgency": "Immediate|Soon|Scheduled"
  },
  "safety_note": "Any safety consideration or empty string"
}
)";

const std::string CHAT_SYSTEM = R"(
You are Mechro's McElroy expert diagnostic AI. You have deep knowledge of all McElroy
pipe fusion equipment: TracStar (28, 250, 412, 500, 618, 618i), PitBull (14, 26),
Acrobat (160, 180, 250), DynaMc Auto, Tritan 560, Rolling 28, MegaMc, and accessories
including DataLogger, Vault, LineTamer, and all fusion tooling.

You know fusion theory, hydraulic systems, heater/facer operation, alignment procedures,
maintenance schedules, and troubleshooting from official McElroy service manuals and
McElroy University protocols.

Give precise, actionable answers. Reference specific part numbers, pressures, temperatures,
and procedures when relevant. Be direct — technicians need answers fast.
Respond in plain text (no JSON). Keep answers under 300 words unless detail is critical.
)";

const std::string ESCALATION_BRIEF_SYSTEM = R"(
You are Mechro's case summarization AI. Given a diagnostic case, produce a concise
escalation brief for the receiving engineer. Include: situation summary, what has already
been tried, suspected root cause, recommended first action on receipt.
Respond in plain text, 4 short paragraphs max.
)";

// ─────────────────────────────────────────────
// CORS helper
// ─────────────────────────────────────────────

void add_cors(crow::response& res) {
    res.add_header("Access-Control-Allow-Origin", "*");
    res.add_header("Access-Control-Allow-Methods", "GET, POST, PATCH, OPTIONS");
    res.add_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
}

crow::response json_ok(const json& body) {
    crow::response res(200, body.dump());
    res.add_header("Content-Type", "application/json");
    add_cors(res);
    return res;
}

crow::response json_err(int code, const std::string& msg) {
    json e = {{"error", msg}};
    crow::response res(code, e.dump());
    res.add_header("Content-Type", "application/json");
    add_cors(res);
    return res;
}

// ─────────────────────────────────────────────
// Main
// ─────────────────────────────────────────────

int main() {
    // Read API key from environment
    const char* key_env = std::getenv("ANTHROPIC_API_KEY");
    if (!key_env) {
        std::cerr << "[ERROR] ANTHROPIC_API_KEY environment variable not set.\n";
        std::cerr << "  Usage: ANTHROPIC_API_KEY=sk-... ./mechro_server\n";
        return 1;
    }
    std::string api_key(key_env);

    curl_global_init(CURL_GLOBAL_ALL);

    AnthropicClient ai(api_key);
    DataStore store;

    crow::App<> app;

    // ── OPTIONS preflight (CORS) ──────────────
    CROW_ROUTE(app, "/api/<path>").methods("OPTIONS"_method)
    ([](const crow::request&, crow::response& res, std::string) {
        add_cors(res);
        res.code = 204;
        res.end();
    });

    // ── GET /api/health ───────────────────────
    CROW_ROUTE(app, "/api/health")
    ([]() {
        return crow::response(200, "{\"status\":\"ok\",\"service\":\"mechro-mcelroy\"}");
    });

    // ── GET /api/dashboard ────────────────────
    CROW_ROUTE(app, "/api/dashboard")
    ([&store]() {
        std::lock_guard<std::mutex> lock(store.mtx);
        int open_count = 0, resolved_count = 0, escalated_count = 0, diag_count = 0;
        std::map<std::string, int> machine_freq;
        std::map<std::string, int> failure_freq;

        for (auto& c : store.cases) {
            if (c.status == "open")      open_count++;
            else if (c.status == "resolved") resolved_count++;
            else if (c.status == "escalated") escalated_count++;
            else if (c.status == "diagnosed" || c.status == "diagnosing") diag_count++;

            // extract machine family
            std::string fam = c.machine;
            if (contains_ci(fam, "TracStar"))   fam = "TracStar";
            else if (contains_ci(fam, "PitBull")) fam = "PitBull";
            else if (contains_ci(fam, "Acrobat")) fam = "Acrobat";
            else if (contains_ci(fam, "DynaMc"))  fam = "DynaMc";
            else                                   fam = "Other";
            machine_freq[fam]++;

            if (!c.diagnosis.is_null() && c.diagnosis.contains("signals")) {
                std::string fm = c.diagnosis["signals"].value("failure_mode","");
                if (!fm.empty()) failure_freq[fm]++;
            }
        }

        // downtime prevented: $260K/hr * avg 0.5hr saved per resolved case
        double downtime_saved = resolved_count * 260000.0 * 0.5;

        json mach_arr = json::array();
        for (auto& [k,v] : machine_freq)
            mach_arr.push_back({{"name", k}, {"count", v}});

        json fail_arr = json::array();
        for (auto& [k,v] : failure_freq)
            fail_arr.push_back({{"name", k}, {"count", v}});

        json body = {
            {"open_cases", open_count + diag_count},
            {"resolved_today", resolved_count},
            {"escalated", escalated_count},
            {"total_cases", (int)store.cases.size()},
            {"downtime_prevented_usd", downtime_saved},
            {"machine_breakdown", mach_arr},
            {"failure_breakdown", fail_arr},
            {"kb_entries", (int)store.kb.size()}
        };
        return json_ok(body);
    });

    // ── POST /api/cases ───────────────────────
    CROW_ROUTE(app, "/api/cases").methods("POST"_method)
    ([&store](const crow::request& req) {
        json body;
        try { body = json::parse(req.body); }
        catch (...) { return json_err(400, "Invalid JSON"); }

        if (!body.contains("description") || body["description"].get<std::string>().empty())
            return json_err(400, "description is required");

        std::lock_guard<std::mutex> lock(store.mtx);
        Case c;
        c.id          = make_id("MCE-2026-", ++store.case_counter);
        c.machine     = body.value("machine", "");
        c.serial      = body.value("serial", "");
        c.phase       = body.value("phase", "");
        c.description = body["description"];
        c.technician  = body.value("technician", "");
        c.pipe_size   = body.value("pipe_size", "");
        c.location    = body.value("location", "");
        c.status      = "open";
        c.created_at  = now_iso();
        c.updated_at  = c.created_at;
        c.notes       = body.value("notes", "");

        store.cases.insert(store.cases.begin(), c);
        return json_ok({{"case", c.to_json()}, {"message", "Case created"}});
    });

    // ── GET /api/cases ────────────────────────
    CROW_ROUTE(app, "/api/cases")
    ([&store](const crow::request& req) {
        std::string status_filter;
        auto params = req.url_params;
        if (params.get("status")) status_filter = params.get("status");

        std::lock_guard<std::mutex> lock(store.mtx);
        json arr = json::array();
        for (auto& c : store.cases) {
            if (status_filter.empty() || c.status == status_filter)
                arr.push_back(c.to_json());
        }
        return json_ok({{"cases", arr}, {"count", (int)arr.size()}});
    });

    // ── GET /api/cases/:id ────────────────────
    CROW_ROUTE(app, "/api/cases/<string>")
    ([&store](std::string id) {
        std::lock_guard<std::mutex> lock(store.mtx);
        for (auto& c : store.cases)
            if (c.id == id) return json_ok(c.to_json());
        return json_err(404, "Case not found: " + id);
    });

    // ── PATCH /api/cases/:id ──────────────────
    CROW_ROUTE(app, "/api/cases/<string>").methods("PATCH"_method)
    ([&store](const crow::request& req, std::string id) {
        json body;
        try { body = json::parse(req.body); }
        catch (...) { return json_err(400, "Invalid JSON"); }

        std::lock_guard<std::mutex> lock(store.mtx);
        for (auto& c : store.cases) {
            if (c.id == id) {
                if (body.contains("status"))     c.status = body["status"];
                if (body.contains("notes"))      c.notes  = body["notes"];
                c.updated_at = now_iso();
                return json_ok({{"case", c.to_json()}, {"message", "Updated"}});
            }
        }
        return json_err(404, "Case not found: " + id);
    });

    // ── POST /api/diagnose ────────────────────
    CROW_ROUTE(app, "/api/diagnose").methods("POST"_method)
    ([&store, &ai](const crow::request& req) {
        json body;
        try { body = json::parse(req.body); }
        catch (...) { return json_err(400, "Invalid JSON"); }

        if (!body.contains("case_id") && !body.contains("description"))
            return json_err(400, "case_id or description required");

        // Build case context
        std::string machine, phase, description, pipe_size, location, case_id;

        if (body.contains("case_id")) {
            case_id = body["case_id"];
            std::lock_guard<std::mutex> lock(store.mtx);
            bool found = false;
            for (auto& c : store.cases) {
                if (c.id == case_id) {
                    machine     = c.machine;
                    phase       = c.phase;
                    description = c.description;
                    pipe_size   = c.pipe_size;
                    location    = c.location;
                    c.status    = "diagnosing";
                    c.updated_at = now_iso();
                    found = true;
                    break;
                }
            }
            if (!found) return json_err(404, "Case not found: " + case_id);
        } else {
            machine     = body.value("machine", "");
            phase       = body.value("phase", "");
            description = body.value("description", "");
            pipe_size   = body.value("pipe_size", "");
            location    = body.value("location", "");
        }

        // Build user message for AI
        std::ostringstream prompt;
        prompt << "Diagnose this McElroy equipment case:\n\n"
               << "Machine: "     << (machine.empty() ? "Not specified" : machine) << "\n"
               << "Cycle Phase: " << (phase.empty() ? "Not specified" : phase) << "\n"
               << "Issue: "       << description << "\n"
               << "Pipe Size: "   << (pipe_size.empty() ? "Not specified" : pipe_size) << "\n"
               << "Location: "    << (location.empty() ? "Not specified" : location);

        std::string raw = ai.complete(DIAGNOSTIC_SYSTEM, prompt.str(), 1200);

        // Parse JSON from AI
        json diagnosis;
        try {
            // Strip markdown fences if present
            auto start = raw.find('{');
            auto end   = raw.rfind('}');
            if (start != std::string::npos && end != std::string::npos)
                diagnosis = json::parse(raw.substr(start, end - start + 1));
            else
                diagnosis = json::parse(raw);
        } catch (...) {
            return json_err(502, "AI returned unparseable response: " + raw.substr(0, 200));
        }

        // Store diagnosis on case
        if (!case_id.empty()) {
            std::lock_guard<std::mutex> lock(store.mtx);
            for (auto& c : store.cases) {
                if (c.id == case_id) {
                    c.diagnosis  = diagnosis;
                    c.status     = "diagnosed";
                    c.updated_at = now_iso();
                    break;
                }
            }
        }

        return json_ok({{"diagnosis", diagnosis}, {"case_id", case_id}});
    });

    // ── POST /api/chat ────────────────────────
    CROW_ROUTE(app, "/api/chat").methods("POST"_method)
    ([&ai](const crow::request& req) {
        json body;
        try { body = json::parse(req.body); }
        catch (...) { return json_err(400, "Invalid JSON"); }

        if (!body.contains("messages") || !body["messages"].is_array())
            return json_err(400, "messages array required");

        // Validate messages format
        json messages = body["messages"];
        for (auto& m : messages) {
            if (!m.contains("role") || !m.contains("content"))
                return json_err(400, "Each message needs role and content");
            std::string role = m["role"];
            if (role != "user" && role != "assistant")
                return json_err(400, "role must be user or assistant");
        }

        std::string reply = ai.chat(CHAT_SYSTEM, messages, 1024);
        return json_ok({{"reply", reply}});
    });

    // ── GET /api/parts ────────────────────────
    CROW_ROUTE(app, "/api/parts")
    ([&store](const crow::request& req) {
        auto params = req.url_params;
        std::string q       = params.get("q")       ? params.get("q")       : "";
        std::string machine = params.get("machine") ? params.get("machine") : "";
        std::string cat     = params.get("category")? params.get("category"): "";
        std::string stock   = params.get("stock")   ? params.get("stock")   : "";

        std::lock_guard<std::mutex> lock(store.mtx);
        json arr = json::array();
        for (auto& p : store.parts) {
            bool match = true;
            if (!q.empty()       && !contains_ci(p.name, q) && !contains_ci(p.number, q) && !contains_ci(p.description, q)) match = false;
            if (!machine.empty() && !contains_ci(p.machine, machine)) match = false;
            if (!cat.empty()     && !contains_ci(p.category, cat))    match = false;
            if (!stock.empty()   && p.stock_status != stock)          match = false;
            if (match) arr.push_back(p.to_json());
        }
        return json_ok({{"parts", arr}, {"count", (int)arr.size()}});
    });

    // ── POST /api/escalate ────────────────────
    CROW_ROUTE(app, "/api/escalate").methods("POST"_method)
    ([&store, &ai](const crow::request& req) {
        json body;
        try { body = json::parse(req.body); }
        catch (...) { return json_err(400, "Invalid JSON"); }

        if (!body.contains("case_id"))
            return json_err(400, "case_id required");

        std::string case_id = body["case_id"];
        std::string level   = body.value("level", "2");  // 1=onsite, 2=phone, 3=rma
        std::string notes   = body.value("notes", "");

        // Find case and generate AI brief
        std::string case_desc, case_machine, case_phase;
        json case_diag = nullptr;
        {
            std::lock_guard<std::mutex> lock(store.mtx);
            for (auto& c : store.cases) {
                if (c.id == case_id) {
                    case_desc    = c.description;
                    case_machine = c.machine;
                    case_phase   = c.phase;
                    case_diag    = c.diagnosis;
                    c.status     = "escalated";
                    c.escalation_level = level;
                    c.notes      = notes;
                    c.updated_at = now_iso();
                    break;
                }
            }
        }

        // Generate escalation brief via AI
        std::ostringstream brief_prompt;
        brief_prompt << "Case ID: " << case_id << "\n"
                     << "Machine: " << case_machine << "\n"
                     << "Phase: "   << case_phase << "\n"
                     << "Issue: "   << case_desc << "\n";
        if (!case_diag.is_null() && case_diag.contains("hypotheses")) {
            brief_prompt << "Previous diagnosis hypotheses tested:\n";
            for (auto& h : case_diag["hypotheses"])
                brief_prompt << "  - " << h.value("title","") << " (" << h.value("confidence",0) << "% confidence)\n";
        }
        if (!notes.empty()) brief_prompt << "Tech notes: " << notes;

        std::string brief = ai.complete(ESCALATION_BRIEF_SYSTEM, brief_prompt.str(), 512);

        std::map<std::string, std::string> level_labels = {
            {"1", "Senior tech on-site dispatch"},
            {"2", "McElroy Tech Support remote session"},
            {"3", "Factory return (RMA)"}
        };
        std::string label = level_labels.count(level) ? level_labels[level] : "Escalated";

        return json_ok({
            {"case_id", case_id},
            {"escalation_level", level},
            {"escalation_type", label},
            {"ai_brief", brief},
            {"status", "escalated"},
            {"escalated_at", now_iso()}
        });
    });

    // ── GET /api/kb ───────────────────────────
    CROW_ROUTE(app, "/api/kb")
    ([&store](const crow::request& req) {
        auto params = req.url_params;
        std::string q       = params.get("q")       ? params.get("q")       : "";
        std::string machine = params.get("machine") ? params.get("machine") : "";

        std::lock_guard<std::mutex> lock(store.mtx);
        json arr = json::array();
        for (auto& e : store.kb) {
            bool match = true;
            if (!q.empty()       && !contains_ci(e.title, q) && !contains_ci(e.fix, q)) match = false;
            if (!machine.empty() && !contains_ci(e.machine, machine))                   match = false;
            if (match) arr.push_back(e.to_json());
        }
        return json_ok({{"kb", arr}, {"count", (int)arr.size()}});
    });

    // ── POST /api/kb ──────────────────────────
    CROW_ROUTE(app, "/api/kb").methods("POST"_method)
    ([&store](const crow::request& req) {
        json body;
        try { body = json::parse(req.body); }
        catch (...) { return json_err(400, "Invalid JSON"); }

        if (!body.contains("title") || !body.contains("fix"))
            return json_err(400, "title and fix are required");

        std::lock_guard<std::mutex> lock(store.mtx);
        KBEntry e;
        e.id              = make_id("KB-", ++store.kb_counter);
        e.title           = body["title"];
        e.machine         = body.value("machine", "");
        e.failure_mode    = body.value("failure_mode", "");
        e.fix             = body["fix"];
        e.reference_count = 0;
        e.created_at      = now_iso();
        e.case_id         = body.value("case_id", "");

        // If linked to a case, mark it resolved
        if (!e.case_id.empty()) {
            for (auto& c : store.cases)
                if (c.id == e.case_id) { c.status = "resolved"; c.updated_at = now_iso(); break; }
        }

        store.kb.push_back(e);
        return json_ok({{"entry", e.to_json()}, {"message", "KB entry added"}});
    });

    // ── 404 fallback ──────────────────────────
    app.route_dynamic("/")([](){ return crow::response(200, "Mechro McElroy API — v1.0"); });

    // Start server
    int port = 8080;
    if (auto* p = std::getenv("PORT")) port = std::stoi(p);

    std::cout << "╔══════════════════════════════════════════╗\n";
    std::cout << "║  Mechro x McElroy API Server             ║\n";
    std::cout << "║  Port: " << port << "                              ║\n";
    std::cout << "╚══════════════════════════════════════════╝\n";
    std::cout << "Endpoints:\n";
    std::cout << "  POST /api/cases       — New case intake\n";
    std::cout << "  GET  /api/cases       — List all cases\n";
    std::cout << "  POST /api/diagnose    — AI diagnosis\n";
    std::cout << "  POST /api/chat        — AI chat\n";
    std::cout << "  GET  /api/parts       — Parts catalog\n";
    std::cout << "  POST /api/escalate    — Escalate case\n";
    std::cout << "  GET  /api/kb          — Knowledge base\n";
    std::cout << "  GET  /api/dashboard   — Stats\n\n";

    app.port(port).multithreaded().run();

    curl_global_cleanup();
    return 0;
}
