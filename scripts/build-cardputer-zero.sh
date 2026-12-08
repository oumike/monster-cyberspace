#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Builds the Linux targets (docs/superpowers/specs/2026-11-16-cyberspace-cardputer-zero-design.md §9):
#   scripts/build-cardputer-zero.sh          the CardputerZero (aarch64) in linux/docker's container
#   scripts/build-cardputer-zero.sh --sim    the SDL2 desktop simulator, on this machine
#   scripts/build-cardputer-zero.sh --deb    the CardputerZero, packaged into dist/ as a .deb
#   scripts/build-cardputer-zero.sh --install USER@HOST   --deb, then installed on that device over SSH
# Options:
#   --fake    the demo build (RC_FAKE_API: scripted, no network; never release)
#   --clean   start from an empty build directory
# Output: linux/build/<cp0|sim>[-fake]/monster-cyberspace, and with --deb
#   dist/monster-cyberspace-cardputer-zero-<tag>_arm64.deb (tag from VERSION)
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR/../linux"

TARGET=cp0
FAKE=false
CLEAN=false
DEB=false
INSTALL_HOST=""

usage() { sed -n '3,12s/^# \{0,1\}//p' "$SCRIPT_DIR/$(basename "$0")"; }

while [ $# -gt 0 ]; do
	case "$1" in
		--sim) TARGET=sim ;;
		--fake) FAKE=true ;;
		--clean) CLEAN=true ;;
		--deb) DEB=true ;;
		--install)
			[ $# -ge 2 ] || { echo "--install needs USER@HOST"; usage; exit 1; }
			DEB=true; INSTALL_HOST="$2"; shift ;;
		-h|--help) usage; exit 0 ;;
		*) echo "Unknown option: $1"; usage; exit 1 ;;
	esac
	shift
done

if $DEB && { [ "$TARGET" = sim ] || $FAKE; }; then
	echo "--deb packages the CardputerZero build only (not --sim or --fake)."; exit 1
fi

BUILD_DIR="build/$TARGET"
CONFIGURE=(cmake --preset "$TARGET")
if $FAKE; then
	BUILD_DIR="build/$TARGET-fake"
	CONFIGURE+=(-B "$BUILD_DIR" -DMC_FAKE_API=ON)
fi
$CLEAN && rm -rf "$BUILD_DIR"

if [ "$TARGET" = sim ]; then
	nice "${CONFIGURE[@]}"
	nice cmake --build "$BUILD_DIR"
else
	IMAGE=monster-cyberspace-cp0-build
	docker build --quiet --platform linux/arm64 -t "$IMAGE" docker >/dev/null
	docker run --rm --platform linux/arm64 \
		--user "$(id -u):$(id -g)" -e HOME=/tmp \
		-v "$PWD/..:/work" -w /work/linux \
		"$IMAGE" sh -c "nice ${CONFIGURE[*]} && nice cmake --build $BUILD_DIR$($DEB && echo " && cd $BUILD_DIR && rm -f ./*.deb && cpack -G DEB")"
fi

echo "Built linux/$BUILD_DIR/monster-cyberspace (and monster-cyberspace-gtk where GTK 3 is installed)"
if $DEB; then
	mkdir -p ../dist
	for deb in "$BUILD_DIR"/monster-cyberspace-cardputer-zero-*_arm64.deb; do
		cp "$deb" ../dist/
		echo "Packaged dist/$(basename "$deb")"
	done
fi

if [ -n "$INSTALL_HOST" ]; then
	debs=("$BUILD_DIR"/monster-cyberspace-cardputer-zero-*_arm64.deb)
	deb="$(basename "${debs[0]}")"
	# Piped over ssh: the device may have no SFTP server for scp.
	ssh "$INSTALL_HOST" "cat > /tmp/$deb" <"${debs[0]}"
	ssh "$INSTALL_HOST" "sudo apt-get install -y --reinstall /tmp/$deb; status=\$?; rm -f /tmp/$deb; exit \$status"
	echo "Installed $deb on $INSTALL_HOST"
fi
