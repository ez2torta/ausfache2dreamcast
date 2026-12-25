/* 1ST_READ.BIN: loads the game's boot program from the disc, patches it, and starts it.
 * Flow and staging rules follow senkosp2dreamcast loader/main.c (MIT, (c) 2026 CaptainKoffski).
 *
 * KOS links this program at 0x8c010000, over the final homes of the shim, the BIOS blob and the
 * game. So every piece is assembled high in RAM, and only the kit's handoff stub (relocated,
 * uncached) moves them into place, after the loader is dead. */
#include <kos.h>
#include "shim_iface.h"
#include "patch_table.h"
#include "textmenu.h"

extern uint8 shim_bin[], shim_bin_end[], bios_data[], handoff_end[];
extern void handoff(uint32 records_p2, uint32 entry);
extern int gd_read_fad(unsigned fad, void *dst, unsigned sectors);     /* kit gd.c, the shim's own driver */
extern unsigned int gd_last_err;

#define STAGE_SHIM      0x8ce80000u
#define STAGE_BLOB      0x8ce88000u
#define STAGE_KERNEL    0x8ce8f000u
#define STAGE_RECORDS   0x8ce93000u
#define HANDOFF_SCRATCH 0x8ce94000u
#define STAGE_ZERO      0x8ce96000u     /* SRAM_TWIN_LEN zeros */
#define SHIM_WINDOW     (SHIM_END - SHIM_BASE)
_Static_assert(STAGING_ADDR + MAIN_LEN <= STAGE_SHIM, "image overlaps staging");
_Static_assert(BIOS_DATA_TOTAL == 0xa200, "bios_data.bin layout");

/* Serial off by default: SD adapters for DreamShell share the serial pins. SERIAL=1 turns it on. */
#ifndef LOADER_SERIAL
#define LOADER_SERIAL 0
#endif
#if !LOADER_SERIAL
int dbgio_init(void) { return 0; }      /* overrides KOS's weak symbol */
#endif

static int row;
static void say(const char *s) {
    dbglog(DBG_INFO, "LOADER: %s\n", s);
    bfont_draw_str(vram_s + (60 + row++ * 26) * 640 + 40, 640, 1, s);
}
static void halt(const char *s) {
    dbglog(DBG_INFO, "LOADER HALT: %s\n", s);
    for (int i = 0; i < 640 * 480; i++) vram_s[i] = 0x8000;
    bfont_draw_str(vram_s + 100 * 640 + 20, 640, 1, s);
    for (;;) thd_sleep(1000);
}

#include "bootdebug.h"

static void apply_patches(uint8 *img) {
    for (unsigned i = 0; i < N_PATCHES_MAIN; i++) {
        const patch_t *p = &ausfache_patches_main[i];
        if (p->img != 0 || p->dat_off + p->len > MAIN_LEN || memcmp(img + p->dat_off, p->old, p->len)) {
            char m[64];
            snprintf(m, sizeof m, "PATCH %u MISMATCH @%08x", i, p->dat_off);
            halt(m);
        }
        memcpy(img + p->dat_off, p->neu, p->len);
    }
}

/* Everything the stub reads goes to RAM, one line at a time. Not dcache_purge_range: above 39936 bytes KOS
 * purges "the whole cache" through a dummy buffer, and with that the copy records were still not in RAM when
 * the stub read them (cache-emulating Flycast, docs/kb/console-boot.md). "memory": no store may move past. */
static void write_back(uint32 from, uint32 to) {
    for (from &= ~31u; from < to; from += 32) __asm__ volatile("ocbp @%0" : : "r"(from) : "memory");
}

