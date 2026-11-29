# 8-bit Paintball - top-level Makefile
#
#   make                build the game for PLATFORM (default: mpf2)
#   make wav            also the tape image (MPF-II)
#   make clean          remove build/
#   make PLATFORM=mpf2  choose the platform: platforms/<PLATFORM>/Makefile
#
# Each platform's Makefile is run from the repo root and builds into
# build/<PLATFORM>/.

PLATFORM ?= mpf2

.PHONY: all wav clean

all wav:
	$(MAKE) -f platforms/$(PLATFORM)/Makefile $@

clean:
	rm -rf build
