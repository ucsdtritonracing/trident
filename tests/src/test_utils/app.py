import sys
import subprocess
from pathlib import Path

APPS = ["front", "rear"]

REPO_ROOT = Path(__file__).resolve().parents[3]
HOST_APP_DIR = REPO_ROOT / "build" / "host" / "embedded" / "app"
EXE_SUFFIX = ".exe" if sys.platform == "win32" else ""


def run_app(app_name: str,
            *args: str,
            expected_code: int | None = 0,
            timeout: float = 10) -> subprocess.CompletedProcess[str]:
    """Run a host app until it exits. Pass expected_code=None to skip the exit code check."""
    result = subprocess.run(
        [str(_get_executable_path(app_name)), *args],
        capture_output=True,
        text=True,
        timeout=timeout,
    )
    if expected_code is not None and result.returncode != expected_code:
        raise AssertionError(
            f"{app_name} exited with {result.returncode}, expected {expected_code}\n"
            f"stdout:\n{result.stdout}\nstderr:\n{result.stderr}"
        )
    return result


def _get_executable_path(app_name: str) -> Path:
    path = HOST_APP_DIR / app_name / f"{app_name}{EXE_SUFFIX}"
    if not path.exists():
        raise FileNotFoundError(f"{path} not found. Try running `just build host` first.")
    return path