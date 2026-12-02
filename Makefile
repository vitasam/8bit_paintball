# 8-bit Paintball - top-level Makefile
#
#   make                  build the game for PLATFORM (default: mpf2)
#   make wav              also the tape image (MPF-II)
#   make PLATFORM=apple2  the Apple II disk image build/apple2/game.dsk
#   make clean            remove build/
#
# Each platform's Makefile is run from the repo root and builds into
# build/<PLATFORM>/.

PLATFORM ?= mpf2

.PHONY: all wav clean

all wav:
	$(MAKE) -f platforms/$(PLATFORM)/Makefile $@

clean:
	rm -rf build
