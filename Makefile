# Build inside the toolchain container: AUSF_IMAGE=ausfache-kos docker/run.sh make cdi
#   SERIAL=1  loader and shim messages on the serial port      TRACE=1  also every disc read and pad change
# Everything under build/ contains game or BIOS bytes: never commit or upload it.
KIT := $(abspath kit)
export KIT
export PORT_ROOT := $(CURDIR)
export DAT := $(shell PORT_ROOT=$(CURDIR) python3 kit/scripts/kitpath.py port_def DAT)
$(if $(DAT),,$(error scripts/port_def.py: DAT missing (git submodule update --init?)))
ifeq ($(SERIAL),1)
DEFS += -DSHIM_SERIAL=1 -DLOADER_SERIAL=1
endif
# BOOT_DEBUG=1: every loader step on screen, coloured blocks at the top while the game starts (loader/bootdebug.h)
ifeq ($(BOOT_DEBUG),1)
DEFS += -DBOOT_DEBUG=1 -DSHIM_HUD=1
endif
ifeq ($(TRACE),1)
DEFS += -DSHIM_TRACE=1
endif
# MENU_SCRIPT=DARBS: press these in the menu by itself (loader/textmenu.c); emulator legs only, never ship
ifneq ($(MENU_SCRIPT),)
DEFS += -DMENU_SCRIPT=$(MENU_SCRIPT)
endif
ifeq ($(CDI),1)
DEFS += -DCART_FAD=15372
endif
export DEFS

.PHONY: shims loader objclean cdi gdi test
shims:
	$(MAKE) -C shims
loader: shims
	. tools/kos/environ.sh && $(MAKE) -C loader
objclean:
	$(MAKE) -C shims clean
	. tools/kos/environ.sh && $(MAKE) -C loader clean
# objects are rebuilt each time: the disc position is compiled in and differs between CDI and GDI
cdi:
	$(MAKE) objclean
	$(MAKE) loader CDI=1
	python3 $(KIT)/scripts/make_cdi.py
gdi:
	$(MAKE) objclean
	$(MAKE) loader
	python3 $(KIT)/scripts/make_gdi.py
test:
	$(MAKE) -C shims test
	python3 scripts/test_patch_table.py
