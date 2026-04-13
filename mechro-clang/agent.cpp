/*
 * Mechro x McElroy — Zero-Dependency C++ Agent
 * =========================================
 * Fulfilling "Least Libraries Possible" requirement.
 * ONLY STANDARD C++ - NO EXTERNAL DEPS.
 */

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>

// Minimal JSON escape helper
std::string json_esc(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else out += c;
    }
    return out;
}

// ─────────────────────────────────────────────
// Simulation Logic (The original C++ Agent Logic)
// ─────────────────────────────────────────────

std::string get_simulated_diag(const std::string& input) {
    std::string low = input;
    std::transform(low.begin(), low.end(), low.begin(), ::tolower);

    if (low.find("pressure") != std::string::npos || low.find("hydraulic") != std::string::npos) {
        return R"({
  "summary": "SIMULATED: Potential hydraulic seal wear detected. Pressure loss during cooling hold is consistent with CYL-4401 seal degradation on TracStar equipment.",
  "hypotheses": [
    {"rank":1,"title":"Hydraulic cylinder seal wear","confidence":85,"action":"Check drag pressure and inspect for leaks. Rebuild with HYD-4401 kit.","parts":["HYD-4401: Seal Kit"]},
    {"rank":2,"title":"PRV drift","confidence":45,"action":"Verify relief valve setting and recalibrate if necessary.","parts":[]}
  ],
  "signals": {"machine":"TracStar","phase":"Cooling","failure_mode":"Pressure drop","likely_root_cause":"Seals","downtime_risk":"High","urgency":"Immediate"},
  "safety_note": "Ensure machine is locked out and pressure is relieved before hydraulic service."
})";
    }

    if (low.find("heater") != std::string::npos || low.find("temperature") != std::string::npos) {
        return R"({
  "summary": "SIMULATED: Heater plate temperature instability detected. Likely related to RTD sensor degradation or solid-state relay failure.",
  "hypotheses": [
    {"rank":1,"title":"RTD Sensor Failure","confidence":90,"action":"Check the resistance of the RTD sensor. Replace if out of spec.","parts":["SNS-RTD: Heater Sensor"]},
    {"rank":2,"title":"Solid State Relay burned out","confidence":60,"action":"Inspect the PDU for blown fuses or SSR malfunction.","parts":["RLY-SSR: Solid State Relay"]}
  ],
  "signals": {"machine":"Acrobat or TracStar","phase":"Heating","failure_mode":"Temperature control loss","likely_root_cause":"Electronics","downtime_risk":"Medium","urgency":"Soon"},
  "safety_note": "Warning: Heater plate can cause severe burns. Allow to cool before touching."
})";
    }

    if (low.find("trimmer") != std::string::npos || low.find("facing") != std::string::npos) {
        return R"({
  "summary": "SIMULATED: Trimmer motor overload or physical obstruction. Commonly seen when trimmer blades are dull or locking mechanism is engaged.",
  "hypotheses": [
    {"rank":1,"title":"Dull Trimmer Blades","confidence":80,"action":"Inspect and rotate or replace trimmer blades.","parts":["BLD-TRM: Trimmer Blades"]},
    {"rank":2,"title":"Hydraulic Motor Overload","confidence":50,"action":"Verify hydraulic pressure to the trimmer motor.","parts":[]}
  ],
  "signals": {"machine":"All","phase":"Facing","failure_mode":"Mechanical obstruction","likely_root_cause":"Blades","downtime_risk":"Medium","urgency":"Soon"},
  "safety_note": "Keep hands clear of trimmer assembly while hydraulic power is active."
})";
    }

    return R"({
  "summary": "SIMULATED: General machine anomaly detected. Initial pattern suggests alignment or sensor calibration error typical of McElroy field use.",
  "hypotheses": [
    {"rank":1,"title":"Sensor out of calibration","confidence":70,"action":"Re-zero all sensors per McElroy protocol using DataLogger.","parts":[]},
    {"rank":2,"title":"Operator procedure variance","confidence":40,"action":"Verify tech is following McElroy University fusion procedures.","parts":[]}
  ],
  "signals": {"machine":"Universal McElroy Machine","phase":"Unknown","failure_mode":"Non-specific","likely_root_cause":"Calibration","downtime_risk":"Low","urgency":"Monitor"},
  "safety_note": "Follow standard PPE and job site safety protocols."
})";
}

std::string get_chat_response(const std::string& input) {
    std::string low = input;
    std::transform(low.begin(), low.end(), low.begin(), ::tolower);
    std::string reply;
    
    if (low.find("heater") != std::string::npos || low.find("temp") != std::string::npos) {
        reply = "[SIMULATED AI] As a specialized McElroy AI, I suspect a heater plate issue. Check the RTD sensor connections on your TracStar machine. A faulty sensor or damaged extension cord is a common culprit for temperature fluctuations.";
    } else if (low.find("pressure") != std::string::npos || low.find("hydraulic") != std::string::npos || low.find("fluid") != std::string::npos) {
        reply = "[SIMULATED AI] For hydraulic pressure loss during the cooling phase, the AI recommends inspecting the cylinder seals or the directional control valve. Ensure drag pressure is properly calibrated on your DataLogger.";
    } else if (low.find("trimmer") != std::string::npos || low.find("face") != std::string::npos) {
        reply = "[SIMULATED AI] Trimmer malfunctions are typically due to dull blades causing motor overload, or hydraulic pressure issues. Please verify the blades are sharp and rotate them if necessary.";
    } else if (low.find("datalogger") != std::string::npos) {
        reply = "[SIMULATED AI] The DataLogger relies on accurate transducers. If the joint report shows anomalies, verify the transducer calibration and check the battery level of your tablet.";
    } else {
        reply = "[SIMULATED AI] As an AI specialized in McElroy fusion equipment, I can help diagnose issues with TracStar, PitBull, and Acrobat machines. Please provide more details about the symptoms you are experiencing.";
    }
    
    return "{\"reply\": \"" + json_esc(reply) + "\"}";
}

int main(int argc, char** argv) {
    std::string task;
    std::string input;
    
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--task" && i + 1 < argc) task = argv[++i];
        if (arg == "--input" && i + 1 < argc) input = argv[++i];
    }

    if (task == "diagnose") {
        std::cout << get_simulated_diag(input) << std::endl;
    } else if (task == "chat") {
        std::cout << get_chat_response(input) << std::endl;
    } else {
        std::cerr << "Agent Offline or Unknown Task" << std::endl;
        return 1;
    }

    return 0;
}
