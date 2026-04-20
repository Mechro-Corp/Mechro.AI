const http = require('http');
const https = require('https');
const { execFile } = require('child_process');
const fs = require('fs');
const path = require('path');
const net = require('net');

// ─── Timeouts (ms) — tune these for your hardware ─────────────
const TIMEOUT = {
python: 5_000, // perception layer
c_agent: 3_000, // local socket agent
anthropic: 30_000, // Anthropic API (Haiku is fast but allow buffer)
ollama: 60_000, // local LLM can be slow
request: 45_000, // overall HTTP request budget
};

/**
* 1. Python "Perception" Layer
*/
async function runPythonPerception(text) {
return new Promise((resolve) => {
const scriptPath = path.join(__dirname, 'logic_module.py');
const proc = execFile('python3', [scriptPath, text], { timeout: TIMEOUT.python }, (error, stdout) => {
if (error) {
console.error("Python Error:", error.code === 'ETIMEDOUT' ? 'TIMEOUT' : error.message);
return resolve({ normalized: text, keywords: text.toLowerCase().split(/\s+/).filter(w => w.length > 3) });
}
try { resolve(JSON.parse(stdout)); }
catch { resolve({ normalized: text, keywords: [] }); }
});
});
}

/**
* 2. C-Agent Socket Layer
* Connects to the Unix Domain Socket of agent.c (socket server).
*/
async function queryAgent(keywords) {
return new Promise((resolve) => { // resolve-only — never rejects to caller
const client = net.createConnection({ path: '/tmp/mechro.sock' });
let settled = false;

const finish = (result) => {
if (settled) return;
settled = true;
client.destroy();
resolve(result);
};

const timer = setTimeout(() => {
finish({ summary: "C-Agent timeout — hardware heuristics unavailable.", source: "timeout" });
}, TIMEOUT.c_agent);

client.on('connect', () => { client.write(keywords.join(' ')); });

client.on('data', (data) => {
clearTimeout(timer);
try { finish(JSON.parse(data.toString())); }
catch { finish({ summary: "C-Agent returned malformed response.", source: "parse-error" }); }
});

client.on('error', (err) => {
clearTimeout(timer);
finish({ summary: `C-Agent offline: ${err.message}`, source: "offline" });
});
});
}

/**
* 2b. C++ CLI Agent (agent.cpp — subprocess mode)
* Called with --task diagnose or --task chat.
*/
async function queryCppAgent(task, input) {
return new Promise((resolve) => {
const agentPath = path.join(__dirname, 'mechro-clang', 'mechro_agent_cpp');
if (!fs.existsSync(agentPath)) {
return resolve({ summary: "C++ agent binary not found. Run: cd mechro-clang && g++ -std=c++17 -O2 agent.cpp -o mechro_agent_cpp", source: "not-built" });
}

execFile(agentPath, ['--task', task, '--input', input],
{ timeout: TIMEOUT.c_agent },
(error, stdout, stderr) => {
if (error) {
const reason = error.code === 'ETIMEDOUT' ? 'timeout' : error.message;
return resolve({ summary: `C++ agent error: ${reason}`, source: "cpp-error" });
}
try { resolve(JSON.parse(stdout)); }
catch { resolve({ summary: stdout.trim() || "C++ agent empty response", source: "cpp-raw" }); }
}
);
});
}

/**
* 3. AI logging
*/
async function logInteraction(model, input, output, duration) {
try {
const logDir = path.join(__dirname, 'logs');
if (!fs.existsSync(logDir)) fs.mkdirSync(logDir, { recursive: true });
const logPath = path.join(logDir, 'ai_metrics.json');
let logs = [];
if (fs.existsSync(logPath)) {
try { logs = JSON.parse(fs.readFileSync(logPath, 'utf8')); } catch { logs = []; }
}
logs.push({
timestamp: new Date().toISOString(),
model,
prompt: input.substring(0, 100) + (input.length > 100 ? '...' : ''),
duration_ms: Math.round(duration),
status: output.error ? 'error' : 'success'
});
fs.writeFileSync(logPath, JSON.stringify(logs, null, 2));
console.log(`[AI LOG] ${model} | ${Math.round(duration)}ms | ${output.error ? 'error' : 'ok'}`);
} catch (e) {
console.error('[AI LOG] write failed:', e.message);
}
}

