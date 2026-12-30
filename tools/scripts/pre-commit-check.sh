#!/usr/bin/env bash
set -uo pipefail

if pixi run python -m tools.linter.lint check all --format-only --files "$@"; then
    exit 0
else
    status=$?
    printf '\nFormatting check failed.\n'
    printf 'Fix the issues by running:\n'
    printf '  pixi run just format\n'
    exit "$status"
fi
