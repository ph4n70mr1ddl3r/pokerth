#!/bin/bash
# Clean rebuild helper: reset the ./build directory, copy TLS certs and
# game data into it, and create the data symlink expected by the client/server.
set -e

# Remove previous build artifacts
rm -rf ./build/*.a
rm -rf ./build/Make*
rm -rf ./build/src
rm -rf ./build/pokerth_*
rm -rf ./build/.lupdate
rm -rf ./build/.ninja*
rm -rf ./build/build.ninja
rm -rf ./build/.qt
rm -rf ./build/CMake*
rm -rf ./build/cmake_*
rm -rf ./build/bin/*
rm -rf ./build/.cmake
rm -rf ./build/deploy

# Copy TLS certs into build root (server expects tls/server.crt relative to cwd)
mkdir -p ./build/share/pokerth
if [ ! -f tls/server.key ] || [ ! -f tls/server.crt ]; then
    ./tls/generate-certs.sh
fi
cp -r tls/ ./build/
cp -r data ./build/share/pokerth/

# Create bin directory and data symlink.
# The symlink target is relative to the link's directory (build/bin),
# so it must be ../share/pokerth/data.
mkdir -p ./build/bin
ln -sfn ../share/pokerth/data ./build/bin/data
