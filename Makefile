# _____     ___ ____     ___ ____
#  ____|   |    ____|   |        | |____|
# |     ___|   |____ ___|    ____| |    \    PS2DEV Open Source Project.
#-----------------------------------------------------------------------
# Copyright 2001-2004, ps2dev - http://www.ps2dev.org
# Licenced under Academic Free License version 2.0
# Review ps2sdk README & LICENSE files for further details.

# SPDX-License-Identifier: MIT

EE_BIN = scosdsys.unp.elf
EE_BIN_PKD = scosdsys.elf
EE_OBJS = simple_loader.o osdsys_info_bin.o ldrsrc_bin.o
EE_INCS += -I.
EE_LIBS = -lc -ldebug -lpatches -liopreboot
BIN2C = bin2c

all: $(EE_BIN_PKD)

$(EE_BIN_PKD): $(EE_BIN)
	ps2-packer $< $@

clean:
	rm -f $(EE_BIN) $(EE_OBJS) $(EE_BIN_PKD)
	rm -f ldrsrc_bin.c osdsys_info_bin.c
	$(MAKE) -C ldrsrc clean

run: $(EE_BIN)
	ps2client execee host:$(EE_BIN)

reset:
	ps2client reset

ldrsrc/ldrsrc.bin: ldrsrc
	$(MAKE) -C $<

ldrsrc_bin.c: ldrsrc/ldrsrc.bin
	$(BIN2C) $< $@ ldrsrc

osdsys_info_bin.c: convert_rom_rsrc.py
	python3 convert_rom_rsrc.py

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
