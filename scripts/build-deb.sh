#!/usr/bin/env bash

# SPDX-License-Identifier: BSD-3-Clause
# Copyright 2025-2026 <Nitrux Latinoamericana S.C. <hello@nxos.org>>

set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$repo_root"
PACKAGE_VERSION="${PACKAGE_VERSION:?PACKAGE_VERSION must be supplied by CI}"
TARGET_ARCH="${TARGET_ARCH:-$(dpkg --print-architecture)}"

source_dir="$repo_root"

# MauiKit software MUST be built with CMake and ECM; NEVER use Meson.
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

# Use the same control files and upgrade scripts as the Debian source package.
dh_install -P"$stage_dir"
dh_installdocs -P"$stage_dir"
dh_installchangelogs -P"$stage_dir"
dh_installdeb -P"$stage_dir"
dh_shlibdeps -P"$stage_dir"
dh_gencontrol -P"$stage_dir" -- -v"$PACKAGE_VERSION"

dpkg-deb --build --root-owner-group "$stage_dir" "$build_dir/hcvl-framework_${PACKAGE_VERSION}_${TARGET_ARCH}.deb"
