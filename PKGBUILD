# Maintainer: Bimbok <https://github.com/Bimbok>
pkgname=tide-island-extended
pkgver=1.5.0
pkgrel=1
pkgdesc="Dynamic Island widget and system companion for Wayland compositors (Hyprland & Niri)"
arch=('x86_64')
url="https://github.com/Bimbok/Tide-island-extended"
license=('GPL-3.0-or-later')
install=tide-island-extended.install

depends=(
  'cava'
  'cliphist'
  'dbus'
  'libdrm'
  'libpulse'
  'mesa'
  'networkmanager'
  'pipewire'
  'polkit'
  'psmisc'
  'python'
  'qt6-5compat'
  'qt6-base'
  'qt6-declarative'
  'qt6-multimedia'
  'qt6-shadertools'
  'qt6-svg'
  'qt6-wayland'
  'quickshell'
  'systemd-libs'
  'wayland'
  'wayland-protocols'
  'wireplumber'
  'wl-clipboard'
)

optdepends=(
  'awww: Animated Wayland wallpaper engine'
  'bluez: Bluetooth device management'
  'bluez-utils: Bluetooth command-line pairing support'
  'brightnessctl: Display brightness controls'
  'gammastep: Wayland night light temperature filter'
  'gpu-screen-recorder: Hardware-accelerated screen and replay recording'
  'gst-libav: Optional GStreamer codec support for camera video recording'
  'gst-plugins-good: Optional GStreamer plugin support for camera capture'
  'hyprland: Wayland compositor support'
  'hyprlock: External Hyprland session lock fallback'
  'hyprsunset: Hyprland night light temperature filter'
  'niri: Scrollable-tiling Wayland compositor support'
  'power-profiles-daemon: Power profile switching'
  'swww: Wayland wallpaper engine fallback'
  'tlp: Alternative TLP power profile switching'
  'upower: Battery monitoring support'
  'util-linux: Unblock soft-blocked Bluetooth adapters via rfkill'
  'xdg-utils: Open files, links, and recordings folders'
  'zenity: GUI file and folder picker dialog fallback'
)

makedepends=(
  'cmake'
  'ninja'
  'pipewire'
  'pkgconf'
  'qt6-base'
  'qt6-declarative'
  'qt6-multimedia'
  'qt6-5compat'
  'systemd-libs'
)

provides=('tide-island')
conflicts=('tide-island' 'tide-island-git' 'tide-island-bin' 'tide-island-extended-git')
options=(!debug)

if [[ -f "$startdir/CMakeLists.txt" ]]; then
  source=()
  sha256sums=()
else
  source=("$pkgname-$pkgver.tar.gz::$url/archive/refs/tags/v$pkgver.tar.gz")
  sha256sums=('SKIP')
fi

build() {
  local src_root
  if [[ -f "$startdir/CMakeLists.txt" ]]; then
    src_root="$startdir"
  else
    src_root="$srcdir/Tide-island-extended-$pkgver"
  fi

  cmake -B "$srcdir/build" -S "$src_root" \
    -GNinja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DTIDE_ISLAND_WITH_NIRI=ON

  cmake --build "$srcdir/build"
}

check() {
  ctest --test-dir "$srcdir/build" --output-on-failure
}

package() {
  local src_root
  if [[ -f "$startdir/CMakeLists.txt" ]]; then
    src_root="$startdir"
  else
    src_root="$srcdir/Tide-island-extended-$pkgver"
  fi

  DESTDIR="$pkgdir" cmake --install "$srcdir/build"
  install -Dm644 "$src_root/LICENSE" "$pkgdir/usr/share/licenses/$pkgname/LICENSE"
}
