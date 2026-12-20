#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION_FILE="$ROOT_DIR/VERSION"
IMAGE="${CPPCROSSHAIR_RELEASE_IMAGE:-cppcrosshair-release:debian12}"

read_version() {
    if [[ ! -f "$VERSION_FILE" ]]; then
        echo "Error: VERSION file not found." >&2
        exit 1
    fi

    tr -d '[:space:]' < "$VERSION_FILE"
}

VERSION="$(read_version)"
if [[ ! "$VERSION" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo "Error: VERSION must contain a numeric MAJOR.MINOR.PATCH version; got '$VERSION'." >&2
    exit 1
fi

if [[ "${CPPCROSSHAIR_SKIP_TAG_CHECK:-0}" != "1" ]]; then
    if ! git -C "$ROOT_DIR" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
        echo "Error: release builds must run from a Git working tree." >&2
        exit 1
    fi

    TAG="v$VERSION"
    TAG_COMMIT="$(git -C "$ROOT_DIR" rev-parse --verify "refs/tags/$TAG^{commit}" 2>/dev/null || true)"
    HEAD_COMMIT="$(git -C "$ROOT_DIR" rev-parse HEAD)"
    if [[ -z "$TAG_COMMIT" || "$TAG_COMMIT" != "$HEAD_COMMIT" ]]; then
        echo "Error: HEAD must be tagged '$TAG' and the tag must point to the current commit." >&2
        exit 1
    fi
fi

if [[ "${CPPCROSSHAIR_IN_CONTAINER:-0}" != "1" ]]; then
    echo "Building Debian 12 release image: $IMAGE"
    docker build --pull -f "$ROOT_DIR/dev-tools/Dockerfile.release" -t "$IMAGE" "$ROOT_DIR"

    exec docker run --rm \
        -e CPPCROSSHAIR_IN_CONTAINER=1 \
        -e CPPCROSSHAIR_SKIP_TAG_CHECK=1 \
        -e CPPCROSSHAIR_PACKAGE_RELEASE="${CPPCROSSHAIR_PACKAGE_RELEASE:-1}" \
        -v "$ROOT_DIR:/workspace" \
        -w /workspace \
        "$IMAGE" /bin/bash /workspace/dev-tools/build-release.sh
fi

if [[ "$(tr -d '[:space:]' < "$VERSION_FILE")" != "$VERSION" ]]; then
    echo "Error: VERSION changed while starting the container build." >&2
    exit 1
fi

PACKAGE_RELEASE="${CPPCROSSHAIR_PACKAGE_RELEASE:-1}"
if [[ ! "$PACKAGE_RELEASE" =~ ^[0-9]+$ ]] || (( PACKAGE_RELEASE < 1 )); then
    echo "Error: CPPCROSSHAIR_PACKAGE_RELEASE must be a positive integer." >&2
    exit 1
fi
export CPPCROSSHAIR_VERSION="$VERSION"
export CPPCROSSHAIR_PACKAGE_RELEASE="$PACKAGE_RELEASE"

BUILD_DIR="$ROOT_DIR/build/release"
STAGE_DIR="$ROOT_DIR/build/release-stage"
APPDIR="$ROOT_DIR/build/release-AppDir"
DIST_DIR="$ROOT_DIR/dist/release-v$VERSION"

rm -rf "$BUILD_DIR" "$STAGE_DIR" "$APPDIR" "$DIST_DIR"
mkdir -p "$DIST_DIR"

echo "Configuring CppCrosshair $VERSION with both overlay backends..."
cmake -S "$ROOT_DIR" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DCPPCROSSHAIR_ENABLE_X11=ON \
    -DCPPCROSSHAIR_ENABLE_WAYLAND=ON
cmake --build "$BUILD_DIR" --parallel "$(nproc)"

echo "Installing into release staging directory..."
DESTDIR="$STAGE_DIR" cmake --install "$BUILD_DIR" --component app

for required_file in \
    "$STAGE_DIR/usr/bin/cppcrosshair" \
    "$STAGE_DIR/usr/libexec/cppcrosshair/cppcrosshair-overlay" \
    "$STAGE_DIR/usr/libexec/cppcrosshair/cppcrosshair-editor" \
    "$STAGE_DIR/usr/share/applications/cppcrosshair.desktop" \
    "$STAGE_DIR/usr/share/pixmaps/cppcrosshair.png" \
    "$STAGE_DIR/usr/share/licenses/cppcrosshair/LICENSE" \
    "$STAGE_DIR/usr/share/man/man1/cppcrosshair.1" \
    "$STAGE_DIR/usr/share/man/ru/man1/cppcrosshair.1"; do
    if [[ ! -f "$required_file" ]]; then
        echo "Error: expected staged file is missing: $required_file" >&2
        exit 1
    fi
done

echo "Creating DEB, RPM and Arch packages with nFPM..."
for packager in deb rpm archlinux; do
    nfpm package --config "$ROOT_DIR/dev-tools/nfpm.yaml" \
        --packager "$packager" --target "$DIST_DIR"
done

echo "Preparing AppDir..."
mkdir -p "$APPDIR"
cp -a "$STAGE_DIR/usr" "$APPDIR/"

export QMAKE="/usr/lib/qt6/bin/qmake6"
export EXTRA_PLATFORM_PLUGINS="libqwayland-egl.so;libqwayland-generic.so"
export LINUXDEPLOY_OUTPUT_VERSION="$VERSION"
export LINUXDEPLOY_OUTPUT_APP_NAME="cppcrosshair"
export LDAI_OUTPUT="$DIST_DIR/cppcrosshair-$VERSION-x86_64.AppImage"
export LDAI_NO_APPSTREAM=1

echo "Bundling Qt, X11 and Wayland runtime dependencies..."
linuxdeploy-x86_64.AppImage \
    --appdir "$APPDIR" \
    --desktop-file "$APPDIR/usr/share/applications/cppcrosshair.desktop" \
    --icon-file "$APPDIR/usr/share/pixmaps/cppcrosshair.png" \
    --executable "$APPDIR/usr/bin/cppcrosshair" \
    --executable "$APPDIR/usr/libexec/cppcrosshair/cppcrosshair-overlay" \
    --executable "$APPDIR/usr/libexec/cppcrosshair/cppcrosshair-editor" \
    --plugin qt \
    --output appimage

echo "Checking package metadata and AppImage startup..."
bash "$ROOT_DIR/dev-tools/test-release.sh" "$VERSION"

echo
echo "Release artifacts:"
find "$DIST_DIR" -maxdepth 1 -type f -printf '%f\n' | sort
