#!/bin/bash
# Create a source release tarball from the local git tree.
# Usage: ./src_create_release.sh version sf-dir-version (git-rev)
if [[ -n "$1" && -n "$2"  ]] ; then

	rm -f "PokerTH-$1-src.tar.bz2"
	rm -rf "PokerTH-$1-src"
	mkdir "PokerTH-$1-src"
	cd "PokerTH-$1-src"
	
	# CHECKOUT PokerTH SOURCECODE
	if [[ -n "$3" ]] ; then
	  git clone https://github.com/pokerth/pokerth.git . -b "$3"
	else
	  git clone https://github.com/pokerth/pokerth.git .
	fi

	# CLEAN SOURCES
	find . -type d -name .git -exec rm -rf {} \;
	find . -type f -name .directory -exec rm -rf {} \;
	find . -type f -name '*~' -exec rm -rf {} \;
	rm -rf debug
	rm -rf mocs
	rm -rf obj
	rm -rf old
	rm -rf qtc-gdbmacros
	rm -rf release
	rm -rf uics
	rm -rf bin
	rm -rf lib	

	cd ..
	tar -cvjf "PokerTH-$1-src.tar.bz2" "PokerTH-$1-src/"
	md5sum "PokerTH-$1-src.tar.bz2"
	echo "Upload manually: scp PokerTH-$1-src.tar.bz2 user,project@frs.sourceforge.net:/home/frs/project/p/po/pokerth/pokerth/$2/"
	rm -f "PokerTH-$1-src.tar.bz2"
	rm -rf "PokerTH-$1-src"

else
echo "Please use 'src_create_release.sh version sf-dir-version (git-rev)'"
fi