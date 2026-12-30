import argparse
import sys

from tools.code_quality.cpp import format_cpp, lint_cpp
from tools.code_quality.python import format_python, lint_python


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("action", choices=["format", "lint"])
    parser.add_argument("target", nargs="?", default="all", choices=["all", "cpp", "python"])
    parser.add_argument("--check", action="store_true", help="Report errors without fixing them.")
    args = parser.parse_args()

    ok = True
    if args.target in ("all", "cpp"):
        ok &= format_cpp(args.check) if args.action == "format" else lint_cpp()
    if args.target in ("all", "python"):
        ok &= format_python(args.check) if args.action == "format" else lint_python(args.check)

    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
