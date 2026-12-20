#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE="cppcrosshair-builder:2.0"

if ! docker image inspect "$IMAGE" >/dev/null 2>&1; then
    echo "Building Ubuntu 24.04 build image..."
    DOCKER_BUILDKIT=1 docker build --progress=plain -t "$IMAGE" -f - "$ROOT_DIR" <<'EOF'
FROM ubuntu:24.04
RUN apt-get update && apt-get install --no-install-recommends -y \
    build-essential cmake pkg-config qt6-base-dev \
    libx11-dev libxext-dev libxpm-dev \
    libwayland-dev libwayland-bin \
    && rm -rf /var/lib/apt/lists/*
EOF
fi

echo "Building CppCrosshair and its Debian package..."
docker run --rm \
    -v "$ROOT_DIR:/workspace" \
    -w /workspace \
    "$IMAGE" /bin/bash -euc '
        cmake -S . -B build-deb \
            -DCMAKE_BUILD_TYPE=Release \
            -DCMAKE_INSTALL_PREFIX=/usr
        cmake --build build-deb --parallel 2
        cmake --build build-deb --target package
    '

echo "Build finished:"
find "$ROOT_DIR/build-deb" -maxdepth 1 -type f -name '*.deb' -print
