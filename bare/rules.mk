# How to build CambZ with BrandySource's compilers and C library. bare/Makefile runs this in BrandySource's directory.
#
# Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.

include Makefile

BARE_OBJS := $(patsubst $(CAMBZ_ROOT)/src/%.c, $(CAMBZ_OUTPUT)/%.o, $(wildcard $(CAMBZ_ROOT)/src/*.c)) $(CAMBZ_OUTPUT)/bare.o
# CambZ is K&R C for a compiler whose characters are unsigned
BARE_FLAGS = -include $(CAMBZ_ROOT)/bare/bare.h -I$(CAMBZ_ROOT)/src -Iinclude $(ARCH_INCLUDES) -Ilibc/include \
	-std=gnu89 -funsigned-char $(BYTE_STRUCTURES)

.PHONY: cambz-bare-program cambz-bare-disc cambz-bare-check
cambz-bare-program: $(CAMBZ_OUTPUT)/CAMBZ

$(CAMBZ_OUTPUT)/CAMBZ: $(B)/arch/crt0.o $(BARE_OBJS) $(LIB_OBJS) $(DIV0_OBJ)
	$(call link_program,$(PROGRAM_BASE))

$(BARE_OBJS): arch/$(CPU)/arch.mk $(OWN_COMPILER) $(CAMBZ_ROOT)/bare/rules.mk

$(CAMBZ_OUTPUT)/bare.o: $(CAMBZ_ROOT)/bare/bare.c
	@mkdir -p $(@D)
	$(call compile,$(BARE_FLAGS) -Wno-return-type -Wno-unused)

$(CAMBZ_OUTPUT)/%.o: $(CAMBZ_ROOT)/src/%.c
	@mkdir -p $(@D)
	$(call compile,$(BARE_FLAGS) -w)

cambz-bare-disc: $(CAMBZ_OUTPUT)/CAMBZ $(SHARED)/venv/.pillow
	$(SHARED)/venv/bin/python $(CAMBZ_ROOT)/bare/make_disc.py $(CAMBZ_OUTPUT)/cambz.dat \
		$<,GAMES.CAMBZ,$(DISC_ADDRESS),$(DISC_ADDRESS)

cambz-bare-check: cambz-bare-disc master $(if $(ROM_CPU), rom)
	$(PYTHON) $(CAMBZ_ROOT)/bare/check.py $(CAMBZ_OUTPUT) $(DISC_ADDRESS)

-include $(BARE_OBJS:.o=.d)
