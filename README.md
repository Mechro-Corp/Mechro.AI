# Mechro × McElroy — AI Diagnostic Agent

Hybrid diagnostic platform for McElroy pipe fusion equipment.
Multi-engine architecture: C++ KB agent + Claude Haiku cloud AI.

## Architecture

```
Browser (index.html / ops.html)
│
▼
server.js ──── Python perception (logic_module.py)
│
├── cpp-agent → mechro-clang/agent.cpp (101-problem KB, subprocess)
├── local-agent → mechro-clang/agent.c (socket server, <1ms)
├── anthropic → Claude Haiku 4.5 API (cloud AI, ~200ms)
└── ollama → llama3.2:1b (local LLM, optional)
```

## Quick Start

**1. Set your API key**

```bash
export ANTHROPIC_API_KEY=sk-ant-your-key-here
```

**2. Build the C agents**

```bash
cd mechro-clang
gcc -O2 agent.c -o mechro_agent
g++ -std=c++17 -O2 agent.cpp -o mechro_agent_cpp
```

**3. Start the socket agent (optional — only needed for local-agent engine)**

```bash
./mechro_agent ../kb.json
```

**4. Start the server**

```bash
cd ..
node server.js
```

**5. Open the app**

```
http://localhost:8080
```

## Engines

|Engine |Description |Requires |
|-------------|---------------------------------------|---------------------|
|`cpp-agent` |C++ KB subprocess, 101 McElroy problems|Compiled binary |
|`local-agent`|C socket agent, ultra-fast |Socket daemon running|
|`anthropic` |Claude Haiku 4.5 live AI |API key |
|`ollama` |Local LLM (llama3.2:1b) |Ollama running |

## Files

|File |Purpose |
|----------------------------|---------------------------------|
|`server.js` |Node.js bridge + API proxy |
|`index.html` |Chat diagnostic UI |
|`ops.html` |Operations dashboard |
|`kb.json` |96-problem McElroy knowledge base|
|`logic_module.py` |Python jargon normalizer |
|`mechro-clang/agent.c` |C socket server (local-agent) |
|`mechro-clang/agent.cpp` |C++ subprocess agent (cpp-agent) |
|`mechro-clang/McElroyKB.hpp`|101-problem C++ knowledge base |

## Debug

Check AI call logs:

```bash
cat logs/ai_metrics.json
```

Test live Anthropic connection:

```bash
curl -s -X POST http://localhost:8080/api/diagnose \
-H "Content-Type: application/json" \
-d '{"description":"heater not reaching temperature","engine":"anthropic"}' \
| python3 -m json.tool
```

If response contains `SIMULATED` — API key is not set.
If response contains real diagnosis — you are live.
