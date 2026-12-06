#!/usr/bin/env python3
"""Check or fix formatting/lint for C++ and/or Python code.

Usage:
    python3 tools/lint.py check [all|cpp|python] [--format-only [--files FILE ...]]
    python3 tools/lint.py fix   [all|cpp|python]

"check" runs clang-format --dry-run, clang-tidy, and ruff format/check
checks, and exits non-zero if any of them fail.

--format-only limits "check" to the formatters (clang-format --dry-run and
ruff format --check), which is fast enough for the pre-commit hook. Adding
--files checks only those files, after dropping the ones the full check
would skip (wrong extension or an excluded directory).

"fix" runs clang-format -i and ruff format/check --fix to apply changes
in place.

This is just a dispatcher: the actual cpp/python implementations live in
tools/lint_cpp.py and tools/lint_python.py so changes to one don't risk
touching the other.
"""

import argparse
import sys

from tools.linter.cmake_target import run_cmake
from tools.linter.lint_cpp import cpp_check, cpp_fix, cpp_format_check
from tools.linter.lint_python import python_check, python_fix, python_format_check


def _check(target: str) -> bool:
    ok = True
    if target in ("all", "cpp"):
        # cmake needs to be configured before clang-tidy can read compile_commands.json
        run_cmake("configure", "all")
        ok &= cpp_check()
    if target in ("all", "python"):
        ok &= python_check()
    return ok


def _format_check(target: str, files: list[str] | None) -> bool:
    ok = True
    if target in ("all", "cpp"):
        ok &= cpp_format_check(files)
    if target in ("all", "python"):
        ok &= python_format_check(files)
    return ok


def _fix(target: str) -> None:
    if target in ("all", "cpp"):
        cpp_fix()
    if target in ("all", "python"):
        python_fix()


def main() -> None:
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("mode", choices=["check", "fix"])
    parser.add_argument("target", nargs="?", default="all", choices=["all", "cpp", "python"])
    parser.add_argument(
        "--format-only",
        action="store_true",
        help="check: run only the formatters, not clang-tidy or ruff lint",
    )
    parser.add_argument(
        "--files",
        nargs="*",
        default=None,
        help="check --format-only: check these files instead of every file in the repo",
    )
    args = parser.parse_args()

    if args.format_only and args.mode != "check":
        parser.error("--format-only only works with check")
    if args.files is not None and not args.format_only:
        parser.error("--files only works with check --format-only")

    if args.mode == "fix":
        _fix(args.target)
        return
    if args.format_only:
        sys.exit(0 if _format_check(args.target, args.files) else 1)

    sys.exit(0 if _check(args.target) else 1)


if __name__ == "__main__":
    main()