int main(void) {
    vid_set_mode(DM_640x480, PM_RGB565);
    vid_clear(0, 0, 40);
    say("AKATSUKI BLITZKAMPF AUSF. ACHSE");
    say("loading...");
    debug_hello();

    uint8 *img = (uint8 *)STAGING_ADDR;
    const uint32 secs = MAIN_LEN / 2048;
    cdrom_reinit();
    for (uint32 n = 0; n < secs; n += 64)
        if (cdrom_read_sectors(img + n * 2048, CART_FAD + n, 64) != ERR_OK) halt("DISC READ FAILED");
    if (memcmp(img, "NAOMI", 5)) halt("GAME IMAGE NOT FOUND ON DISC");
    STEP("4 GAME PROGRAM READ");

    /* The game will read through the shim's raw ATA driver: prove it on the last sector now. */
    static uint8 raw[2048] __attribute__((aligned(32)));
    dcache_inval_range((uintptr_t)raw, sizeof raw);
    irq_mask_t old = irq_disable();
    int r = gd_read_fad(CART_FAD + secs - 1, raw, 1);
    irq_restore(old);
    if (r) {
        char m[64];
        snprintf(m, sizeof m, "RAW DISC READ FAILED r=%d e=%08x", r, gd_last_err);
        halt(m);
    }
    if (memcmp(raw, img + (secs - 1) * 2048, 2048)) halt("RAW DISC READ MISMATCH");
    STEP("5 RAW DRIVE READ OK");

    apply_patches(img);
    STEP("6 %u PATCHES APPLIED", (unsigned)N_PATCHES_MAIN);

    /* Shim window: code, then zeros for .bss, register mirrors, state and stack. Zeroed state means:
     * raw ATA backend, no cart DMA outstanding. The menu then fills in settings and button layouts. */
    uint32 len = (uint32)(shim_bin_end - shim_bin);
    if (len > SHIM_CODE_MAX) halt("SHIM TOO BIG");
    memcpy((void *)STAGE_SHIM, shim_bin, len);
    memset((void *)(STAGE_SHIM + len), 0, SHIM_WINDOW - len);
    *(uint32 *)(STAGE_SHIM + (GD_STACK_BOTTOM - SHIM_BASE)) = GD_STACK_CANARY;
    /* the shim serves the game's EEPROM from its MIE reply blob: a 4-byte header, then the 128-byte image */
    menu_run((unsigned char *)(STAGE_SHIM + (EEPROM_IMG_ADDR - SHIM_BASE) + 4), (unsigned *)(STAGE_SHIM + (SHIM_STATE - SHIM_BASE)));
    memcpy((void *)STAGE_BLOB, bios_data + BIOS_DATA_60000_OFF, BIOS60000_LEN);
    memcpy((void *)STAGE_KERNEL, bios_data + BIOS_DATA_KERNEL_A_OFF, KERNEL_TOTAL_LEN);
    memset((void *)STAGE_ZERO, 0, SRAM_TWIN_LEN);

    uint32 (*rec)[3] = (void *)STAGE_RECORDS;
    const uint32 list[][3] = {
        { STAGING_ADDR, GAME_LOAD_ADDR, MAIN_LEN },
        { STAGE_SHIM,   SHIM_BASE,      SHIM_WINDOW },
        { STAGE_KERNEL, KERNEL_DST,     KERNEL_TOTAL_LEN },
        { STAGE_BLOB,   BIOS60000_DST,  BIOS60000_LEN },
        { STAGE_ZERO,   SRAM_TWIN,      SRAM_TWIN_LEN },
    };
    unsigned n = sizeof list / sizeof list[0];
    for (unsigned i = 0; i < n; i++) {
        rec[i][0] = P2ADDR(list[i][0]); rec[i][1] = P2ADDR(list[i][1]); rec[i][2] = list[i][2];
    }
    rec[n][0] = rec[n][1] = rec[n][2] = 0;
    memcpy((void *)HANDOFF_SCRATCH, (void *)handoff, (uint32)(handoff_end - (uint8 *)handoff));
    dbglog(DBG_INFO, "LOADER: %u patches, shim %lu bytes, starting game\n", (unsigned)N_PATCHES_MAIN, (unsigned long)len);

    STEP("7 READY: NEXT THE LOADER HANDS OVER TO THE GAME");
    debug_hold();

    /* the stub reads through P2 and then invalidates the caches: write everything back first */
    write_back(STAGING_ADDR, STAGE_ZERO + SRAM_TWIN_LEN);
    irq_disable();
    *(volatile uint32 *)0xff000010 = 0;                     /* MMU off */
    *(volatile uint32 *)0xa05f8008 = 3; (void)*(volatile uint32 *)0xa05f8008;   /* TA/PVR reset */
    *(volatile uint32 *)0xa05f8008 = 0;
    *(volatile uint32 *)0xa05f6900 = 0xffffffff;            /* clear latched interrupts */
    *(volatile uint32 *)0xa05f690c = 0xffffffff;
    ((void (*)(uint32, uint32))P2ADDR(HANDOFF_SCRATCH))(P2ADDR(STAGE_RECORDS), GAME_ENTRY);
    return 0;
}
