#!/bin/bash
# PokerTH Client 2 - Run second client instance

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
CLIENT_BIN="${BUILD_DIR}/bin/pokerth_client"

# Use separate directories for this instance
export HOME="${SCRIPT_DIR}/.pokerth_client2"
export XDG_CONFIG_HOME="${HOME}/.config"
export XDG_CACHE_HOME="${HOME}/.cache"
export TMPDIR="${HOME}/.tmp"

# Ensure required directories exist (must be done before copying config)
mkdir -p "${XDG_CONFIG_HOME}"
mkdir -p "${XDG_CONFIG_HOME}/.pokerth"
mkdir -p "${XDG_CACHE_HOME}/.pokerth"
mkdir -p "${TMPDIR}"

# Copy/symlink data files
if [ ! -d "${BUILD_DIR}/share/pokerth/data/gfx" ]; then
    echo "Error: ${BUILD_DIR}/share/pokerth/data/gfx not found."
    echo "The graphics data must be copied into the build directory first"
    echo "(see AGENTS.md / BUILD_GUIDE.md, section 'Data Setup'):"
    echo "  mkdir -p ./build/share/pokerth && cp -r data ./build/share/pokerth/"
    exit 1
fi
mkdir -p "${XDG_CONFIG_HOME}/.pokerth/data"
if [ ! -e "${XDG_CONFIG_HOME}/.pokerth/data/gfx" ]; then
    ln -s "${BUILD_DIR}/share/pokerth/data/gfx" "${XDG_CONFIG_HOME}/.pokerth/data/gfx"
fi

echo "=== Starting PokerTH Client 2 ==="
echo "HOME: ${HOME}"
echo ""

cd "${BUILD_DIR}"
"$CLIENT_BIN" "$@"
