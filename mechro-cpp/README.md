# Mechro x McElroy — C++ REST API Backend

Full agentic diagnostic pipeline for McElroy pipe fusion equipment.
Built with Crow (C++ HTTP), nlohmann/json, libcurl, and the Anthropic API.

---

## Quick Start

### 1. Dependencies (Ubuntu/Debian)
```bash
sudo apt-get install -y g++ libcurl4-openssl-dev libasio-dev libboost-dev libssl-dev
git clone --depth=1 --branch v1.0+5 https://github.com/CrowCpp/Crow.git crow-src
```

### 2. Build
```bash
cd mechro/
make
```

### 3. Run
```bash
export ANTHROPIC_API_KEY=sk-ant-...
./mechro_server
# Optional: PORT=3000 ./mechro_server
```

Server starts on port 8080 by default.

---

## API Endpoints

### Cases (Issue Pipeline)

| Method | Path | Description |
|--------|------|-------------|
| POST | /api/cases | Submit new case (intake) |
| GET | /api/cases | List all cases (`?status=open|diagnosed|resolved|escalated`) |
| GET | /api/cases/:id | Get single case with full diagnosis |
| PATCH | /api/cases/:id | Update case status or notes |

**POST /api/cases — Request body:**
```json
{
  "machine":     "TracStar 618",
  "serial":      "MCE-XXXXXX",
  "phase":       "Cooling / hold",
  "description": "Pressure dropping during cooling phase after last night's rain...",
  "technician":  "Jake",
  "pipe_size":   "12 inch HDPE",
  "location":    "Tulsa water main project"
}
```

---

### AI Diagnosis

| Method | Path | Description |
|--------|------|-------------|
| POST | /api/diagnose | Run AI diagnosis — returns ranked hypotheses |

**POST /api/diagnose — by case ID:**
```json
{ "case_id": "MCE-2026-0011" }
```

**POST /api/diagnose — direct (no case required):**
```json
{
  "machine":     "TracStar 500",
  "phase":       "Cooling",
  "description": "Pressure keeps dropping during hold phase",
  "pipe_size":   "8 inch"
}
```

**Response:**
```json
{
  "diagnosis": {
    "summary": "...",
    "hypotheses": [
      { "rank": 1, "title": "Hydraulic cylinder seal wear", "confidence": 85,
        "action": "Check drag pressure baseline...", "parts": ["HYD-4401: Seal Kit"] }
    ],
    "signals": {
      "machine": "TracStar 500", "phase": "Cooling",
      "failure_mode": "Pressure loss", "likely_root_cause": "Hydraulic seals",
      "downtime_risk": "High", "urgency": "Immediate"
    },
    "safety_note": ""
  }
}
```

---

### AI Chat (Multi-turn)

| Method | Path | Description |
|--------|------|-------------|
| POST | /api/chat | Multi-turn diagnostic chat |

**Request:**
```json
{
  "messages": [
    { "role": "user", "content": "TracStar 618 won't hold pressure during cooling" },
    { "role": "assistant", "content": "Let's start with drag pressure..." },
    { "role": "user", "content": "Drag pressure is normal at 200 PSI" }
  ]
}
```

---

### Parts Catalog

| Method | Path | Description |
|--------|------|-------------|
| GET | /api/parts | List/search parts |

**Query params:** `?q=heater&machine=TracStar&category=Hydraulic&stock=low`

---

### Escalation

| Method | Path | Description |
|--------|------|-------------|
| POST | /api/escalate | Escalate case — AI generates brief |

**Request:**
```json
{
  "case_id": "MCE-2026-0011",
  "level":   "2",
  "notes":   "Already replaced PRV, no change"
}
```

Levels: `1` = on-site dispatch, `2` = McElroy phone support, `3` = factory RMA

---

## Architecture

```
mechro_server (C++17)
├── Crow HTTP server (multithreaded)
├── In-memory DataStore (mutex-protected)
│   ├── Cases vector
│   ├── Parts catalog
│   └── Knowledge base
└── AnthropicClient (libcurl)
    ├── complete()  — single-turn JSON diagnosis
    ├── chat()      — multi-turn expert Q&A
    └── (escalation brief generation)
```

## Production Notes

- **Persistence:** Add SQLite (sqlite3) or PostgreSQL (libpq) — swap the `DataStore` class
- **Auth:** Add Crow middleware for Bearer token validation
- **Rate limiting:** Wrap `AnthropicClient::call()` with a token bucket
- **Deploy:** Compile and run behind nginx as a reverse proxy on port 443
- **Scale:** Each `app.multithreaded()` thread handles concurrent requests; libcurl calls are blocking per-thread
