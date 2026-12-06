install:
    ./tools/scripts/install.sh
    pixi run pre-commit install


wipe:
    rm -rf build
    rm -rf .cache
    rm -rf .venv
    rm -rf */.pytest_cache


configure target="all": 
    python -m tools.linter.cmake_target configure {{target}}


compile-commands-host:
    python -m tools.generators.merge_compile_commands \
    -b '{{justfile_directory()}}/build/host' \
    -b '{{justfile_directory()}}/build/stm32'


compile-commands-stm32:
    python -m tools.generators.merge_compile_commands \
    -b '{{justfile_directory()}}/build/stm32' \
    -b '{{justfile_directory()}}/build/host'


build target="all": (configure target)
    python -m tools.linter.cmake_target build {{target}}


clean target="all":
    python -m tools.linter.cmake_target clean {{target}}


run app: (build "host")
    @printf "\n"
    ./build/host/embedded/app/{{app}}/{{app}}


# Only checks staged files
format-check target = "all":
    python -m tools.linter.lint check {{target}}

# Only fixes staged files
format target = "all":
    python -m tools.linter.lint fix {{target}}


unit-test: (build "host")
    ctest --preset host


integration-test:
    pytest tests/integration -v

build-proto: 
    python -m tools.generators.proto_compile


test: (build "host") unit-test integration-test

# Run the pre-commit hooks (formatters only) on every file, not just staged ones
check-hooks:
    pre-commit run --all-files
