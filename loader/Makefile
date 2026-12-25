# Needs KOS_BASE (tools/kos/environ.sh); run through the top Makefile.
KIT ?= $(abspath ../kit)
DAT ?= captures/flat/ausfache.dat
OBJS = main.o handoff.o gd.o shim_blob.o bios_data.o
CFLAGS += -I../shims/include -I../build $(DEFS)
include $(KIT)/loader/rules.mk
../build/bios_data.bin: ../scripts/make_bios_data.py ../bios/naomi.zip ../tools/ram-snapshot.bin
	mkdir -p ../build
	python3 ../scripts/make_bios_data.py ../bios/naomi.zip ../tools/ram-snapshot.bin $@
main.o: ../build/patch_table.h ../shims/include/shim_iface.h
../build/patch_table.h: ../scripts/reloc_patchset.json ../scripts/port_def.py ../shims/src/mtramp.S
