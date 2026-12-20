# Maintainer: SubOfTheDarkness <204970490+SubOfTheDarkness@users.noreply.github.com>
pkgname=cppcrosshair
pkgver=2.0.0
pkgrel=1
pkgdesc="Pixel-art crosshair editor and overlay manager"
arch=('x86_64')
url="https://github.com/SubOfTheDarkness/cppcrosshair-qt"
license=('GPL-3.0-or-later')
depends=('qt6-base' 'libx11' 'libxext' 'libxpm')
makedepends=('cmake')
options=('!debug')

build() {
  cmake -B build -S "$startdir" \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_PLASMA_WIDGET=OFF \
    -DCMAKE_INSTALL_PREFIX=/usr
  cmake --build build
}
package() {
  DESTDIR="$pkgdir" cmake --install build --component app
}
