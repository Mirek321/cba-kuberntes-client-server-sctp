#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD="$ROOT/build"

# Color codes for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

log_info() {
    echo -e "${GREEN} ${NC}$*"
}

log_error() {
    echo -e "${RED} ${NC}$*" >&2
}

log_warn() {
    echo -e "${YELLOW} ${NC}$*" >&2
}

do_build() {
    log_info "Building project..."
    mkdir -p "$BUILD"
    cd "$BUILD"
    cmake .. -DCMAKE_BUILD_TYPE=Release
    cmake --build . --parallel
    log_info "Build complete. Executables in $BUILD/bin/"
}

do_clean() {
    log_info "Cleaning build artifacts..."
    rm -rf "$BUILD"
    log_info "Clean complete."
}

do_rebuild() {
    do_clean
    do_build
}

do_test() {
    cd "$BUILD"
    if [[ ! -f CTestTestfile.cmake ]]; then
        log_error "Test configuration not found. Run '$0 build' first."
        exit 1
    fi
    log_info "Running tests..."
    ctest --output-on-failure "$@"
}

do_run() {
    local target="${1:?Usage: $0 run <server|client> [args]}"
    shift

    exe="$BUILD/bin/$target"
    if [[ ! -x "$exe" ]]; then
        log_error "Executable '$exe' not found."
        log_warn "Run '$0 build' first, or check that target exists."
        exit 1
    fi

    log_info "Running $target..."
    exec "$exe" "$@"
}

do_help() {
    cat << EOF
${GREEN}Usage:${NC} $(basename "$0") <command> [options]

${GREEN}Commands:${NC}
  build              Build the project (Release mode)
  rebuild            Clean and build from scratch
  clean              Remove build artifacts
  run <target> ...   Run server or client with optional arguments
                     - run server [port]
                     - run client [host] [port] [message]
  test [opts]        Run tests with optional ctest arguments
  proto              Regenerate Protobuf code (normally done by CMake)
  help               Show this message

${GREEN}Examples:${NC}
  $(basename "$0") build
  $(basename "$0") run server 5000
  $(basename "$0") run client 127.0.0.1 5000 "hello"
  $(basename "$0") test --verbose
  $(basename "$0") rebuild

${GREEN}Environment:${NC}
  CMAKE_BUILD_TYPE   Default: Release
  BUILD_DIR          Default: ./build

EOF
}

case "${1:-help}" in
    build)    do_build ;;
    rebuild)  do_rebuild ;;
    clean)    do_clean ;;
    run)      shift; do_run "$@" ;;
    test)     shift; do_test "$@" ;;
    proto)    log_info "Regenerating Protobuf code..." && cd "$BUILD" && cmake .. && cmake --build . && log_info "Protobuf regenerated." ;;
    help|--help|-h) do_help ;;
    *)        log_error "Unknown command: $1"; echo "Run '$(basename "$0") help' for usage." >&2; exit 1 ;;
esac
