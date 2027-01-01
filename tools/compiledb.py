import atexit
import json
import os
import re

from SCons.Script import COMMAND_LINE_TARGETS

Import("env")

env.Replace(COMPILATIONDB_INCLUDE_TOOLCHAIN=True)
env.Replace(COMPILATIONDB_PATH=os.path.join("$BUILD_DIR", "compile_commands.json"))

UNUSED_INCLUDE = re.compile(r"\s-I\S*(?:toolchain-riscv32-esp|/picolibc/)\S*")
TOOLCHAIN_INCLUDE = re.compile(r"\s-I(\S*/toolchain-xtensa-esp-elf[^/\s]*/\S*)")


def fix_toolchain_includes(path: str) -> None:
    if not os.path.exists(path):
        return
    with open(path, encoding="utf-8") as f:
        db = json.load(f)
    for entry in db:
        command = UNUSED_INCLUDE.sub("", entry["command"])
        entry["command"] = TOOLCHAIN_INCLUDE.sub(r" -isystem \1", command)
    with open(path, "w", encoding="utf-8") as f:
        json.dump(db, f, indent=2)


if "compiledb" in COMMAND_LINE_TARGETS:
    atexit.register(fix_toolchain_includes, env.subst("$COMPILATIONDB_PATH"))
