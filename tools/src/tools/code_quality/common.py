import os
import subprocess
from pathlib import Path

from tools.core import REPO_ROOT

# Don't print more than this many argv entries for a single command; long
# batched file lists get summarized instead so the terminal doesn't flood.
_MAX_PRINTED_ARGS = 8


def run(cmd: list[str]) -> int:
    """Run `cmd` from REPO_ROOT, echoing a (possibly truncated) preview first."""
    if len(cmd) > _MAX_PRINTED_ARGS:
        head = cmd[: _MAX_PRINTED_ARGS - 1]
        shown = [*head, f"... (+{len(cmd) - len(head)} more)"]
    else:
        shown = cmd
    print(f"$ {' '.join(shown)}")
    return subprocess.run(cmd, cwd=REPO_ROOT).returncode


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


def find_files(extensions: set[str], exclude_dirs: set[str]) -> list[Path]:
    """Find files under REPO_ROOT with the given extensions, skipping excluded dirs.

    exclude_dirs entries are bare directory names (e.g. "build" or ".venv"),
    which are excluded at any depth.
    """
    matches: list[Path] = []
    for root, dirs, files in os.walk(REPO_ROOT):
        # Editing dirs in place stops os.walk from entering the excluded directories.
        dirs[:] = [d for d in dirs if d not in exclude_dirs]
        matches += [Path(root, f) for f in files if Path(f).suffix in extensions]
    return sorted(matches)
