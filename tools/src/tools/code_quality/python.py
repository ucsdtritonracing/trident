#!/usr/bin/env python3
"""Python formatting/lint: ruff format and check"""

from tools.code_quality.common import run


def format_python(check: bool) -> bool:
    if check:
        print("Checking Python formatting...")
        return run(["ruff", "format", "--check", "--diff", "--config", "ruff.toml", "."]) == 0
    else:
        print("Formatting Python files...")
        return run(["ruff", "format", "--config", "ruff.toml", "."]) == 0


def lint_python(check: bool) -> bool:
    if check:
        print("Checking Python lint...")
        return run(["ruff", "check", "--config", "ruff.toml", "."]) == 0
    else:
        print("Applying safe Python lint fixes...")
        return run(["ruff", "check", "--fix", "--config", "ruff.toml", "."]) == 0
