#!/bin/bash
set -euo pipefail

if ! docker image inspect cppcrosshair-tester &> /dev/null; then
    echo "Creating a clean Ubuntu 24.04 runtime image..."
    cat << 'EOF' > Dockerfile.tmp
FROM ubuntu:24.04
EOF
    DOCKER_BUILDKIT=1 docker build --progress=plain -t cppcrosshair-tester -f Dockerfile.tmp .
    rm -f Dockerfile.tmp
fi

DEB_FILE="$(find build-deb -maxdepth 1 -type f -name 'cppcrosshair_*.deb' -print -quit)"
if [ -z "$DEB_FILE" ]; then
    echo "Error: cppcrosshair Debian package not found in build-deb/."
    exit 1
fi

echo "Testing package: $DEB_FILE"
docker run --rm \
    -v "$(realpath "$DEB_FILE")":/tmp/cppcrosshair.deb:ro \
    cppcrosshair-tester /bin/bash -euc "
        apt-get update
        apt-get install -y /tmp/cppcrosshair.deb
        command -v cppcrosshair
        cppcrosshair --version
        cppcrosshair help
        test -x /usr/bin/cppcrosshair
        find /usr -type f -name cppcrosshair-overlay -perm -111 -print -quit | grep .
        find /usr -type f -name cppcrosshair-editor -perm -111 -print -quit | grep .
    "

echo "Package install and CLI smoke test passed."
