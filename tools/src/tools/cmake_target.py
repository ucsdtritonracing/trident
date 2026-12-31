#!/usr/bin/env python3
"""Run a cmake action (configure, build, or clean) against one or all presets.

Usage:
    python3 -m tools.cmake_target configure [all|host|stm32]
    python3 -m tools.cmake_target build [all|host|stm32]
    python3 -m tools.cmake_target clean [all|host|stm32]

"all" (the default) runs stm32 then host
"""

import argparse
import sys

from tools.code_quality.common import run

PRESETS = ["stm32", "host"]

ACTIONS = {
    "configure": lambda preset: ["cmake", "--preset", preset],
    "build": lambda preset: ["cmake", "--build", "--preset", preset],
    "clean": lambda preset: ["cmake", "--build", "--preset", preset, "--target", "clean"],
}


def run_cmake(action: str, target: str = "all") -> bool:
    """Run `action` (configure/build/clean) against `target` (all/host/stm32)."""
    presets = PRESETS if target == "all" else [target]
    for preset in presets:
        return_code = run(ACTIONS[action](preset))
        if return_code != 0:
            return False

    return True


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=sorted(ACTIONS))
    parser.add_argument("target", nargs="?", default="all", choices=["all", "host", "stm32"])
    args = parser.parse_args()

    if not run_cmake(args.action, args.target):
        sys.exit(1)


if __name__ == "__main__":
    main()
