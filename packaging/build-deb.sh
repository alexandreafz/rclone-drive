#!/bin/sh
# Gera dist/rclone-drive_<versão>_amd64.deb com:
#   /opt/rclone-drive/rclone-drive  (núcleo: rclone só com Google Drive)
#   /opt/rclone-drive/drive-tray    (interface na bandeja)
# Uso: packaging/build-deb.sh [REVISION=N]
set -e
cd "$(dirname "$0")/.."
ROOT=$(pwd)
REVISION=${REVISION:-1}
VERSION="$(cat rclone-master/VERSION | sed 's/^v//')-drive$REVISION"
export GOTOOLCHAIN=go1.26.0

echo ">> núcleo (Go)"
(cd rclone-master && go build -trimpath -ldflags "-s -w -X github.com/rclone/rclone/fs.Version=v$VERSION" -o rclone-drive .)

echo ">> interface (Qt6)"
cmake -S tray -B build/tray -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build build/tray -j"$(nproc)"

PKG=build/pkg
rm -rf "$PKG"
mkdir -p "$PKG/DEBIAN" "$PKG/opt/rclone-drive" "$PKG/usr/bin" "$PKG/usr/share/applications" \
         "$PKG/usr/share/icons/hicolor/256x256/apps"
install -m755 rclone-master/rclone-drive "$PKG/opt/rclone-drive/"
install -m755 -s build/tray/drive-tray "$PKG/opt/rclone-drive/"
ln -s /opt/rclone-drive/drive-tray "$PKG/usr/bin/drive-tray"
ln -s /opt/rclone-drive/rclone-drive "$PKG/usr/bin/rclone-drive"
install -m644 tray/drive-tray.desktop "$PKG/usr/share/applications/"
QT_QPA_PLATFORM=offscreen build/tray/drive-tray --write-icon "$PKG/usr/share/icons/hicolor/256x256/apps/drive-tray.png"

SIZE=$(du -sk "$PKG" | cut -f1)
cat > "$PKG/DEBIAN/control" <<CTRL
Package: rclone-drive
Version: $VERSION
Architecture: amd64
Maintainer: Alexandre Ferreira <alexandreafz@users.noreply.github.com>
Installed-Size: $SIZE
Depends: libqt6widgets6, libqt6network6, libqt6concurrent6, fuse3
Recommends: konsole | x-terminal-emulator
Section: net
Homepage: https://github.com/alexandreafz/rclone-drive
Priority: optional
Description: Google Drive na bandeja: backup automático e envio rápido
 rclone enxuto (só Google Drive) com upload otimizado e uma interface
 Qt6 que fica na bandeja: backups automáticos de pastas e arquivos,
 envio por arrastar e soltar e montagem opcional do Drive como pasta.
 Configuração própria em ~/.config/rclone-drive (não mexe na do rclone).
CTRL

mkdir -p dist
dpkg-deb --root-owner-group --build "$PKG" "dist/rclone-drive_${VERSION}_amd64.deb" >/dev/null
echo ">> pronto: dist/rclone-drive_${VERSION}_amd64.deb"
