
# Calendar Management System (INET 3101 Capstone)

## Problem Statement
I built a simple command‑line calendar app in C to manage events (meetings, appointments, reminders). It supports creating, listing, finding, deleting, and sharing events. Data is persisted with a **gdbm** key/value database so I can do full CRUD reliably and keep a stable record format.

## Design & Architecture
- **Language / Build**: C99 with a small Makefile.
- **Data model** (`src/event.h`):
  - `Event` (UUID `id`, `start`/`end` as epoch seconds, `title`, `location`, `tags`, `notes`).
  - Helper functions: parse/format datetimes (`YYYY-MM-DD HH:MM`), serialize/deserialize an `Event` to a single line of text, conflict detection.
- **Storage** (`src/store.*`):
  - Database: **gdbm** file (`events.db`).
  - Primary key: `e:<EVENT_ID>` → serialized `Event`.
  - Secondary index by day: `d:<YYYYMMDD>:<EVENT_ID>` → empty value, for fast day listings.
  - Basic CRUD wrappers: `store_put_event`, `store_get_event`, `store_del_event`, `store_list_by_day`.
- **CLI** (`src/cli.*` / `src/main.c`):
  - Subcommands: `add`, `list`, `find`, `delete`, `export`, `share`, `recv`.
  - Examples:
    - `./cal add --title "Team Sync" --start "2025-10-21 10:00" --end "2025-10-21 10:30" --location Zoom --tags work`
    - `./cal list --day 2025-10-21`
    - `./cal find --text "Doctor"`
    - `./cal delete --id <UUID>`
    - `./cal export --day 2025-10-21 --out day.json`
- **Networking** (`src/net.*`):
  - Minimal TCP line protocol to share one event.
  - Sender: `share --to HOST:PORT --id <EVENT_ID>` reads the event from DB and sends a single serialized line.
  - Receiver: `recv --port 9090` listens, accepts 1 connection, saves the event if valid.

### Conflict detection
Two events conflict if time intervals `[start, end)` overlap. When adding, the CLI checks day index results for the day of the new event and warns if any overlap exists.

## Pros & Cons of My Solution
**Pros**
- Clear mapping to rubric: real CRUD with **gdbm**; readable code; small, testable features.
- Day index keys keep listing by date fast without scanning all events.
- Simple networking demo shows sharing/subscribing in a few lines.

**Cons / Limits**
- Time zone/DST: parses without zone conversion (assumes local time). For simplicity, I document that limitation.
- Networking is plaintext and unauthenticated; good enough for a capstone demo.
- Indexes are minimal; not optimized for huge data.

## Build & Run
### Dependencies
- **macOS**: `brew install gdbm`
- **Ubuntu/Debian**: `sudo apt-get install libgdbm-dev`
- **Windows**: Use WSL with Ubuntu and install `libgdbm-dev` as above.

### Compile
```bash
make            # builds ./cal
make clean
```

### Quick Start
```bash
# Add two events (local time; 24h format)
./cal add --title "Team Sync" --start "2025-10-21 10:00" --end "2025-10-21 10:30" --location "Zoom" --tags "work"
./cal add --title "Doctor Visit" --start "2025-10-21 10:15" --end "2025-10-21 10:45" --location "Clinic" --tags "health"

# List the day (shows a conflict warning during add)
./cal list --day 2025-10-21

# Export day to JSON
./cal export --day 2025-10-21 --out day.json

# Find by text
./cal find --text Doctor

# Share an event to another terminal
./cal recv --port 9090                 # Terminal A
./cal share --to 127.0.0.1:9090 --id <EVENT_ID>   # Terminal B
```

## Demo Video Script (3–5 min)
1) `add` “Team Sync” then `add` “Doctor Visit” (see conflict message).  
2) `list --day 2025-10-21` shows both events.  
3) `export --day 2025-10-21 --out day.json` and open the file.  
4) `recv --port 9090` (A) and `share --to 127.0.0.1:9090 --id <id>` (B); A prints “received + saved”.  
5) `list --day 2025-10-21` again shows the shared event if it was a different day originally.

## Repo Layout
```
calendar_capstone/
  src/
    main.c
    cli.h cli.c
    event.h event.c
    store.h store.c
    net.h net.c
  Makefile
  README.md
  .gitignore
```

---

**Note:** If gdbm isn’t available on your grader’s machine, you can still compile the code by installing `libgdbm-dev`. My repo README explains this and links install commands.
