/* Address map of the port: single source for the shim (freestanding), the loader (KOS) and
 * scripts/build_patch_table.py, which parses the #defines. Names and layout follow the kit's
 * contract (kit/README.md §1) and senkosp2dreamcast's header. Evidence: docs/kb/boot-binary.md. */
#ifndef SHIM_IFACE_H
#define SHIM_IFACE_H

#define SHIM_BASE       0x8c010000
#define SHIM_CODE_MAX   0x00004000  /* 16 KB code+rodata+data+bss (kit shim.ld asserts it) */
#define SHIM_END        0x8c018000  /* exclusive: BIOS blob home */

/* Fixed blocks, accessed through P2 */
#define SHIM_ERR        (SHIM_BASE + 0x4000)  /* u32[4]: code, a, b, magic */
#define G1_MIRROR       (SHIM_BASE + 0x4800)  /* 0x800: stands in for 0x5f7000-0x5f77ff */
#define MAPLE_MIRROR    (SHIM_BASE + 0x5000)  /* 0x100: stands in for 0x5f6c00-0x5f6cff */
#define MAPLE_MIRROR_LEN 0x100
#define MAPLE_TX        (SHIM_BASE + 0x5100)
#define MAPLE_RX        (SHIM_BASE + 0x5140)
#define SHIM_STATE      (SHIM_BASE + 0x5200)  /* u32[8] */
#define SHIM_BOUNCE     (SHIM_BASE + 0x5800)  /* one 2048-byte sector */
#define GD_STACK_BOTTOM (SHIM_BASE + 0x6000)
#define GD_STACK_TOP    (SHIM_BASE + 0x8000)  /* = SHIM_END */

/* SHIM_STATE words */
#define SHIM_STATE_GD_BACKEND   1   /* 0 raw ATA, 1 BIOS syscall (DreamShell isoldr) */
#define SHIM_STATE_LAYOUT_VALID 2   /* 1: words 3-6 are staged; else layouts.h defaults */
#define SHIM_STATE_PAD_CUSTOM   3
#define SHIM_STATE_STICK_CUSTOM 5
#define SHIM_STATE_LAYOUT_WORD(cls, port) (SHIM_STATE_PAD_CUSTOM + 2 * (cls) + (port))
#define GD_STACK_CANARY 0x57ac6a2d

/* BIOS-derived blocks the loader places (boot-binary.md §4). Kernel slice at RAM 0x600-0x3800:
 * A from a RAM dump, B zero, C from BIOS ROM 0x800. build/bios_data.bin = blob, A, B, C. */
#define KERNEL_DST      0x8c000600
#define KERNEL_A_LEN    0x00000200
#define KERNEL_B_LEN    0x00000800
#define KERNEL_C_LEN    0x00002800
#define KERNEL_TOTAL_LEN (KERNEL_A_LEN + KERNEL_B_LEN + KERNEL_C_LEN)
#define BIOS60000_DST   0x8c018000
#define BIOS60000_LEN   0x7000
#define BIOS_DATA_60000_OFF 0
#define BIOS_DATA_KERNEL_A_OFF (BIOS_DATA_60000_OFF + BIOS60000_LEN)
#define BIOS_DATA_KERNEL_B_OFF (BIOS_DATA_KERNEL_A_OFF + KERNEL_A_LEN)
#define BIOS_DATA_KERNEL_C_OFF (BIOS_DATA_KERNEL_B_OFF + KERNEL_B_LEN)
#define BIOS_DATA_TOTAL        (BIOS_DATA_KERNEL_C_OFF + KERNEL_C_LEN)

/* Game image (game.md §Parsed .dat header). The test program at cart 0x400000 is never loaded;
 * TEST_DAT_OFF only marks the boundary for the kit's patch generator. */
#define GAME_LOAD_ADDR  0x8c020000
#define GAME_ENTRY      0x8c021000
#define MAIN_DAT_OFF    0x00000000
#define MAIN_LEN        0x00100000
#define TEST_DAT_OFF    0x00400000

#define STAGING_ADDR    0x8cd00000

/* Backup-SRAM twin (boot-binary.md §6): must start zeroed. The heap top (0x8cfe0000) and these
 * addresses are written into the game by scripts/reloc_patchset.json. */
#define SRAM_TWIN       0x8cfee000
#define SRAM_TWIN_LEN   0x00002000

/* Disc geometry: GDI = kit make_gdi.py, CDI = kit make_cdi.py (-DCART_FAD=15372) */
#ifndef CART_FAD
#define CART_FAD        320150
#endif
#define CART_SIZE       0x08000000
#define BLOB_FAD        (CART_FAD + CART_SIZE / 2048)
#if CART_FAD == 320150
#define LOADER_FAD      450150
#elif CART_FAD == 15372
#define LOADER_FAD      13644
#endif
#define LOADER_SECS     1728

/* Prefetch ring (kit gd.c), taken from the bottom of the heap. Off until the first boots are
 * proven; turning it on also needs the heap-base word patched. */
#define PF_RING_BASE      0x8c19e8c0
#define PF_RING_SZ        0x00010000
#define PF_HEAP_BASE_WORD 0x8c0bf9a8
#define PF_HEAP_BASE_NEW  0x8c1ae8c0
#ifndef SHIM_PREFETCH
#define SHIM_PREFETCH 0
#endif
#ifndef SHIM_PF_VERIFY
#define SHIM_PF_VERIFY 0
#endif

#define P2ADDR(a)       ((a) | 0xa0000000)
#ifndef HOST_TEST
#define P2(a)           ((volatile unsigned int *)P2ADDR(a))
#endif

#ifndef SHIM_HUD
#define SHIM_HUD 0
#endif
#ifndef SHIM_GD_DIAG
#define SHIM_GD_DIAG 0
#endif

#endif