/**
* 4. Ollama (local LLM)
*/
async function runOllama(prompt) {
const start = performance.now();
const controller = new AbortController();
const timer = setTimeout(() => controller.abort(), TIMEOUT.ollama);
try {
const response = await fetch('http://localhost:11434/api/generate', {
method: 'POST',
signal: controller.signal,
body: JSON.stringify({ model: 'llama3.2:1b', prompt: `McElroy equipment expert. Diagnose: ${prompt}`, stream: false })
});
clearTimeout(timer);
const data = await response.json();
const duration = performance.now() - start;
await logInteraction('ollama-llama3.2:1b', prompt, data, duration);
return { response: data.response, duration };
} catch (e) {
clearTimeout(timer);
const duration = performance.now() - start;
const err = { error: e.name === 'AbortError' ? 'Ollama timeout' : e.message };
await logInteraction('ollama-llama3.2:1b', prompt, err, duration);
return { ...err, duration };
}
}

/**
* 5. Anthropic Claude
*
* Token budget strategy:
* - System prompt: ~120 tokens (concise, domain-specific)
* - User prompt: capped at 500 tokens (~375 words) before sending
* - max_tokens: 512 — enough for a clear diagnostic, avoids long runoff
* - Total budget: ~1150 tokens — well within Haiku limits, fast response
*
* Why this prevents Simon's timeout:
* - Your 7000-token prompt was hitting Haiku's max_tokens ceiling and
* generating a very long streamed response. At ~32 tok/s that's 200+ seconds.
* - Capping input + output keeps round-trip under 5 seconds on Haiku.
*/
async function runAnthropic(prompt) {
const start = performance.now();
const API_KEY = process.env.ANTHROPIC_API_KEY || "simulate";

if (API_KEY === "simulate") {
await new Promise(r => setTimeout(r, 400));
const data = { content: [{ text: "SIMULATED: Check hydraulic pressure at the main manifold. Possible PRV failure." }] };
const duration = performance.now() - start;
await logInteraction('anthropic-simulated', prompt, data, duration);
return { response: data.content[0].text, duration };
}

// ── Cap input to ~500 tokens (≈2000 chars) ──────────────────
const MAX_PROMPT_CHARS = 2000;
const trimmedPrompt = prompt.length > MAX_PROMPT_CHARS
? prompt.substring(0, MAX_PROMPT_CHARS) + '\n[Input trimmed to fit token budget]'
: prompt;

const controller = new AbortController();
const timer = setTimeout(() => controller.abort(), TIMEOUT.anthropic);

try {
const response = await fetch('https://api.anthropic.com/v1/messages', {
method: 'POST',
signal: controller.signal,
headers: {
'x-api-key': API_KEY,
'anthropic-version': '2023-06-01',
'content-type': 'application/json'
},
body: JSON.stringify({
model: 'claude-haiku-4-5-20251001', // latest Haiku — fastest + cheapest
max_tokens: 512, // capped: prevents long runoff
system: "You are a diagnostic AI for McElroy pipe fusion equipment (TracStar, PitBull, Acrobat). Respond with: 1) most likely cause, 2) immediate action, 3) part numbers if applicable. Be concise.",
messages: [{ role: 'user', content: trimmedPrompt }]
})
});

clearTimeout(timer);

if (!response.ok) {
const errText = await response.text();
throw new Error(`Anthropic API ${response.status}: ${errText.substring(0, 200)}`);
}

const data = await response.json();
const duration = performance.now() - start;
await logInteraction('anthropic-claude-haiku', prompt, data, duration);
return { response: data.content[0].text, duration };

} catch (e) {
clearTimeout(timer);
const duration = performance.now() - start;
const err = { error: e.name === 'AbortError' ? `Anthropic timeout after ${TIMEOUT.anthropic}ms` : e.message };
await logInteraction('anthropic-claude-haiku', prompt, err, duration);
return { ...err, duration };
}
}

// ─── Server setup ──────────────────────────────────────────────
const PORT = 8080;
const DB_FILE = path.join(__dirname, 'data.json');

let db = { cases: [], kb: [], case_counter: 100 };
if (fs.existsSync(DB_FILE)) {
try { db = JSON.parse(fs.readFileSync(DB_FILE, 'utf8')); } catch { /* use default */ }
}

