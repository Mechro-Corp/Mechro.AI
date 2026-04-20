/*

- Mechro x McElroy — C++ Diagnostic Agent v2
- ===========================================
- Zero external dependencies — pure C++17.
- Loaded by server.js via --task diagnose / --task chat.
-
- Upgrade from v1:
- - Pulls from McElroyKB.hpp (101 structured problems)
- - Multi-keyword scoring (best match, not first match)
- - Severity 1-5 with urgency label
- - Safety flag: safety_note prepended when severity >= 4
- - Hypotheses ranked by keyword score
- - chat mode uses same KB (no more hardcoded if/else chains)
*/

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include "McElroyKB.hpp"

// ─── JSON helpers ──────────────────────────────────────────────

static std::string json_esc(const std::string& s) {
std::string out;
out.reserve(s.size());
for (char c : s) {
if (c == '"') out += "\\\"";
else if (c == '\\') out += "\\\\";
else if (c == '\n') out += "\\n";
else if (c == '\r') out += "\\r";
else out += c;
}
return out;
}

static std::string to_lower(std::string s) {
std::transform(s.begin(), s.end(), s.begin(), ::tolower);
return s;
}

// ─── Scored match list (top-N) ─────────────────────────────────

struct ScoredProblem {
const Problem* p;
int score;
};

static std::vector<ScoredProblem> top_matches(const std::string& input_low, int n = 3) {
std::vector<ScoredProblem> scored;
for (const auto& pr : get_kb()) {
int s = 0;
for (const auto& kw : pr.keywords)
if (input_low.find(kw) != std::string::npos) s++;
if (s > 0) scored.push_back({&pr, s});
}
std::sort(scored.begin(), scored.end(),
[](const ScoredProblem& a, const ScoredProblem& b){ return a.score > b.score; });
if ((int)scored.size() > n) scored.resize(n);
return scored;
}

// ─── /diagnose response ────────────────────────────────────────

static std::string get_diag(const std::string& input) {
const std::string low = to_lower(input);
auto matches = top_matches(low, 3);

if (matches.empty()) {
// Fallback to G10
const Problem* g10 = nullptr;
for (const auto& p : get_kb())
if (p.code == "G10") { g10 = &p; break; }
if (g10) matches.push_back({g10, 0});
}

const Problem& primary = *matches[0].p;
const std::string urgency = urgency_label(primary.severity);

// Build hypotheses array
std::string hyp_arr = "[";
for (int i = 0; i < (int)matches.size(); i++) {
const Problem& m = *matches[i].p;
int confidence = std::max(30, 95 - (matches[0].score - matches[i].score) * 20);
if (i > 0) hyp_arr += ",";
hyp_arr += "{\"rank\":" + std::to_string(i+1) +
",\"code\":\"" + json_esc(m.code) + "\"" +
",\"title\":\"" + json_esc(m.probable_cause) + "\"" +
",\"confidence\":" + std::to_string(confidence) +
",\"action\":\"" + json_esc(m.solution) + "\"" +
",\"parts\":\"" + json_esc(m.parts) + "\"}";
}
hyp_arr += "]";

std::string safety = primary.safety_flag
? json_esc(primary.safety_note)
: "Follow standard PPE and job site safety protocols.";

std::string out =
"{\n"
" \"code\": \"" + json_esc(primary.code) + "\",\n"
" \"category\": \"" + json_esc(primary.category) + "\",\n"
" \"summary\": \"" + json_esc(primary.symptom) + "\",\n"
" \"probable_cause\": \""+ json_esc(primary.probable_cause)+ "\",\n"
" \"solution\": \"" + json_esc(primary.solution) + "\",\n"
" \"parts\": \"" + json_esc(primary.parts) + "\",\n"
" \"hypotheses\": " + hyp_arr + ",\n"
" \"signals\": {"
"\"machine\":\"" + json_esc(primary.machine) + "\","
"\"phase\":\"" + json_esc(primary.phase) + "\","
"\"urgency\":\"" + urgency + "\","
"\"severity\":" + std::to_string(primary.severity) + ","
"\"downtime_risk\":\"" + (primary.severity >= 4 ? "High" : primary.severity >= 3 ? "Medium" : "Low") + "\"},\n"
" \"safety_note\": \"" + safety + "\",\n"
" \"source\": \"C++ KB v2 — " + std::to_string(get_kb().size()) + " problems\"\n"
"}";

return out;
}

// ─── /chat response ────────────────────────────────────────────

static std::string get_chat(const std::string& input) {
const std::string low = to_lower(input);
auto matches = top_matches(low, 1);

std::string reply;

if (!matches.empty()) {
const Problem& m = *matches[0].p;
reply = "[McElroy AI] ";
if (m.safety_flag)
reply += "⚠ " + m.safety_note + " — ";
reply += m.symptom + ". Most likely cause: " + m.probable_cause + ". ";
reply += "Recommended action: " + m.solution;
if (!m.parts.empty())
reply += " Parts: " + m.parts + ".";
} else {
reply = "[McElroy AI] I specialize in McElroy TracStar, PitBull, and Acrobat fusion equipment. "
"Please describe the symptom in more detail — include machine model, fusion phase, and what you observe.";
}

return "{\"reply\": \"" + json_esc(reply) + "\","
" \"kb_size\": " + std::to_string(get_kb().size()) + "}";
}

// ─── Main ──────────────────────────────────────────────────────

int main(int argc, char** argv) {
std::string task, input;
for (int i = 1; i < argc; ++i) {
std::string arg = argv[i];
if (arg == "--task" && i + 1 < argc) task = argv[++i];
if (arg == "--input" && i + 1 < argc) input = argv[++i];
}

if (task == "diagnose") std::cout << get_diag(input) << std::endl;
else if (task == "chat") std::cout << get_chat(input) << std::endl;
else { std::cerr << "Agent Offline or Unknown Task" << std::endl; return 1; }

return 0;
}
