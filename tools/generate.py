import os
import shutil
import subprocess
from pathlib import Path

from platformio.project.helpers import compute_project_checksum

Import("env")

PROJECT_DIR = Path(env.subst("$PROJECT_DIR"))
GEN_DIR = PROJECT_DIR / "tools" / "generate"
OUT_DIR = PROJECT_DIR / "src" / "generated"


def find_python() -> str:
    for d in os.environ.get("PATH", "").split(os.pathsep):
        python = shutil.which("python3", path=d)
        if python:
            return python

    raise RuntimeError("no python3 found on PATH")


def any_stale(outputs: list[Path], inputs: list[Path]) -> bool:
    if not all(o.exists() for o in outputs):
        return True
    newest_input = max(i.stat().st_mtime for i in inputs)
    return any(o.stat().st_mtime < newest_input for o in outputs)


def run(script: Path, *args: str) -> None:
    print(f"Generating: {script.name} {' '.join(args)}")
    try:
        subprocess.run([find_python(), str(script), *args], cwd=PROJECT_DIR, check=True)
    except (OSError, subprocess.CalledProcessError) as e:
        print(f"Error: {script.name} failed: {e}")
        env.Exit(1)

    # platformio wipes the build dir when the source file list differs from the one in
    # project.checksum, computed before this script ran. A newly generated file would
    # make the next run (or compiledb.py's `-t compiledb`) wipe it, so record the new list.
    config = env.GetProjectConfig()
    checksum_file = Path(config.get("platformio", "build_dir")) / "project.checksum"
    checksum_file.write_text(compute_project_checksum(config))


OUT_DIR.mkdir(parents=True, exist_ok=True)

markov_order = env.GetProjectOption("custom_markov_order", "1")
markov_script = GEN_DIR / "markov.py"
if any_stale(
    [OUT_DIR / "markov.cpp"],
    [
        PROJECT_DIR / "data" / "corpus.txt",
        markov_script,
        PROJECT_DIR / "platformio.ini",
    ],
):
    run(markov_script, "--order", markov_order)

bitmaps_script = GEN_DIR / "bitmaps.py"
bitmaps = sorted((PROJECT_DIR / "data" / "bitmaps").iterdir())
if any_stale(
    [OUT_DIR / "bitmaps" / f"{b.stem}.cpp" for b in bitmaps],
    [*bitmaps, bitmaps_script],
):
    run(bitmaps_script)
