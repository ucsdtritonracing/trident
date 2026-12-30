#!/usr/bin/env python3
"""Python formatting/lint: ruff format and check"""

from pathlib import Path

from tools.linter.lint_common import find_files, run, run_batched, select_files

PY_EXCLUDE_DIRS = {
    "build",
    ".git",
    ".venv",
    "venv",
    "node_modules",
    "dist",
    "site-packages",
    ".pixi",
    "odyssey/src/odyssey/protocol",
}


def _format_check(py_files: list[str]) -> bool:
    if not py_files:
        return True
    print("Checking Python formatting...")
    return run_batched(["ruff", "format", "--check", "--diff", "--config", "ruff.toml"], py_files)


def python_format_check(paths: list[str] | None = None) -> bool:
    """Check ruff format only, on the given files or on every Python file if paths is None."""
    if paths is None:
        files: list[Path] = find_files({".py"}, PY_EXCLUDE_DIRS)
    else:
        files = select_files(paths, {".py"}, PY_EXCLUDE_DIRS)
    return _format_check(list(map(str, files)))


def python_check() -> bool:
    py_files = list(map(str, find_files({".py"}, PY_EXCLUDE_DIRS)))
    if not py_files:
        return True

    ok = _format_check(py_files)

    print("Checking Python lint...")
    lint_cmd = ["ruff", "check", "--config", "ruff.toml"]
    if not run_batched(lint_cmd, py_files):
        ok = False

    return ok


def python_fix() -> None:
    py_files = list(map(str, find_files({".py"}, PY_EXCLUDE_DIRS)))
    if not py_files:
        return

    print("Formatting Python files...")
    run(["ruff", "format", "--config", "ruff.toml", *py_files])

    print("Applying safe Python lint fixes...")
    run(["ruff", "check", "--fix", "--config", "ruff.toml", *py_files])
