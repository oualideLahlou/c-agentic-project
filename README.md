# C Agentic Project — Task Manager (CLI & Web)

A dual-interface Task Manager project built in **C** for the command line and paired with a lightweight **Web Version** (`HTML`, `CSS`, `JavaScript`).

## Project Structure

- `task_manager.c` — Core C implementation for managing tasks via CLI with file persistence.
- `tasks.txt` — Local storage file used by the C program to save and load tasks.
- `web_version/` — Browser-based task manager interface (`index.html`, `style.css`, `app.js`) using `localStorage` and task filtering.
- `.github/` — Copilot workspace instructions and project conventions.

## Getting Started

### 1. Run the C Version
Compile and run the C source file using GCC:

```bash
gcc task_manager.c -o task_manager
./task_manager
