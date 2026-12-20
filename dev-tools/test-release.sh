#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
VERSION="${1:-$(tr -d '[:space:]' < "$ROOT_DIR/VERSION")}"
DIST_DIR="$ROOT_DIR/dist/release-v$VERSION"
PACKAGE_RELEASE="${CPPCROSSHAIR_PACKAGE_RELEASE:-1}"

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

echo "Checking DEB metadata and man pages..."
test "$(dpkg-deb -f "$DEB_FILE" Package)" = "cppcrosshair"
test "$(dpkg-deb -f "$DEB_FILE" Version)" = "$VERSION-$PACKAGE_RELEASE"
test "$(dpkg-deb -f "$DEB_FILE" Architecture)" = "amd64"
DEB_CONFLICTS="$(dpkg-deb -f "$DEB_FILE" Conflicts)"
grep -Fq "cppcrosshair-toolkit" <<< "$DEB_CONFLICTS"
grep -Fq "cppcrosshair-toolkit-git" <<< "$DEB_CONFLICTS"
dpkg-deb -f "$DEB_FILE" Depends
DEB_CONTENTS="$(dpkg-deb -c "$DEB_FILE")"
grep -Fq "usr/share/man/man1/cppcrosshair.1" <<< "$DEB_CONTENTS"
grep -Fq "usr/share/man/ru/man1/cppcrosshair.1" <<< "$DEB_CONTENTS"

echo "Checking RPM metadata and man pages..."
rpm -qp --qf '%{NAME} %{VERSION} %{RELEASE} %{ARCH}\n' "$RPM_FILE"
test "$(rpm -qp --qf '%{NAME}' "$RPM_FILE")" = "cppcrosshair"
test "$(rpm -qp --qf '%{VERSION}' "$RPM_FILE")" = "$VERSION"
test "$(rpm -qp --qf '%{RELEASE}' "$RPM_FILE")" = "$PACKAGE_RELEASE"
RPM_CONFLICTS="$(rpm -qp --qf '[%{CONFLICTS}\n]' "$RPM_FILE")"
grep -Fq "cppcrosshair-toolkit" <<< "$RPM_CONFLICTS"
grep -Fq "cppcrosshair-toolkit-git" <<< "$RPM_CONFLICTS"
RPM_FILES="$(rpm -qlp "$RPM_FILE")"
grep -Fxq "/usr/share/man/man1/cppcrosshair.1" <<< "$RPM_FILES"
grep -Fxq "/usr/share/man/ru/man1/cppcrosshair.1" <<< "$RPM_FILES"

echo "Checking Arch package contents..."
ARCH_FILES="$(tar --zstd -tf "$ARCH_FILE")"
grep -Eq '(^|/)usr/bin/cppcrosshair

echo "Checking AppImage contents and bundled CLI..."
APPIMAGE_TMP="$(mktemp -d)"
trap 'rm -rf "$APPIMAGE_TMP"' EXIT
(
    cd "$APPIMAGE_TMP"
    APPIMAGE_EXTRACT_AND_RUN=1 "$APPIMAGE_FILE" --appimage-extract >/dev/null
)
APPDIR="$APPIMAGE_TMP/squashfs-root"
test -x "$APPDIR/usr/bin/cppcrosshair"
test -x "$APPDIR/usr/libexec/cppcrosshair/cppcrosshair-overlay"
test -x "$APPDIR/usr/libexec/cppcrosshair/cppcrosshair-editor"
test -f "$APPDIR/usr/share/man/man1/cppcrosshair.1"
test -f "$APPDIR/usr/share/man/ru/man1/cppcrosshair.1"
"$APPDIR/usr/bin/cppcrosshair" --version | grep -F "CppCrosshair $VERSION"
"$APPDIR/usr/bin/cppcrosshair" help >/dev/null

echo "All release artifacts passed metadata and startup checks."
 <<< "$ARCH_FILES"
grep -Eq '(^|/)usr/libexec/cppcrosshair/cppcrosshair-overlay

echo "Checking AppImage contents and bundled CLI..."
APPIMAGE_TMP="$(mktemp -d)"
trap 'rm -rf "$APPIMAGE_TMP"' EXIT
(
    cd "$APPIMAGE_TMP"
    APPIMAGE_EXTRACT_AND_RUN=1 "$APPIMAGE_FILE" --appimage-extract >/dev/null
)
APPDIR="$APPIMAGE_TMP/squashfs-root"
test -x "$APPDIR/usr/bin/cppcrosshair"
test -x "$APPDIR/usr/libexec/cppcrosshair/cppcrosshair-overlay"
test -x "$APPDIR/usr/libexec/cppcrosshair/cppcrosshair-editor"
test -f "$APPDIR/usr/share/man/man1/cppcrosshair.1"
test -f "$APPDIR/usr/share/man/ru/man1/cppcrosshair.1"
"$APPDIR/usr/bin/cppcrosshair" --version | grep -F "CppCrosshair $VERSION"
"$APPDIR/usr/bin/cppcrosshair" help >/dev/null

