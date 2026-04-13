const http = require('http');
const https = require('https');
const { execFile } = require('child_process');
const fs = require('fs');
const path = require('path');
const net = require('net');

/**
 * 1. Python "Perception" Layer
 * Calls logic_module.py to normalize technician jargon.
 */
async function runPythonPerception(text) {
    return new Promise((resolve) => {
        const scriptPath = path.join(__dirname, 'logic_module.py');
        execFile('python3', [scriptPath, text], (error, stdout) => {
            if (error) {
                console.error("Python Error:", error);
                return resolve({ normalized: text, keywords: [] });
            }
            try {
                resolve(JSON.parse(stdout));
            } catch (e) {
                resolve({ normalized: text, keywords: [] });
            }
        });
    });
}

/**
 * 2. C++ "Reasoning" Layer
 * Connects to the Unix Domain Socket of the C-Agent.
 */
async function queryAgent(keywords) {
    return new Promise((resolve, reject) => {
        const client = net.createConnection({ path: '/tmp/mechro.sock' });

        client.on('connect', () => {
            client.write(keywords.join(' '));
        });

        client.on('data', (data) => {
            try {
                resolve(JSON.parse(data.toString()));
            } catch (e) {
                reject("Malformed JSON from Local Agent");
            } finally {
                client.end();
            }
        });

        client.on('error', (err) => {
            reject("C-Agent Offline: " + err.message);
        });

        setTimeout(() => {
            client.destroy();
            reject("C-Agent Timeout");
        }, 2000);
    });
}

/**
 * 3. AI Model Layer (Ollama & Anthropic)
 */
async function logInteraction(model, input, output, duration) {
    const logPath = path.join(__dirname, 'logs', 'ai_metrics.json');
    let logs = [];
    if (fs.existsSync(logPath)) {
        try {
            logs = JSON.parse(fs.readFileSync(logPath, 'utf8'));
        } catch (e) {
            logs = [];
        }
    }
    const entry = {
        timestamp: new Date().toISOString(),
        model,
        prompt: input.substring(0, 100) + (input.length > 100 ? '...' : ''),
        duration_ms: Math.round(duration),
        status: output.error ? 'error' : 'success'
    };
    logs.push(entry);
    fs.writeFileSync(logPath, JSON.stringify(logs, null, 2));
    console.log(`[AI LOG] ${model} | ${entry.duration_ms}ms | ${entry.status}`);
}

async function runOllama(prompt) {
    const start = performance.now();
    try {
        const response = await fetch('http://localhost:11434/api/generate', {
            method: 'POST',
            body: JSON.stringify({
                model: 'llama3.2:1b',
                prompt: `You are a McElroy McElroy equipment expert. Diagnose this issue: ${prompt}`,
                stream: false
            })
        });
        const data = await response.json();
        const duration = performance.now() - start;
        await logInteraction('ollama-llama3.2:1b', prompt, data, duration);
        return { response: data.response, duration };
    } catch (e) {
        const duration = performance.now() - start;
        const err = { error: e.message };
        await logInteraction('ollama-llama3.2:1b', prompt, err, duration);
        return { ...err, duration };
    }
}

async function runAnthropic(prompt) {
    const start = performance.now();
    const API_KEY = process.env.ANTHROPIC_API_KEY || "simulate";
    
    if (API_KEY === "simulate") {
        await new Promise(r => setTimeout(r, 800)); // Simulate network latency
        const data = { content: [{ text: "SIMULATED: Check hydraulic pressure at the main manifold. Possible PRV failure." }] };
        const duration = performance.now() - start;
        await logInteraction('anthropic-claude-3', prompt, data, duration);
        return { response: data.content[0].text, duration };
    }

    try {
        const response = await fetch('https://api.anthropic.com/v1/messages', {
            method: 'POST',
            headers: {
                'x-api-key': API_KEY,
                'anthropic-version': '2023-06-01',
                'content-type': 'application/json'
            },
            body: JSON.stringify({
                model: 'claude-3-haiku-20240307',
                max_tokens: 1024,
                messages: [{ role: 'user', content: prompt }],
                system: "You are a specialized diagnostic AI for McElroy pipe fusion machinery."
            })
        });
        const data = await response.json();
        const duration = performance.now() - start;
        await logInteraction('anthropic-claude-3-haiku', prompt, data, duration);
        return { response: data.content[0].text, duration };
    } catch (e) {
        const duration = performance.now() - start;
        const err = { error: e.message };
        await logInteraction('anthropic-claude-3-haiku', prompt, err, duration);
        return { ...err, duration };
    }
}

