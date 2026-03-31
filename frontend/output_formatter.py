import csv
from collections import defaultdict


def _grid_for_section(assignments: list[dict], days: list[str], slots: list[str]) -> list[list[str]]:
    grid = [["" for _ in slots] for _ in days]
    for item in assignments:
        label = f"{item['subject']} ({item['teacher']}, {item['classroom']})"
        grid[item["day"]][item["start_slot"]] = label
        if item["duration"] == 2:
            grid[item["day"]][item["start_slot"] + 1] = f"{label} [LAB-CONT]"
    return grid


def print_timetable(output: dict):
    if not output.get("success"):
        print(output.get("message", "Operation failed."))
        return

    days = output["working_days"]
    slots = output["time_slots"]
    alternatives = output.get("alternatives")
    timetable = alternatives[0] if alternatives else output.get("current_timetable", [])
    sections = defaultdict(list)
    for item in timetable:
        sections[item["section"]].append(item)

    print(output.get("message", ""))
    print(f"Runtime: {output.get('runtime_ms', 0)} ms | Explored states: {output.get('explored_states', 0)}")
    if "total_changes_count" in output:
        print(f"Total changed slots: {output['total_changes_count']}")

    for section, assignments in sorted(sections.items()):
        print(f"\nSection {section}")
        grid = _grid_for_section(assignments, days, slots)
        widths = [max(len("Day/Slot"), max(len(day) for day in days))]
        for slot_index, slot in enumerate(slots):
            widths.append(
                max(
                    len(slot),
                    max(len(grid[day_index][slot_index] or "-") for day_index in range(len(days))),
                )
            )
        header = ["Day/Slot"] + slots
        print(" | ".join(value.ljust(widths[index]) for index, value in enumerate(header)))
        print("-" * (sum(widths) + 3 * (len(widths) - 1)))
        for day_index, day_name in enumerate(days):
            row = [day_name] + [cell or "-" for cell in grid[day_index]]
            print(" | ".join(value.ljust(widths[index]) for index, value in enumerate(row)))

    if output.get("changes"):
        print("\nChanges")
        for change in output["changes"]:
            print(f"{change['section']} {change['subject']}: {change['old']} -> {change['new']}")


def export_csv(output: dict, path: str):
    days = output["working_days"]
    slots = output["time_slots"]
    alternatives = output.get("alternatives")
    timetable = alternatives[0] if alternatives else output.get("current_timetable", [])
    sections = defaultdict(list)
    for item in timetable:
        sections[item["section"]].append(item)

    with open(path, "w", newline="", encoding="utf-8") as handle:
        writer = csv.writer(handle)
        for section, assignments in sorted(sections.items()):
            writer.writerow([f"Section {section}"])
            writer.writerow(["Day/Slot"] + slots)
            grid = _grid_for_section(assignments, days, slots)
            for day_index, day_name in enumerate(days):
                writer.writerow([day_name] + [cell or "-" for cell in grid[day_index]])
            writer.writerow([])
