import json
import subprocess
from pathlib import Path


def run_backend(backend_path: str, input_payload: dict, input_path: str = "input.json", output_path: str = "output.json"):
    Path(input_path).write_text(json.dumps(input_payload, indent=2), encoding="utf-8")
    completed = subprocess.run(
        [backend_path, input_path, output_path],
        capture_output=True,
        text=True,
        check=False,
    )
    if completed.stdout:
        print(completed.stdout.strip())
    if completed.stderr:
        print(completed.stderr.strip())

    if not Path(output_path).exists():
        raise RuntimeError("Backend did not produce an output JSON file.")
    output = json.loads(Path(output_path).read_text(encoding="utf-8"))
    if completed.returncode != 0 and output.get("success") is not False:
        raise RuntimeError("Backend failed without structured error output.")
    return output
