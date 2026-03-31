# Advanced College Timetable Generator

Modular timetable generation system with:

- C++ backend for CSP-based scheduling and minimal-change rescheduling
- Python frontend for console I/O, subprocess execution, JSON exchange, CSV export
- Optional PyQt editor scaffold for interactive move requests

## Structure

- `backend/src/main.cpp`: executable entrypoint
- `backend/src/scheduler.cpp`: backtracking scheduler with greedy heuristics
- `backend/src/conflict_detector.cpp`: adjacency-list conflict graph builder
- `backend/src/resolver.cpp`: conflict resolution helpers
- `backend/src/rescheduler.cpp`: localized minimal-change rescheduling
- `frontend/input_handler.py`: interactive or file-based request builder
- `frontend/runner.py`: backend process runner
- `frontend/output_formatter.py`: console table and CSV exporter
- `frontend/main.py`: CLI frontend entrypoint
- `frontend/pyqt_editor.py`: optional PyQt timetable editor scaffold

## Build

```bash
make
```

## Run generation

```bash
python3 frontend/main.py --input examples/sample_input.json --backend backend/bin/timetable_backend
```

## Interactive console input

```bash
python3 frontend/main.py --create examples/input.json --backend backend/bin/timetable_backend
```

## CSV export

```bash
python3 frontend/main.py --input examples/sample_input.json --backend backend/bin/timetable_backend --csv examples/output.csv
```

## Modify an existing timetable

```bash
python3 frontend/main.py \
  --backend backend/bin/timetable_backend \
  --modify output.json \
  --section A \
  --from-day 0 --from-slot 0 \
  --to-day 2 --to-slot 2

  python3 frontend/main.py --backend backend/bin/timetable_backend --modify output.json --section A --from-day 0 --from-slot 0 --to-day 2 --to-slot 2
```
## JSON contract

Input for generation:

```json
{
  "action": "generate",
  "working_days": ["Mon", "Tue", "Wed", "Thu", "Fri"],
  "time_slots": ["09:00-09:55", "10:00-10:55", "11:00-11:55", "12:00-12:55"],
  "classrooms": [
    { "id": "R101", "type": "normal" },
    { "id": "Lab1", "type": "lab" }
  ],
  "teachers": [
    {
      "name": "Alice",
      "availability": [{"day": 0, "slot": 0}]
    }
  ],
  "sections": [
    {
      "name": "A",
      "subjects": [
        { "name": "Math", "weekly_frequency": 3, "type": "Lecture", "teacher": "Alice" }
      ]
    }
  ],
  "preferences": { "alternatives": 2 }
}
```

Input for modification:

```json
{
  "action": "modify",
  "working_days": ["Mon", "Tue"],
  "time_slots": ["09:00-09:55", "10:00-10:55"],
  "classrooms": [],
  "teachers": [],
  "sections": [],
  "preferences": { "alternatives": 1 },
  "current_timetable": [],
  "request": {
    "section": "A",
    "from": { "day": 0, "slot": 0 },
    "to": { "day": 1, "slot": 0 }
  }
}
```

The frontend writes JSON to disk, runs the backend, then reads and formats `output.json`.
