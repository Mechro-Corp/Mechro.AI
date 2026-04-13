# # Mechro x McElroy
## Node.js Bridge + C++ Diagnostic Agent

This project is a hybrid diagnostic platform for McElroy equipment.

# # Mechro x McElroy
## Node.js Bridge + C++ Diagnostic Agent

This project is a hybrid diagnostic platform for McElroy equipment.

- **Frontend**: HTML/JS dashboard and chat agent.
- **Backend (Bridge)**: Node.js server (`bridge.js`) that manages data and orchestration.
- **Core (Agent)**: C++ CLI agent (`mechro_agent`) that performs AI diagnostic reasoning.

### Getting Started

1. **Build the Agent**:
   ```bash
   cd mechro-clang
   gcc -O2 agent.c -o mechro_agent
   ```

2. **Start the System**:
   ```bash
   node server.js
   ```

3. **Open**: `index.html` in your browser.
# Mechro.AI
