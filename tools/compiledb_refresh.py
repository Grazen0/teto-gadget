import os

from SCons.Script import COMMAND_LINE_TARGETS

Import("env")

PROGRAM = "$BUILD_DIR/${PROGNAME}${PROGSUFFIX}"

# refresh compile_commands.json whenever
if "compiledb" not in COMMAND_LINE_TARGETS:
    env.AddPostAction(
        PROGRAM,
        env.VerboseAction(
            '"$PYTHONEXE" -m platformio run -s --disable-auto-clean -d "$PROJECT_DIR"'
            " -e $PIOENV -t compiledb",
            "Updating compile_commands.json",
        ),
    )
    # missing  while the firmware is up to date
    if not os.path.exists(env.subst("$COMPILATIONDB_PATH")):
        env.AlwaysBuild(PROGRAM)
