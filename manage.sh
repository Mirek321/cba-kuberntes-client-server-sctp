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

IMAGE="sctp-playground:local"

do_image() {
    log_info "Building container image $IMAGE..."
    docker build -t "$IMAGE" "$ROOT"
}

do_k8s_load() {
    do_image
    log_info "Importing $IMAGE into containerd (needs sudo)..."
    docker save "$IMAGE" | sudo ctr -n k8s.io images import -
    log_info "Image available to Kubernetes as docker.io/library/$IMAGE"
}

do_up() {
    kubectl apply -f "$ROOT/kubernetes/networks.yaml"
    kubectl apply -f "$ROOT/kubernetes/pods.yaml"
    kubectl wait --for=condition=Ready pod -l app=sctp-playground --timeout=120s
}

do_down() {
    kubectl delete -f "$ROOT/kubernetes/pods.yaml" --ignore-not-found --wait=true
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
Usage: $(basename "$0") <command> [options]

Commands:
  build              Build server and client locally (build/bin/)
  rebuild            Clean and build from scratch
  clean              Remove build artifacts
  run <target> ...   Run a local binary, e.g. run server --help
  image              Build the container image ($IMAGE)
  k8s-load           Build the image and import it into containerd (sudo)
  up                 Create the Multus networks and the playground pods
  down               Delete the playground pods
  help               Show this message
EOF
}

case "${1:-help}" in
    build)    do_build ;;
    rebuild)  do_rebuild ;;
    clean)    do_clean ;;
    run)      shift; do_run "$@" ;;
    image)    do_image ;;
    k8s-load) do_k8s_load ;;
    up)       do_up ;;
    down)     do_down ;;
    help|--help|-h) do_help ;;
    *)        log_error "Unknown command: $1"; echo "Run '$(basename "$0") help' for usage." >&2; exit 1 ;;
esac
