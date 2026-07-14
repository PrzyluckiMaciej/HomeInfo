Import("env")

import subprocess
import sys


def update_compiledb(source, target, env):
    project_dir = env.subst("$PROJECT_DIR")
    print("Updating compile_commands.json for clangd...")
    subprocess.run(
        [sys.executable, "-m", "platformio", "run", "-t", "compiledb"],
        cwd=project_dir,
        check=False,
    )


env.AddPostAction(
    "$BUILD_DIR/${PROGNAME}.bin",
    env.Action(update_compiledb, "Updating compile_commands.json"),
)