const PORT = 8080;
const DB_FILE = path.join(__dirname, 'data.json');
const API_KEY = process.env.ANTHROPIC_API_KEY || "simulate";

// Initialize local data
let db = { cases: [], kb: [], case_counter: 100 };
if (fs.existsSync(DB_FILE)) db = JSON.parse(fs.readFileSync(DB_FILE, 'utf8'));

const server = http.createServer((req, res) => {
    // 1. Static File Serving (HTML/JS/CSS)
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

    // 2. API Bridge
    res.setHeader('Access-Control-Allow-Origin', '*');
    res.setHeader('Access-Control-Allow-Headers', 'Content-Type');
    if (req.method === 'OPTIONS') return res.end();

    let body = '';
    req.on('data', c => body += c);
    req.on('end', async () => {
        const url = new URL(req.url, `http://localhost:${PORT}`);
        
        try {
            if (url.pathname === '/api/cases' && req.method === 'GET') {
                return res.end(JSON.stringify({ cases: db.cases }));
            }

            if (url.pathname === '/api/cases' && req.method === 'POST') {
                const c = { id: `MCE-${++db.case_counter}`, status: 'open', created_at: new Date(), ...JSON.parse(body) };
                db.cases.unshift(c);
                fs.writeFileSync(DB_FILE, JSON.stringify(db));
                return res.end(JSON.stringify({ case: c }));
            }

            if (url.pathname === '/api/diagnose') {
                const data = JSON.parse(body);
                const engine = data.engine || 'local-agent';
                
                // If case_id is provided, try to populate description from the stored cases
                if (data.case_id && !data.description) {
                    const foundCase = db.cases.find(c => c.id === data.case_id);
                    if (foundCase) data.description = foundCase.description;
                }
                
                console.log(`-> Phase 1: Python Perception (Input: "${data.description || ''}")`);
                const perception = await runPythonPerception(data.description || "");


                let diagnosis = { summary: "Engine selection failed." };
                let timing = 0;

                if (engine === 'ollama') {
                    console.log("-> Phase 2: Ollama (Local LLM) Reasoning...");
                    const result = await runOllama(data.description || "");
                    diagnosis = { summary: result.response || "Ollama failed." };
                    timing = result.duration;
                } else if (engine === 'anthropic') {
                    console.log("-> Phase 2: Anthropic (Cloud AI) Reasoning...");
                    const result = await runAnthropic(data.description || "");
                    diagnosis = { summary: result.response || "Anthropic failed." };
                    timing = result.duration;
                } else {
                    console.log("-> Phase 2: C++ Hardware Reasoning (Local Agent)...");
                    const start = performance.now();
                    try {
                        diagnosis = await queryAgent(perception.keywords);
                    } catch(e) {
                        console.warn(e);
                        diagnosis = { summary: "Local C-Agent offline. Hardware heuristics limited." };
                    }
                    timing = performance.now() - start;
                }

                return res.end(JSON.stringify({ 
                    diagnosis: { ...diagnosis, perception },
                    engine,
                    timing_ms: Math.round(timing)
                }));
            }

            if (url.pathname === '/api/metrics/ai') {
                const logPath = path.join(__dirname, 'logs', 'ai_metrics.json');
                const logs = fs.existsSync(logPath) ? fs.readFileSync(logPath, 'utf8') : '[]';
                return res.end(logs);
            }

            if (url.pathname === '/api/dashboard') {
                return res.end(JSON.stringify({ 
                    open_cases: db.cases.filter(c => c.status !== 'resolved').length,
                    resolved_today: db.cases.filter(c => c.status === 'resolved').length,
                    downtime_prevented_usd: 1200000 
                }));
            }
        } catch (e) { 
            console.error("API Error:", e);
            res.end(JSON.stringify({ error: e.message })); 
        }
    });
});

server.listen(PORT, () => console.log(`✓ Mechro Polyglot Server: http://localhost:${PORT}`));
