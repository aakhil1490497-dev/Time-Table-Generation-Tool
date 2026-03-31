import json
from pathlib import Path


def _prompt_int(message: str) -> int:
    return int(input(message).strip())


def _prompt_availability(days_count: int, slots_count: int):
    raw = input(
        "Availability as day:slot pairs separated by commas (blank = all slots), example 0:0,0:1,1:2: "
    ).strip()
    if not raw:
        return [{"day": day, "slot": slot} for day in range(days_count) for slot in range(slots_count)]

    availability = []
    for token in raw.split(","):
        day_str, slot_str = token.strip().split(":")
        availability.append({"day": int(day_str), "slot": int(slot_str)})
    return availability


def create_input_interactively(output_path: str):
    days_count = _prompt_int("Number of working days: ")
    slots_count = _prompt_int("Slots per day: ")
    working_days = [input(f"Day {index} label: ").strip() for index in range(days_count)]
    time_slots = [input(f"Slot {index} label: ").strip() for index in range(slots_count)]

    classrooms = []
    for index in range(_prompt_int("Number of classrooms: ")):
        classrooms.append(
            {
                "id": input(f"Classroom {index} id: ").strip(),
                "type": input(f"Classroom {index} type (normal/lab): ").strip().lower(),
            }
        )

    teachers = []
    for index in range(_prompt_int("Number of teachers: ")):
        name = input(f"Teacher {index} name: ").strip()
        teachers.append({"name": name, "availability": _prompt_availability(days_count, slots_count)})

    sections = []
    for section_index in range(_prompt_int("Number of sections: ")):
        section_name = input(f"Section {section_index} name: ").strip()
        subjects = []
        for subject_index in range(_prompt_int(f"Number of subjects in section {section_name}: ")):
            subject_type = input(f"Subject {subject_index} type (Lecture/Lab): ").strip().title()
            subjects.append(
                {
                    "name": input(f"Subject {subject_index} name: ").strip(),
                    "weekly_frequency": _prompt_int("Weekly frequency: "),
                    "type": subject_type,
                    "teacher": input("Assigned teacher: ").strip(),
                    "duration": 2 if subject_type == "Lab" else 1,
                    "priority": 10 if subject_type == "Lab" else 1,
                }
            )
        sections.append({"name": section_name, "subjects": subjects})

    payload = {
        "action": "generate",
        "working_days": working_days,
        "time_slots": time_slots,
        "classrooms": classrooms,
        "teachers": teachers,
        "sections": sections,
        "preferences": {"alternatives": 2},
    }
    Path(output_path).write_text(json.dumps(payload, indent=2), encoding="utf-8")
    return payload


def load_json(path: str):
    return json.loads(Path(path).read_text(encoding="utf-8"))


def build_modify_request(base_output_path: str, section: str, from_day: int, from_slot: int, to_day: int, to_slot: int):
    base = load_json(base_output_path)
    return {
        "action": "modify",
        "working_days": base["working_days"],
        "time_slots": base["time_slots"],
        "classrooms": base.get("classrooms", []),
        "teachers": base.get("teachers", []),
        "sections": base.get("sections", []),
        "preferences": {"alternatives": 1},
        "current_timetable": base.get("current_timetable", []),
        "request": {
            "section": section,
            "from": {"day": from_day, "slot": from_slot},
            "to": {"day": to_day, "slot": to_slot},
        },
    }
