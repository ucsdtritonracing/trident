#!/usr/bin/env python3
"""C++ formatting/lint: clang-format + clang-tidy (host and stm32 targets).

File discovery has one source of truth: find_files(), the same filesystem
walk clang-format uses. The compile databases are only consulted to
figure out (a) which target(s) a given file was compiled for, and (b)
what flags to hand clang-tidy for that file - clang-tidy has to know a
file's real compiler flags to parse it correctly, so it can only ever
run on files that have an entry in *some* compile database. Any
translation-unit file find_files() sees but neither database knows about
is reported explicitly (UNTRACKED_WARN_EXTENSIONS below) rather than
silently skipped.
"""

import json
from pathlib import Path

from tools.core import COMPILE_COMMANDS_HOST_PATH, COMPILE_COMMANDS_STM32_PATH, REPO_ROOT
from tools.linter.clang_tidy_args import host_args, stm32_args
from tools.linter.lint_common import find_files, run_batched, run_parallel, select_files

CPP_EXTENSIONS = {".cpp", ".cc", ".cxx", ".c", ".h", ".hpp"}
CPP_EXCLUDE_DIRS = {
    "build",
    ".git",
    ".venv",
    "venv",
    "node_modules",
    "dist",
    "site-packages",
    "cubemx",
    ".pixi",
}

# Headers never appear as their own entry in compile_commands.json (nothing
# compiles a header directly - it only gets tidied indirectly via a TU that
# includes it). So only warn about *these* extensions being absent from
# both compile databases; a .h/.hpp not being in either database is normal,
# not a gap.
UNTRACKED_WARN_EXTENSIONS = {".cpp", ".cc", ".cxx", ".c"}


def _db_files(compile_commands_path: Path) -> set[Path]:
    """Repo-relative source files a compile_commands.json actually covers.

    Reads and filters the compile database directly.
    """
    bare_names = {d for d in CPP_EXCLUDE_DIRS if "/" not in d}
    anchored_parts = [tuple(d.split("/")) for d in CPP_EXCLUDE_DIRS if "/" in d]

    with compile_commands_path.resolve().open() as handle:
        entries = json.load(handle)

    files: set[Path] = set()
    for entry in entries:
        file_value = entry.get("file")
        if not file_value:
            continue
        file_path = Path(file_value).resolve()
        try:
            rel_path = file_path.relative_to(REPO_ROOT)
        except ValueError:
            continue
        dir_parts = rel_path.parts[:-1]
        if any(name in dir_parts for name in bare_names):
            continue
        if any(rel_path.parts[: len(prefix)] == prefix for prefix in anchored_parts):
            continue
        if file_path.suffix not in CPP_EXTENSIONS:
            continue
        files.add(rel_path)
    return files


def _warn_untracked(all_files: set[Path], known: set[Path]) -> None:
    """Flag translation-unit files that exist in the tree but aren't in
    either compile database, so they're not silently skipped by clang-tidy.
    """
    untracked = sorted(
        f for f in all_files if f.suffix in UNTRACKED_WARN_EXTENSIONS and f not in known
    )
    if not untracked:
        return
    print(
        "warning: the following files are not part of the host or stm32 "
        "CMake targets and were NOT clang-tidy'd (add them to CMakeLists.txt "
        "if that's not intentional):"
    )
    for f in untracked:
        print(f"  {f}")


def _format_check(cpp_files: list[Path]) -> bool:
    if not cpp_files:
        return True
    print("Checking C++ formatting...")
    return run_batched(
        ["clang-format", "--style=file", "--dry-run", "--Werror"], list(map(str, cpp_files))
    )


def cpp_format_check(paths: list[str] | None = None) -> bool:
    """Check clang-format only, on the given files or on every C++ file if paths is None."""
    if paths is None:
        return _format_check(find_files(CPP_EXTENSIONS, CPP_EXCLUDE_DIRS))
    return _format_check(select_files(paths, CPP_EXTENSIONS, CPP_EXCLUDE_DIRS))


def cpp_check() -> bool:
    # find_files() is the single source of truth for "every C++ file that
    # exists" - used for clang-format directly, and as the universe we
    # cross-check the compile databases against for clang-tidy coverage.
    cpp_files = find_files(CPP_EXTENSIONS, CPP_EXCLUDE_DIRS)
    ok = _format_check(cpp_files)

    all_rel_files = {p.relative_to(REPO_ROOT) for p in cpp_files}
    host_files = _db_files(COMPILE_COMMANDS_HOST_PATH)
    stm32_files = _db_files(COMPILE_COMMANDS_STM32_PATH)
    _warn_untracked(all_rel_files, host_files | stm32_files)

    # Host and STM32 files go into one pool so neither database waits on the other. The source file
    # comes before the extra args so it shows up in the truncated command preview.
    host_extra_args = host_args()
    stm32_extra_args = stm32_args()
    tidy_cmds = [
        ["clang-tidy", "-p", "build/host", str(f), *host_extra_args] for f in sorted(host_files)
    ] + [
        ["clang-tidy", "-p", "build/stm32", str(f), *stm32_extra_args] for f in sorted(stm32_files)
    ]
    print(f"Linting {len(tidy_cmds)} files with the host and STM32 compile databases...")
    if not run_parallel(tidy_cmds):
        ok = False

    return ok


def cpp_fix() -> None:
    cpp_files = find_files(CPP_EXTENSIONS, CPP_EXCLUDE_DIRS)
    if not cpp_files:
        return
    print("Formatting C++ files...")
    run_batched(["clang-format", "--style=file", "-i"], list(map(str, cpp_files)))
