"""Pass the firmware version from git (tag, or tag plus commit) to the compiler."""
import subprocess

Import("env")  # noqa: F821 - provided by PlatformIO

try:
    version = subprocess.check_output(
        ["git", "describe", "--tags", "--always", "--dirty"], text=True, cwd=env["PROJECT_DIR"]  # noqa: F821
    ).strip()
except (OSError, subprocess.CalledProcessError):
    version = "unknown"

env.Append(CPPDEFINES=[("FW_VERSION", env.StringifyMacro(version))])  # noqa: F821
