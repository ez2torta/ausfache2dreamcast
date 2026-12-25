KIT ?= $(abspath ../kit)
DAT ?= captures/flat/ausfache.dat
INC = -Iinclude -Isrc
SRCS = src/main.c $(KIT)/shims/src/scif.c src/util.c $(KIT)/shims/src/gd.c $(KIT)/shims/src/gd_sys.c \
       $(KIT)/shims/src/gd_testsrv.c src/cart.c $(KIT)/shims/src/maple.c $(KIT)/shims/src/jvs.c \
       src/mtramp.S $(KIT)/shims/src/gdstack.S $(B)/port/mie_blobs.c
include $(KIT)/shims/rules.mk
$(B)/shim.elf: include/shim_iface.h src/layouts.h
# The kit's generator takes a 16-byte settings record; this game's has 28 (docs/kb/input-map.md).
$(B)/port/mie_blobs.c: ../scripts/gen_mie_port.py ../scripts/menu_def.py ../scripts/port_def.py \
                       $(KIT)/scripts/gen_mie_blobs.py include/shim_iface.h ../$(DAT)
	mkdir -p $(B)/port
	cd .. && python3 scripts/gen_mie_port.py --dat $(DAT) --out shims/$(B)/port

.PHONY: test
test: shim-tests $(B)/port/mie_blobs.c
	cc -DHOST_TEST -Wall -Iinclude -I$(KIT)/shims/src -Isrc -o $(B)/test_layouts test/test_layouts.c && $(B)/test_layouts
	cc -DHOST_TEST -Wall -Iinclude -I$(KIT)/shims/src -I$(KIT)/loader -Isrc -o $(B)/test_menu test/test_menu.c $(KIT)/loader/naomi_crc.c $(B)/port/mie_blobs.c && $(B)/test_menu
../$(DAT):
	$(error ../$(DAT) missing -- docs/kb/tooling.md: scripts/build_flat.py)
