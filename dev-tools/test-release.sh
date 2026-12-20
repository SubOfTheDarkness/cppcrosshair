#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="${1:-$(tr -d '[:space:]' < "$ROOT_DIR/VERSION")}"
DIST_DIR="$ROOT_DIR/dist/release-v$VERSION"

DEB_FILE="$(find "$DIST_DIR" -maxdepth 1 -type f -name 'cppcrosshair_*.deb' -print -quit)"
RPM_FILE="$(find "$DIST_DIR" -maxdepth 1 -type f -name 'cppcrosshair-*.rpm' -print -quit)"
ARCH_FILE="$(find "$DIST_DIR" -maxdepth 1 -type f -name 'cppcrosshair-*.pkg.tar.zst' -print -quit)"
APPIMAGE_FILE="$(find "$DIST_DIR" -maxdepth 1 -type f -name 'cppcrosshair-*.AppImage' -print -quit)"

for artifact in "$DEB_FILE" "$RPM_FILE" "$ARCH_FILE" "$APPIMAGE_FILE"; do
    if [[ -z "$artifact" || ! -f "$artifact" ]]; then
        echo "Error: expected release artifact is missing." >&2
        exit 1
    fi
done

echo "Checking DEB metadata..."
test "$(dpkg-deb -f "$DEB_FILE" Package)" = "cppcrosshair"
test "$(dpkg-deb -f "$DEB_FILE" Version)" = "$VERSION"
test "$(dpkg-deb -f "$DEB_FILE" Architecture)" = "amd64"
dpkg-deb -f "$DEB_FILE" Depends

echo "Checking RPM metadata..."
rpm -qp --qf '%{NAME} %{VERSION} %{RELEASE} %{ARCH}\n' "$RPM_FILE"
test "$(rpm -qp --qf '%{NAME}' "$RPM_FILE")" = "cppcrosshair"
test "$(rpm -qp --qf '%{VERSION}' "$RPM_FILE")" = "$VERSION"

echo "Checking Arch package contents..."
tar --zstd -tf "$ARCH_FILE" | grep -Eq '(^|/)usr/bin/cppcrosshair$'
tar --zstd -tf "$ARCH_FILE" | grep -Eq '(^|/)usr/libexec/cppcrosshair/cppcrosshair-overlay$'
tar --zstd -xOf "$ARCH_FILE" .PKGINFO | grep -q "pkgname = cppcrosshair"

echo "Checking AppImage startup..."
APPIMAGE_EXTRACT_AND_RUN=1 "$APPIMAGE_FILE" --version | grep -F "CppCrosshair $VERSION"

echo "All release artifacts passed metadata and startup checks."
