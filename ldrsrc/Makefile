
# SPDX-License-Identifier: MIT

EE_LDRSRC_BIN = ldrsrc.bin
EE_LDRSRC_ELF = ldrsrc.elf
EE_OBJS = ldrsrc.o

# Enable debug colors?
LOADER_ENABLE_DEBUG_COLORS ?= 0

EE_LIBS += -lc_nano -lkernel
EE_INCS += -I..
EE_CFLAGS += -mno-gpopt

EE_LINKFILE ?= linkfile

ifneq (x$(LOADER_ENABLE_DEBUG_COLORS), x0)
EE_CFLAGS += -DLOADER_ENABLE_DEBUG_COLORS
endif

$(EE_LDRSRC_BIN): $(EE_LDRSRC_ELF)
	$(DIR_GUARD)
	$(EE_OBJCOPY) -Obinary $< $@

clean:
	rm -f -r $(EE_OBJS) $(EE_LDRSRC_ELF) $(EE_LDRSRC_BIN)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal

$(EE_LDRSRC_ELF): $(EE_OBJS) $(EE_LIB_ARCHIVES)
	$(DIR_GUARD)
	$(EE_CC) $(EE_CFLAGS) -o $@ $^ -nostdlib -nostartfiles -T$(EE_LINKFILE) -s $(EE_LIBS) $(EE_LIB_ARCHIVES)
