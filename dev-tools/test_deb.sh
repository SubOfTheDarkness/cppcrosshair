#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE="cppcrosshair-tester:2.0"
DEB_FILE="$(find "$ROOT_DIR/build-deb" -maxdepth 1 -type f -name 'cppcrosshair_*.deb' -print -quit)"

if [[ -z "$DEB_FILE" ]]; then
    echo "Error: cppcrosshair Debian package not found in build-deb/."
    exit 1
fi

if ! docker image inspect "$IMAGE" >/dev/null 2>&1; then
    echo "Building clean Ubuntu 24.04 runtime image..."
    DOCKER_BUILDKIT=1 docker build --progress=plain -t "$IMAGE" -f - "$ROOT_DIR" <<'EOF'
FROM ubuntu:24.04
EOF
fi

echo "Testing package: $DEB_FILE"
docker run --rm \
    -v "$DEB_FILE:/tmp/cppcrosshair.deb:ro" \
    "$IMAGE" /bin/bash -euc '
        apt-get update
        apt-get install --no-install-recommends -y /tmp/cppcrosshair.deb
        test -x /usr/bin/cppcrosshair
        /usr/bin/cppcrosshair --version
        /usr/bin/cppcrosshair help
        find /usr -type f -name cppcrosshair-overlay -perm -111 -print -quit | grep .
        find /usr -type f -name cppcrosshair-editor -perm -111 -print -quit | grep .
    '

echo "Package install and CLI smoke test passed."
