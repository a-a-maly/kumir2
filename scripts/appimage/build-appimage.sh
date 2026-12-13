#!/usr/bin/env bash
# Builds a self-contained AppImage for Kumir 2.
#
# Requirements:
#   - cmake, ninja, Qt 6 and KF6 TextEditor development packages
#   - linuxdeploy, linuxdeploy-plugin-qt and appimagetool AppImages in $TOOLS_DIR
#
# Usage:
#   scripts/appimage/build-appimage.sh [build-dir]
#
# Environment:
#   TOOLS_DIR   directory with the AppImage build tools
#   OUTPUT      output file name (default: Kumir2-x86_64.AppImage)

set -euo pipefail

root="$(cd "$(dirname "$0")/../.." && pwd)"
build_dir="${1:-${root}/build-release}"
tools_dir="${TOOLS_DIR:-${root}/build/appimage-tools}"
output="${OUTPUT:-Kumir2-x86_64.AppImage}"

appdir="${build_dir}/AppDir"
appimagetool="${tools_dir}/appimagetool-x86_64.AppImage"
linuxdeploy="${tools_dir}/linuxdeploy-x86_64.AppImage"
qt_plugin="${tools_dir}/linuxdeploy-plugin-qt-x86_64.AppImage"

for tool in "${appimagetool}" "${linuxdeploy}" "${qt_plugin}"; do
	if [ ! -x "${tool}" ]; then
		echo "Missing executable: ${tool}" >&2
		echo "Set TOOLS_DIR or place the tools in ${tools_dir}" >&2
		exit 1
	fi
done

cmake -S "${root}" -B "${build_dir}" -G Ninja \
	-DUSE_QT=6 \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_INSTALL_PREFIX=/usr

ninja -C "${build_dir}"

rm -rf "${appdir}"
DESTDIR="${appdir}" cmake --install "${build_dir}" --prefix /usr

if [ -z "${QMAKE:-}" ]; then
	for candidate in qmake6 qmake /usr/lib/qt6/bin/qmake /usr/lib64/qt6/bin/qmake; do
		if command -v "${candidate}" >/dev/null 2>&1; then
			export QMAKE="${candidate}"
			break
		fi
	done
fi

export EXTRA_QT_MODULES="${EXTRA_QT_MODULES:-Core;Gui;Widgets;Network;PrintSupport;Svg;Xml;DBus;Concurrent}"
export EXTRA_QT_PLUGINS="${EXTRA_QT_PLUGINS:-styles;platformthemes;imageformats;iconengines;generic;tls;wayland-decoration-client;wayland-graphics-integration-client;wayland-shell-integration}"
export EXTRA_PLATFORM_PLUGINS="${EXTRA_PLATFORM_PLUGINS:-libqxcb.so;libqwayland.so;libqoffscreen.so;libqminimal.so}"
export NO_STRIP="${NO_STRIP:-1}"
export LINUXDEPLOY_PLUGIN_QT="${qt_plugin}"

"${linuxdeploy}" \
	--appdir "${appdir}" \
	--desktop-file "${root}/packaging/appimage/kumir2-ide.desktop" \
	--icon-file "${root}/app_icons/linux/hicolor/scalable/apps/kumir2-ide.svg" \
	--plugin qt

ARCH=x86_64 "${appimagetool}" "${appdir}" "${root}/${output}"
echo "Built ${root}/${output}"
