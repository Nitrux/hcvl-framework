#!/usr/bin/env bash

# SPDX-License-Identifier: BSD-3-Clause
# Copyright 2025-2026 <Nitrux Latinoamericana S.C. <hello@nxos.org>>

set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$repo_root"
PACKAGE_VERSION="${PACKAGE_VERSION:?PACKAGE_VERSION must be supplied by CI}"
TARGET_ARCH="${TARGET_ARCH:-$(dpkg --print-architecture)}"

source_dir="$repo_root"

#--  MauiKit software must be built with CMake and ECM; never use Meson.

build_dir="$repo_root/build"
cmake_dir="$build_dir/cmake"
stage_dir="$build_dir/package"
rm -rf "$cmake_dir" "$stage_dir"
mkdir -p "$build_dir"

cmake_args=(
    -DCMAKE_INSTALL_PREFIX=/usr
    -DKDE_INSTALL_LIBDIR="lib/$(dpkg-architecture -qDEB_HOST_MULTIARCH)"
    -DCMAKE_BUILD_TYPE=Release
)
cmake -S "$source_dir" -B "$cmake_dir" "${cmake_args[@]}"
cmake --build "$cmake_dir" --parallel "$(nproc)"
DESTDIR="$stage_dir" cmake --install "$cmake_dir"

install -Dm755 etc/init.d/gpu-vendor-check "$stage_dir/etc/init.d/gpu-vendor-check"
install -Dm644 data/org.nitrux.hcvl.desktop "$stage_dir/usr/share/applications/org.nitrux.hcvl.desktop"
install -Dm644 LICENSE "$stage_dir/usr/share/doc/hcvl-framework/copyright"

mkdir -p "$stage_dir/DEBIAN"
cat > "$stage_dir/DEBIAN/control" <<CONTROL
Package: hcvl-framework
Version: ${PACKAGE_VERSION}
Section: misc
Priority: optional
Architecture: ${TARGET_ARCH}
Maintainer: Uri Herrera <uri_herrera@nxos.org>
Homepage: http://nxos.org
Depends: libc6, libarchive13t64, libqt6dbus6, libstdc++6, libgcc-s1, libqt6core6t64, libqt6gui6, libqt6qml6, libkf6coreaddons6, libkf6i18n6, mauikit (>= 4.0.5), qml6-module-qtquick, qml6-module-qtquick-window, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, openrc, bubblewrap (>= 0.8.0), file, xdg-utils, libnotify-bin, util-linux, pciutils
Description: A framework that ensures that Nitrux runs in a well-understood environment.
CONTROL

printf '%s\n' /etc/init.d/gpu-vendor-check > "$stage_dir/DEBIAN/conffiles"
printf '%s\n' 'activate-noawait update-initramfs' > "$stage_dir/DEBIAN/triggers"

cat > "$stage_dir/DEBIAN/postinst" <<'POSTINST'
#!/usr/bin/env bash

# SPDX-License-Identifier: BSD-3-Clause
# Copyright 2026 <Nitrux Latinoamericana S.C. <hello@nxos.org>>


# Retarget policy links created by earlier Nitrux images.
if [ "$1" = configure ]; then
    for tool in /usr/bin/apt /usr/bin/apt-* /usr/bin/dpkg /usr/bin/dpkg-*; do
        case "$(readlink "$tool")" in
            /usr/bin/nx-pkgmgr-policy|/usr/bin/hcvl-framework)
                ln -sfn /usr/bin/hcvl "$tool" || exit 1
                ;;
        esac
    done
fi

dpkg-maintscript-helper rm_conffile /etc/initramfs-tools/scripts/init-top/check-avx2 0.0.3-1~ -- "$@" || exit 1

exit 0
POSTINST

for script in preinst postrm; do
    cat > "$stage_dir/DEBIAN/$script" <<'MAINTSCRIPT'
#!/bin/sh
exec dpkg-maintscript-helper rm_conffile /etc/initramfs-tools/scripts/init-top/check-avx2 0.0.3-1~ -- "$@"
MAINTSCRIPT
done
chmod 755 "$stage_dir/DEBIAN/"{preinst,postinst,postrm}

dpkg-deb --build --root-owner-group "$stage_dir" "$build_dir/hcvl-framework_${PACKAGE_VERSION}_${TARGET_ARCH}.deb"
