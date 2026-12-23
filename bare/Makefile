# CambZ for a bare co-processor of a BBC Micro, without Panos: see bare/README.md
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
#
#   make -C bare                build/bare/ns32016/CAMBZ, for the 32016 with its 32081
#   make -C bare CPU=m68kfpu    for a 68020 or 68030 with a 68881 or 68882
#   make -C bare disc           cambz.dat beside it, a hard disc with CambZ and the games; keeps your own files
#   make -C bare check          the transcripts, and some playing, in the Beebium emulator
#
# The compiler's options, the C library and what drives the emulator are BrandySource's.

CPU ?= ns32016
BRANDYSOURCE ?= ../../BrandySource
OUTPUT := $(abspath ../build/bare)/$(CPU)

.PHONY: program disc check
program disc check:
	@test -d $(BRANDYSOURCE)/arch/$(CPU) || { echo "BRANDYSOURCE=$(BRANDYSOURCE) has no arch/$(CPU)" >&2; exit 1; }
	$(MAKE) --no-print-directory -C $(BRANDYSOURCE) -f $(abspath rules.mk) CPU=$(CPU) CAMBZ_ROOT=$(abspath ..) \
		CAMBZ_OUTPUT=$(OUTPUT) cambz-bare-$@
