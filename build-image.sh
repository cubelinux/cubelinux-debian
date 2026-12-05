#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$repo_root"

engine="${CONTAINER_ENGINE:-}"
if [[ -z "$engine" ]]; then
    if command -v podman >/dev/null 2>&1; then
        engine=podman
    elif command -v docker >/dev/null 2>&1; then
        engine=docker
    else
        echo "Install Podman or Docker to build the cubelinux image." >&2
        exit 1
    fi
fi

if ! command -v "$engine" >/dev/null 2>&1; then
    echo "Container engine not found: $engine" >&2
    exit 1
fi

base_image="${BASE_IMAGE:-ghcr.io/daemoncores/debian-bootc:latest}"
image_name="${IMAGE_NAME:-localhost/cubelinux-debian:local}"
test_session="${CUBELINUX_TEST_SESSION:-1}"
build_args=(
    build
    --file cubelinux-image/Containerfile
    --tag "$image_name"
    --build-arg "BASE_IMAGE=$base_image"
    --build-arg "CUBELINUX_TEST_SESSION=$test_session"
)

if [[ "$engine" == podman ]]; then
    "$engine" "${build_args[@]}" --pull=always .
else
    "$engine" "${build_args[@]}" --pull .
fi

printf 'Built %s\n' "$image_name"