const server = http.createServer((req, res) => {
// ── Static file serving ──────────────────────────────────
let filePath = '.' + req.url;
if (filePath === './') filePath = './index.html';

if (!req.url.startsWith('/api/')) {
const ext = path.extname(filePath);
const types = { '.html': 'text/html', '.js': 'text/javascript', '.css': 'text/css' };
if (fs.existsSync(filePath)) {
res.writeHead(200, { 'Content-Type': types[ext] || 'text/plain' });
return fs.createReadStream(filePath).pipe(res);
}
}

// ── CORS ─────────────────────────────────────────────────
res.setHeader('Access-Control-Allow-Origin', '*');
res.setHeader('Access-Control-Allow-Headers', 'Content-Type');
if (req.method === 'OPTIONS') return res.end();

// ── Overall request timeout ───────────────────────────────
let requestSettled = false;
const requestTimer = setTimeout(() => {
if (!requestSettled) {
requestSettled = true;
console.warn('[REQUEST] Overall timeout hit');
res.writeHead(504);
res.end(JSON.stringify({ error: 'Request timeout', timeout_ms: TIMEOUT.request }));
}
}, TIMEOUT.request);

const safeEnd = (payload) => {
if (requestSettled) return;
requestSettled = true;
clearTimeout(requestTimer);
res.end(typeof payload === 'string' ? payload : JSON.stringify(payload));
};

let body = '';
req.on('data', c => body += c);
req.on('end', async () => {
const url = new URL(req.url, `http://localhost:${PORT}`);
try {
// GET /api/cases
if (url.pathname === '/api/cases' && req.method === 'GET') {
return safeEnd({ cases: db.cases });
}

// POST /api/cases
if (url.pathname === '/api/cases' && req.method === 'POST') {
const c = { id: `MCE-${++db.case_counter}`, status: 'open', created_at: new Date(), ...JSON.parse(body) };
db.cases.unshift(c);
fs.writeFileSync(DB_FILE, JSON.stringify(db));
return safeEnd({ case: c });
}

// POST /api/diagnose
if (url.pathname === '/api/diagnose') {
const data = JSON.parse(body);
const engine = data.engine || 'local-agent';

if (data.case_id && !data.description) {
const found = db.cases.find(c => c.id === data.case_id);
if (found) data.description = found.description;
}

const input = data.description || '';
console.log(`-> Phase 1: Python Perception (engine: ${engine})`);
const perception = await runPythonPerception(input);

let diagnosis = { summary: "Engine selection failed." };
let timing = 0;

if (engine === 'ollama') {
console.log("-> Phase 2: Ollama...");
const result = await runOllama(input);
diagnosis = { summary: result.response || result.error || "Ollama failed." };
timing = result.duration;

} else if (engine === 'anthropic') {
console.log("-> Phase 2: Anthropic Haiku...");
const result = await runAnthropic(input);
diagnosis = { summary: result.response || result.error || "Anthropic failed." };
timing = result.duration;

} else if (engine === 'cpp-agent') {
console.log("-> Phase 2: C++ KB Agent (subprocess)...");
const start = performance.now();
const result = await queryCppAgent('diagnose', input);
diagnosis = result;
timing = performance.now() - start;

} else {
// default: local-agent (socket — agent.c)
console.log("-> Phase 2: C Socket Agent...");
const start = performance.now();
diagnosis = await queryAgent(perception.keywords);
timing = performance.now() - start;
}

return safeEnd({
diagnosis: { ...diagnosis, perception },
engine,
timing_ms: Math.round(timing)
});
}

// GET /api/metrics/ai
if (url.pathname === '/api/metrics/ai') {
const logPath = path.join(__dirname, 'logs', 'ai_metrics.json');
const logs = fs.existsSync(logPath) ? fs.readFileSync(logPath, 'utf8') : '[]';
return safeEnd(logs);
}

// GET /api/dashboard
if (url.pathname === '/api/dashboard') {
return safeEnd({
open_cases: db.cases.filter(c => c.status !== 'resolved').length,
resolved_today: db.cases.filter(c => c.status === 'resolved').length,
downtime_prevented_usd: 1_200_000
});
}

safeEnd({ error: 'Not found', path: url.pathname });

} catch (e) {
console.error("API Error:", e.message);
safeEnd({ error: e.message });
}
});
});

server.listen(PORT, () => {
console.log(`✓ Mechro Server: http://localhost:${PORT}`);
console.log(` Timeouts — Anthropic: ${TIMEOUT.anthropic}ms | C-Agent: ${TIMEOUT.c_agent}ms | Request: ${TIMEOUT.request}ms`);
});
