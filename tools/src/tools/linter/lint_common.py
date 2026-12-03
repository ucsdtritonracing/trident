#!/usr/bin/env python3
"""Shared helpers for tools/lint_cpp.py and tools/lint_python.py.

Kept separate from tools/lint.py so the entry point stays a thin
dispatcher and the cpp/python implementations aren't reaching into each
other's modules.
"""

import os
import subprocess
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path

from tools.core import REPO_ROOT

# Directory names excluded at any depth when walking the tree for files.
COMMON_EXCLUDE_DIRS = {"build", ".git", ".venv", "venv", "node_modules", "dist", "site-packages"}

# Don't print more than this many argv entries for a single command; long
# batched file lists get summarized instead so the terminal doesn't flood.
_MAX_PRINTED_ARGS = 8


def _preview(cmd: list[str]) -> str:
    """The command as printed before it runs, truncated if it has many arguments."""
    if len(cmd) > _MAX_PRINTED_ARGS:
        head = cmd[: _MAX_PRINTED_ARGS - 1]
        shown = [*head, f"... (+{len(cmd) - len(head)} more)"]
    else:
        shown = cmd
    return f"$ {' '.join(shown)}"


def run(cmd: list[str]) -> int:
    """Run `cmd` from REPO_ROOT, echoing a (possibly truncated) preview first."""
    print(_preview(cmd))
    return subprocess.run(cmd, cwd=REPO_ROOT).returncode


def run_parallel(cmds: list[list[str]], max_workers: int | None = None) -> bool:
    """Run independent commands concurrently from REPO_ROOT.

    Each command's output is captured and printed as one block when it
    finishes, so output from different commands never interleaves. Threads
    are enough here because the real work happens in the child processes.

    Returns True if every command exited 0.
    """
    if not cmds:
        return True

    def run_captured(cmd: list[str]) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            cmd,
            cwd=REPO_ROOT,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            encoding="utf-8",
            errors="replace",
        )

    ok = True
    with ThreadPoolExecutor(max_workers=max_workers or os.cpu_count()) as pool:
        futures = {pool.submit(run_captured, cmd): cmd for cmd in cmds}
        for future in as_completed(futures):
            result = future.result()
            print(_preview(futures[future]))
            print(result.stdout, end="", flush=True)
            if result.returncode != 0:
                ok = False
    return ok


def run_batched(base_cmd: list[str], files: list[str], max_arg_chars: int = 6000) -> bool:
    """Run base_cmd with files appended, splitting into multiple invocations
    if needed so no single command line gets too long.

    Returns True if every chunk's invocation exited 0.
    """
    if not files:
        return True

    ok = True
    base_len = sum(len(a) + 1 for a in base_cmd)
    chunk: list[str] = []
    chunk_len = base_len
    for f in files:
        if chunk and chunk_len + len(f) + 1 > max_arg_chars:
            if run([*base_cmd, *chunk]) != 0:
                ok = False
            chunk = []
            chunk_len = base_len
        chunk.append(f)
        chunk_len += len(f) + 1
    if chunk:
        if run([*base_cmd, *chunk]) != 0:
            ok = False
    return ok


def _is_excluded_dir(rel_dir: tuple[str, ...], exclude_dirs: set[str]) -> bool:
    """Whether a repo-relative directory, or any directory above it, is excluded.

    exclude_dirs entries may be a bare directory name (e.g. "build" or
    ".venv"), which is excluded at ANY depth, or a "a/b" style repo-relative
    path, which is only excluded at that exact location.
    """
    for entry in exclude_dirs:
        if "/" in entry:
            anchored = tuple(entry.split("/"))
            if rel_dir[: len(anchored)] == anchored:
                return True
        elif entry in rel_dir:
            return True
    return False


def find_files(extensions: set[str], exclude_dirs: set[str]) -> list[Path]:
    """Find files under REPO_ROOT with the given extensions, skipping excluded dirs.

    See _is_excluded_dir() for the format of exclude_dirs.
    """
    matches: list[Path] = []
    for dirpath, dirnames, filenames in os.walk(REPO_ROOT):
        rel_dir = Path(dirpath).relative_to(REPO_ROOT).parts
        # Prune in place so os.walk never descends into excluded directories. Rebinding the name
        # instead of assigning to the slice would leave the walk unchanged.
        dirnames[:] = [d for d in dirnames if not _is_excluded_dir((*rel_dir, d), exclude_dirs)]
        matches.extend(Path(dirpath, f) for f in filenames if Path(f).suffix in extensions)
    return sorted(matches)


def select_files(paths: list[str], extensions: set[str], exclude_dirs: set[str]) -> list[Path]:
    """Filter a list of file paths, such as the staged files pre-commit passes in, with the same
    rules find_files() uses. Relative paths are taken from REPO_ROOT.
    """
    selected: list[Path] = []
    for raw in paths:
        path = REPO_ROOT / raw
        if path.suffix not in extensions or not path.is_file():
            continue
        # Exclusions are repo-relative, so they can't apply to a file outside the repo.
        rel_dir = path.relative_to(REPO_ROOT).parts[:-1] if path.is_relative_to(REPO_ROOT) else ()
        if _is_excluded_dir(rel_dir, exclude_dirs):
            continue
        selected.append(path)
    return sorted(selected)
