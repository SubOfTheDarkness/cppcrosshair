# Maintainer: SubOfTheDarkness <204970490+SubOfTheDarkness@users.noreply.github.com>
pkgname=cppcrosshair
pkgver="$(tr -d '[:space:]' < "$(dirname -- "${BASH_SOURCE[0]}")/VERSION")"
pkgrel=7
pkgdesc="Pixel-art crosshair editor and overlay manager"
arch=('x86_64')
url="https://github.com/SubOfTheDarkness/cppcrosshair-qt"
license=('GPL-3.0-or-later')
conflicts=('cppcrosshair-toolkit' 'cppcrosshair-toolkit-git')
depends=('qt6-base' 'libx11' 'libxext' 'libxpm' 'libxrender' 'wayland')
makedepends=('cmake' 'pkgconf' 'qt6-tools' 'libxrender' 'wayland')
options=('!debug')

build() {
  cmake -B build -S "$startdir" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr
  cmake --build build
}
package() {
  DESTDIR="$pkgdir" cmake --install build --component app
}
