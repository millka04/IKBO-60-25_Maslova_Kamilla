#!/bin/bash
# Helper script: build the project, run the tests, run the translator.

set -e
cd "$(dirname "$0")"

build_project() {
  cmake -S . -B build
  cmake --build build
}

case "$1" in
  build)
    build_project
    ;;
  test)
    build_project
    ./build/run_tests
    ;;
  run)
    build_project >&2
    ./build/config2toml --input "$2"
    ;;
  *)
    echo "Usage: ./run.sh build | test | run <config-file>"
    exit 1
    ;;
esac