#!/bin/bash
# Create a Windows release package from the CMake build output.
# Usage: ./win_create_release.sh <version> <sf-dir-version>
if [[ -n "$1" && -n "$2" ]] ; then

        if [ ! -f "build/bin/pokerth_client.exe" ]; then
                echo "ERROR: build/bin/pokerth_client.exe not found. Please build the client first."
                echo "Build with: cmake --build ./build --target pokerth_client"
                exit 1
        fi
        rm -rf "./PokerTH-$1*"
        mkdir "./PokerTH-$1"
        cp build/bin/pokerth_client.exe "./PokerTH-$1/"
        cp -R ./data "./PokerTH-$1/"
        zip -r "PokerTH-$1-windows.zip" "./PokerTH-$1"
        echo "Created: PokerTH-$1-windows.zip"
        echo "Note: The old Bitrock installer build step has been removed (obsolete)."
        echo "Upload manually: scp PokerTH-$1-windows.zip user,project@frs.sourceforge.net:/home/frs/project/p/po/pokerth/pokerth/$2/"
else
echo "Please use 'win_create_release.sh version sf-dir-version'"
fi
