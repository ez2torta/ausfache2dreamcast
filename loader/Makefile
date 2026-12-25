# Needs KOS_BASE (tools/kos/environ.sh); run through the top Makefile.
KIT ?= $(abspath ../kit)
DAT ?= captures/flat/ausfache.dat
OBJS = main.o textmenu.o naomi_crc.o handoff.o gd.o shim_blob.o bios_data.o
CFLAGS += -I../shims/include -I../build -I../shims/src -I$(KIT)/loader $(DEFS)
include $(KIT)/loader/rules.mk
../build/bios_data.bin: ../scripts/make_bios_data.py ../bios/naomi.zip ../tools/ram-snapshot.bin
	mkdir -p ../build
	python3 ../scripts/make_bios_data.py ../bios/naomi.zip ../tools/ram-snapshot.bin $@
main.o: ../build/patch_table.h ../shims/include/shim_iface.h
../build/patch_table.h: ../scripts/reloc_patchset.json ../scripts/port_def.py ../shims/src/mtramp.S
textmenu.o: textmenu.h textmenu_core.h ../shims/src/layouts.h ../shims/include/shim_iface.h
main.o: textmenu.h bootdebug.h