echo "All release artifacts passed metadata and startup checks."
 <<< "$ARCH_FILES"
grep -Eq '(^|/)usr/share/man/man1/cppcrosshair.1

echo "Checking AppImage contents and bundled CLI..."
APPIMAGE_TMP="$(mktemp -d)"
trap 'rm -rf "$APPIMAGE_TMP"' EXIT
(
    cd "$APPIMAGE_TMP"
    APPIMAGE_EXTRACT_AND_RUN=1 "$APPIMAGE_FILE" --appimage-extract >/dev/null
)
APPDIR="$APPIMAGE_TMP/squashfs-root"
test -x "$APPDIR/usr/bin/cppcrosshair"
test -x "$APPDIR/usr/libexec/cppcrosshair/cppcrosshair-overlay"
test -x "$APPDIR/usr/libexec/cppcrosshair/cppcrosshair-editor"
test -f "$APPDIR/usr/share/man/man1/cppcrosshair.1"
test -f "$APPDIR/usr/share/man/ru/man1/cppcrosshair.1"
"$APPDIR/usr/bin/cppcrosshair" --version | grep -F "CppCrosshair $VERSION"
"$APPDIR/usr/bin/cppcrosshair" help >/dev/null

echo "All release artifacts passed metadata and startup checks."
 <<< "$ARCH_FILES"
grep -Eq '(^|/)usr/share/man/ru/man1/cppcrosshair.1

echo "Checking AppImage contents and bundled CLI..."
APPIMAGE_TMP="$(mktemp -d)"
trap 'rm -rf "$APPIMAGE_TMP"' EXIT
(
    cd "$APPIMAGE_TMP"
    APPIMAGE_EXTRACT_AND_RUN=1 "$APPIMAGE_FILE" --appimage-extract >/dev/null
)
APPDIR="$APPIMAGE_TMP/squashfs-root"
test -x "$APPDIR/usr/bin/cppcrosshair"
test -x "$APPDIR/usr/libexec/cppcrosshair/cppcrosshair-overlay"
test -x "$APPDIR/usr/libexec/cppcrosshair/cppcrosshair-editor"
test -f "$APPDIR/usr/share/man/man1/cppcrosshair.1"
test -f "$APPDIR/usr/share/man/ru/man1/cppcrosshair.1"
"$APPDIR/usr/bin/cppcrosshair" --version | grep -F "CppCrosshair $VERSION"
"$APPDIR/usr/bin/cppcrosshair" help >/dev/null

echo "All release artifacts passed metadata and startup checks."
 <<< "$ARCH_FILES"
ARCH_INFO="$(tar --zstd -xOf "$ARCH_FILE" .PKGINFO)"
grep -Fq "pkgname = cppcrosshair" <<< "$ARCH_INFO"
grep -Fq "pkgver = $VERSION-$PACKAGE_RELEASE" <<< "$ARCH_INFO"
grep -Fq "conflict = cppcrosshair-toolkit" <<< "$ARCH_INFO"
grep -Fq "conflict = cppcrosshair-toolkit-git" <<< "$ARCH_INFO"

echo "Checking AppImage contents and bundled CLI..."
APPIMAGE_TMP="$(mktemp -d)"
trap 'rm -rf "$APPIMAGE_TMP"' EXIT
(
    cd "$APPIMAGE_TMP"
    APPIMAGE_EXTRACT_AND_RUN=1 "$APPIMAGE_FILE" --appimage-extract >/dev/null
)
APPDIR="$APPIMAGE_TMP/squashfs-root"
test -x "$APPDIR/usr/bin/cppcrosshair"
test -x "$APPDIR/usr/libexec/cppcrosshair/cppcrosshair-overlay"
test -x "$APPDIR/usr/libexec/cppcrosshair/cppcrosshair-editor"
test -f "$APPDIR/usr/share/man/man1/cppcrosshair.1"
test -f "$APPDIR/usr/share/man/ru/man1/cppcrosshair.1"
"$APPDIR/usr/bin/cppcrosshair" --version | grep -F "CppCrosshair $VERSION"
"$APPDIR/usr/bin/cppcrosshair" help >/dev/null

echo "All release artifacts passed metadata and startup checks."
