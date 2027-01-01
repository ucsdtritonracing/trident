#!/usr/bin/env bash
set -uo pipefail

status=0

if ! pixi run just lint-check python; then
    printf '\nPython lint checks failed.\n'
    printf 'Apply safe fixes by running:\n'
    printf '  pixi run just lint python\n'
    status=1
fi

if ! pixi run just format-check; then
    printf '\nFormatting checks failed.\n'
    printf 'Fix the issues by running:\n'
    printf '  pixi run just format\n'
    status=1
fi

exit "$status"
