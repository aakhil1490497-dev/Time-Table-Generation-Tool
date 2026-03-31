import argparse
import json
from pathlib import Path

from input_handler import build_modify_request, create_input_interactively, load_json
from output_formatter import export_csv, print_timetable
from runner import run_backend


def parse_args():
    parser = argparse.ArgumentParser()
    parser.add_argument("--backend", required=True)
    parser.add_argument("--input")
    parser.add_argument("--create")
    parser.add_argument("--csv")
    parser.add_argument("--output", default="output.json")
    parser.add_argument("--modify")
    parser.add_argument("--section")
    parser.add_argument("--from-day", type=int)
    parser.add_argument("--from-slot", type=int)
    parser.add_argument("--to-day", type=int)
    parser.add_argument("--to-slot", type=int)
    return parser.parse_args()


def main():
    args = parse_args()

    if args.modify:
        required = [args.section, args.from_day, args.from_slot, args.to_day, args.to_slot]
        if any(value is None for value in required):
            raise SystemExit("Modification requires --section, --from-day, --from-slot, --to-day, and --to-slot.")
        payload = build_modify_request(
            args.modify, args.section, args.from_day, args.from_slot, args.to_day, args.to_slot
        )
    elif args.create:
        payload = create_input_interactively(args.create)
    elif args.input:
        payload = load_json(args.input)
    else:
        raise SystemExit("Provide either --input, --create, or --modify.")

    result = run_backend(args.backend, payload, input_path="input.json", output_path=args.output)
    print_timetable(result)

    if args.csv:
        export_csv(result, args.csv)
        print(f"\nCSV exported to {args.csv}")

    if args.output:
        Path(args.output).write_text(json.dumps(result, indent=2), encoding="utf-8")


if __name__ == "__main__":
    main()
