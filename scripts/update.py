from pathlib import Path as p
import subprocess as sb
import json
import tempfile
import time
import itertools
import shutil
import sys

PROJECT_ROOT = p(__file__).parent.parent
mode = "ask"

for arg in sys.argv:
    if arg == "--all" or arg == "-a":
        mode = "all"
    elif arg == "--skip" or arg == "--skip-all" or arg == "-s":
        mode = "deny"

def update_file(target: p, source: p):
    global mode

    if source.is_file():
        target.parent.mkdir(parents=True, exist_ok=True)

        if target.exists():
            if mode == "ask":
                rewrite = input(
                    f"The file '{source.name}' already exists. "
                    "Overwrite? (Y/n/a/s): "
                ).strip().lower()

                if rewrite == "y":
                    shutil.copy2(source, target)

                elif rewrite == "n":
                    return

                elif rewrite == "a":
                    mode = "all"
                    shutil.copy2(source, target)

                elif rewrite == "s":
                    mode = "deny"
                    return

                else:
                    print("Invalid answer. Ignoring this file")
                    return

            elif mode == "all":
                shutil.copy2(source, target)

            elif mode == "deny":
                return

        else:
            shutil.copy2(source, target)

    elif source.is_dir():
        for file in source.iterdir():
            update_file(target / file.name, file)


with open(PROJECT_ROOT / "config" / "nq-ui.json", "r") as f:
    config = json.load(f)

print("\033[33mNQ-UI\033[0m Framework Updater")
print(f"Current manifest version: \033[34m{config["version"]}\033[0m\n")

with tempfile.TemporaryDirectory() as tmp:
    repo = p(tmp) / "NQ-UI"

    print("[\033[34mINFO\033[0m]: Fetching latest version...")
    process = sb.Popen(
        ["git", "clone", "-b", config["branch"], "--depth", "1", config["repository"], str(repo)],
        stdout=sb.DEVNULL,
        stderr=sb.DEVNULL
    )

    spinner = itertools.cycle(["|", "/", "-", "\\"])

    while process.poll() is None:
        print(f"\r\033[36m{next(spinner)}\033[0m Downloading Repository...", end="", flush=True)
        time.sleep(0.1)

    print("\r", end="")

    if process.returncode == 0:
        print("[\033[32mSUCCESS\033[0m]: Download done!")
    else:
        print("[\033[31mERROR\033[0m]: Download failed!")

    for dir in config["framework_directories"]:
        source_dir = repo / dir
        target_dir = PROJECT_ROOT / dir

        if not source_dir.is_dir():
            print(f"[\033[33mWARNING\033[0m]: {dir} not found.")
            continue

        print(f"[\033[34mINFO\033[0m]: Installing files from: {dir}...")

        for file in source_dir.iterdir():
            target_file = target_dir / file.name

            update_file(target_file, file)