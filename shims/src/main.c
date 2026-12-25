/* Adapted from senkosp2dreamcast shims/src/main.c (MIT, (c) 2026 CaptainKoffski);
 * comments citing senkosp addresses, tasks or KB sections refer to that repo. */
#include "shim_iface.h"

void shim_mark(unsigned int slot, unsigned short color);   /* util.c */

/* RESET-PATCH target (docs/kb/phase4-conversion.md §Restart stub). The game's
 * restart stub FUN_8c0658b0 ends in `jmp @r1` with r1 loaded from pool
 * 0x8c0658e4 = 0x8dfff000 -- a Naomi-BIOS re-entry that is not there on a
 * Dreamcast. The generator rewrites that one pool word (both images) to point
 * here, so "restart" becomes a DC reboot: 0xa0000000 is the SH-4 reset vector
 * through P2, i.e. the start of the DC BIOS ROM, entered uncached exactly as
 * the CPU does out of reset. The stub's two preceding calls still run (a
 * memcpy into the unused fixed page 0x0dfff000 and an icache-flush-shaped
 * call) -- harmless leftovers on a path that reboots anyway; only the jump is
 * redirected, which is why patching the single pool word suffices.
 * slot15 white = the restart path was taken (visible for the frame or two
 * before the BIOS blanks the screen). */
/* SHIM_REBOOT_FREEZE (diagnostic builds only, default 0): instead of
 * rebooting, dump the caller's return address and a slice of its stack over
 * serial and spin. The reboot destroys the very evidence a reboot loop needs
 * -- log tail, HUD, RAM -- so this converts the loop into one readable halt.
 * Every 0x8c0xxxxx-looking word in the dump is a candidate saved PR, i.e. the
 * call chain that decided to restart. */
#ifndef SHIM_REBOOT_FREEZE
#define SHIM_REBOOT_FREEZE 0
#endif
void shim_reboot(void);
void shim_reboot(void) {
    shim_mark(15, 0xffff);
#if SHIM_REBOOT_FREEZE
    {
        void scif_puts(const char *); void scif_puthex(unsigned int);
        unsigned int sp; __asm__ volatile ("mov r15,%0" : "=r"(sp));
        scif_puts("SHIM REBOOT ra="); scif_puthex((unsigned int)__builtin_return_address(0));
        scif_puts(" sp="); scif_puthex(sp); scif_puts("\nSTACK");
        for (unsigned int i = 0; i < 64u; i++) {
            if ((i & 7u) == 0) { scif_puts("\n +"); scif_puthex(i * 4u); scif_puts(":"); }
            scif_puts(" "); scif_puthex(*(volatile unsigned int *)(sp + i * 4u));
        }
        scif_puts("\nFROZEN\n");
        for (;;) ;
    }
#endif
    ((void (*)(void))0xa0000000)();
}

/* ======================================================================
 * Maple/MIE service (Task 11) -- the shim half of the maple mirror.
 *
 * The patch table repoints every maple register constant in senkosp's image
 * into MAPLE_MIRROR (docs/kb/phase4-conversion.md §Maple-patch sites), so the
 * game's maple programming writes shim RAM instead of Dreamcast maple
 * registers, and its `SB_MDST reads 0` completion poll would spin forever.
 * Five mid-body detours (§MAPLE-BOOT-STRATEGY) land in src/mtramp.S, which
 * calls shim_maple_boot() below with every register preserved.
 *
 * What this file does per kick: walk the command list the game programmed
 * into mirror SB_MDSTAR exactly as real Holly does (§MIE-DESC, transcribed
 * from maple_DoDma, ../flycast4naomi2dreamcast/core/hw/maple/maple_if.cpp:
 * 198-360), synthesize each frame's reply into that frame's own recv address
 * with UNCACHED stores (it stands in for a DMA-to-RAM write), and clear the
 * mirror's SB_MDST so the poll exits. Synchronous where hardware is
 * asynchronous, which is strictly stronger: the reply is ready earlier and
 * nothing in either driver reads the maple-DMA interrupt (§MIE-DESC).
 * ====================================================================== */
typedef unsigned int u32;
typedef unsigned char u8;

void scif_puts(const char *); void scif_puthex(unsigned int);   /* src/scif.c */

#ifndef SHIM_TRACE
#define SHIM_TRACE 0            /* per-transaction serial; see cart.c */
#endif

/* MIE replies (kit/scripts/gen_mie_blobs.py -> shims/build/mie_blobs.c, generated:
 * Flycast emulator output + EEPROM derived from the ROM header and menu_def.py;
 * spec docs/superpowers/specs/2026-10-04-mie-blobs-generator-design.md).
 * Byte-identical to the capture-era blobs except the baked game area (Event ON). */
extern const unsigned char mie_sub01[];   extern const unsigned int mie_sub01_len;
extern const unsigned char mie_sub03[];   extern const unsigned int mie_sub03_len;
extern const unsigned char mie_sub13[];   extern const unsigned int mie_sub13_len;
extern const unsigned char mie_sub17[];   extern const unsigned int mie_sub17_len;
extern const unsigned char mie_sub21[];   extern const unsigned int mie_sub21_len;
extern const unsigned char mie_sub31[];   extern const unsigned int mie_sub31_len;
extern const unsigned char mie_sub33[];   extern const unsigned int mie_sub33_len;
extern const unsigned char mie_86empty[]; extern const unsigned int mie_86empty_len;
extern const unsigned char mie_jvsf1[];   extern const unsigned int mie_jvsf1_len;
extern const unsigned char mie_jvs10[];   extern const unsigned int mie_jvs10_len;
extern const unsigned char mie_jvs11[];   extern const unsigned int mie_jvs11_len;
extern const unsigned char mie_jvs12[];   extern const unsigned int mie_jvs12_len;
extern const unsigned char mie_jvs13[];   extern const unsigned int mie_jvs13_len;
extern const unsigned char mie_jvs14[];   extern const unsigned int mie_jvs14_len;
extern const unsigned char mie_jvsdflt[]; extern const unsigned int mie_jvsdflt_len;

/* Live pad path (Task 12): src/maple.c does the real DC GetCondition DMA and
 * returns the normalized pressed mask; src/jvs.c maps it to the JVS word and
 * owns the frame checksum. */
unsigned int  maple_getcond(unsigned int port);         /* src/maple.c */
unsigned      dc_to_jvs_word(unsigned dc_buttons, unsigned cls, unsigned word); /* src/jvs.c, controls-library plan */
unsigned      dc_to_jvs_test(unsigned dc_buttons, unsigned cls, unsigned word, unsigned *test_bit); /* src/jvs.c, Task 13 */
unsigned char jvs_checksum(const unsigned char *f);     /* src/jvs.c */
void *xmemcpy(void *, const void *, u32);               /* src/util.c */
extern u32 devinfo_caps[2];                              /* src/maple.c */
unsigned jvs_pick_class(unsigned caps);                 /* src/jvs.c, controls spec 2026-09-27 */
unsigned jvs_layout_word(unsigned valid, unsigned staged, unsigned cls); /* src/jvs.c */
int      dc_reset_combo(unsigned dc_buttons);           /* src/jvs.c */

/* Cold boot through the BIOS reset vector, exactly as KOS arch_reboot does
 * (tools/kos/kernel/arch/dreamcast/kernel/init.c:438-449: IRQs masked, then
 * call P2 0xa0000000). Not KOS arch_menu (BIOS-menu syscall): every BIOS
 * syscall is dead after handoff -- the Naomi kernel slice sits on the BIOS's
 * low RAM (kit/shims/src/gd.c header). Caller masks IRQs. */
static void __attribute__((noreturn)) cold_reboot(void) {
    ((void (*)(void))0xa0000000u)();
    __builtin_unreachable();
}

/* A+B+X+Y+Start. A warm boot back into the loader needs a snapshot of the BIOS RAM
 * (senkosp pad_reboot); until this port has a menu to return to, reboot the console. */
static void __attribute__((noreturn)) pad_reboot(void) {
    u32 sr; __asm__ volatile ("stc sr,%0" : "=r"(sr));
    __asm__ volatile ("ldc %0,sr" : : "r"((sr & 0xefffff0fu) | 0xf0u));
    cold_reboot();
}

#define MMIR(o) (*(volatile u32 *)P2ADDR(MAPLE_MIRROR + (o)))   /* mirror cell */
#define UW(a)   (*(volatile u32 *)P2ADDR(a))    /* DMA-source view: uncached */
#define UB(a)   (*(volatile u8  *)P2ADDR(a))

/* .data (non-zero) per house style -- the loader zero-fills the shim window,
 * so a .bss counter could not tell "never ran" from "ran zero times". */
u32 maple_count = 0x10000;      /* transactions serviced (+ sentinel) */
static u8 pending_jvs = 0xff;   /* last transmitted JVS cmd; 0xff = none */
static u8 odd_seen = 0x80;      /* bitmap of unmodelled cmds/subs met, once each */

static void put(u32 rcv, const unsigned char *b, u32 n) {
    volatile u8 *rx = (volatile u8 *)P2ADDR(rcv);
    while (n--) *rx++ = *b++;
}
static void put1(u32 rcv, u32 w) { *(volatile u32 *)P2ADDR(rcv) = w; }

/* ---- the steady per-frame input poll (sub 0x33) ------------------------- *
 * The captured blob IS senkosp's idle has-data frame, so the shim builds each
 * poll by copying it and overwriting only the live fields: the two player
 * words and the checksum they feed. Offsets and the checksum rule are pinned
 * in docs/kb/phase4-conversion.md §Input ABI / §TESTBIT-INJECT, re-derived
 * from the emitter:
 *   +0x1f  Test byte (bit 7)  -- left as captured (0x00) in NORMAL mode, no
 *          pad binding on this port for the live game (input-map.md §DC pad
 *          layout). In TEST mode (SHIM_STATE[0]==1, Task 13) P1's Start is
 *          remapped to it -- see dc_to_jvs_test() in src/jvs.c.
 *   +0x20  P1 buttons, hi then lo   (maple_jvs.cpp:2248, :2252 -- JVS_OUT of
 *   +0x22  P2 buttons, hi then lo    inputs[player]>>8 then inputs[player],
 *                                    once per player, big-endian on the wire)
 *   +0x25/+0x27 coin counters -- left as captured (free play, no coin binding)
 *   +0x3a  JVS checksum = sum(frame[0x1b..0x39]) & 0xff (maple_jvs.cpp:
 *          2487-2491: `for (i = 1; i < length; i++) calc_crc += buffer_out[i]`
 *          with buffer_out[0] = the 0xE0 sync at frame +0x1a).
 * Everything else -- both maple frame headers, the JVS sync/length/status, the
 * eight idle 0x8000 analog channels, and the trailing ack frame at +0x3c -- is
 * replayed byte-for-byte, which is what makes an idle-pad build byte-identical
 * to the captured idle frame (the equivalence check in the Task 12 report).
 *
 * TEST mode (Task 13, criterion 4): SHIM_STATE[0] is seeded by the loader's
 * boot combo (loader/main.c, Task 10). Only P1's word/branch changes -- P2
 * always takes the plain dc_to_jvs_word() path below, live in both modes -- and
 * the else-branch for P1 is untouched from Task 12, so a NORMAL boot (the
 * idle-frame equivalence assert's own regime) executes the exact same
 * instructions it always did. */
static void mie_poll(u32 rcv) {
    u8 f[68] = {0};                     /* = mie_sub33_len by capture; zeroed so
                                         * a short blob can never feed the
                                         * checksum uninitialized bytes */
    u32 n = mie_sub33_len, j1, j2;
    if (n > sizeof f) n = sizeof f;     /* bounded: never read past the blob */
    xmemcpy(f, mie_sub33, n);
    /* getcond FIRST (a success-after-dead poll refreshes devinfo_caps, Task 3),
     * then classify (pad / stick) and take that class's resolved word for the
     * port: the loader's staged one when it flagged SHIM_STATE_LAYOUT_VALID,
     * else the generated stock default (shim_iface.h). */
    u32 p1 = maple_getcond(0), p2 = maple_getcond(1);
    if (dc_reset_combo(p1) || dc_reset_combo(p2)) pad_reboot();  /* either pad, as retail */
#if SHIM_FAKE_COMBO
    /* Emulator-leg knob (FAKECOMBO=N, top Makefile): the fork can't inject
     * the combo, so fire the reset path after N polls (~60/s). Never ship. */
    { static u32 fake_n = 1; if (++fake_n > (u32)SHIM_FAKE_COMBO) pad_reboot(); }
#endif
    u32 valid = UW(SHIM_STATE + 4 * SHIM_STATE_LAYOUT_VALID);
    u32 k1 = jvs_pick_class(devinfo_caps[0]), k2 = jvs_pick_class(devinfo_caps[1]);
    u32 w1 = jvs_layout_word(valid, UW(SHIM_STATE + 4 * SHIM_STATE_LAYOUT_WORD(k1, 0)), k1);
    u32 w2 = jvs_layout_word(valid, UW(SHIM_STATE + 4 * SHIM_STATE_LAYOUT_WORD(k2, 1)), k2);
    if (UW(SHIM_STATE) == 1u) {         /* test boot: P1 Start->Test, A->Service
                                         * (rest of P1's layout word stays live) */
        unsigned test_bit;
        j1 = dc_to_jvs_test(p1, k1, w1, &test_bit);
        f[0x1f] = (u8)(test_bit ? 0x80 : 0x00);
    } else {
        j1 = dc_to_jvs_word(p1, k1, w1);    /* DC port A -> P1 */
    }
    j2 = dc_to_jvs_word(p2, k2, w2);        /* DC port B -> P2 (no pad -> 0 = idle) */
    f[0x20] = (u8)(j1 >> 8); f[0x21] = (u8)j1;
    f[0x22] = (u8)(j2 >> 8); f[0x23] = (u8)j2;
    f[0x3a] = jvs_checksum(f);
    if (SHIM_TRACE) {                   /* change-gated: one line per press */
        static u32 in_last = 0xffffffffu;
        u32 key = (j1 << 16) | j2;
        if (key != in_last) {
            /* hdrA/hdrB are the raw maple reply headers of the two
             * GetConditions (src/maple.c). Low byte 8 = DATATRF, i.e. the pad
             * answered; ffffffff = no device; 0 = the DMA never wrote the
             * buffer. Printed with every input change so an operator leg
             * reporting "button X does nothing" separates a dead transaction
             * from a wrong mapping without opening the cartlog. */
            extern u32 maple_hdr[2];
            in_last = key;
            scif_puts("IN p1=");  scif_puthex(j1);
            scif_puts(" p2=");    scif_puthex(j2);
            scif_puts(" crc=");   scif_puthex(f[0x3a]);
            scif_puts(" hdrA=");  scif_puthex(maple_hdr[0]);
            scif_puts(" hdrB=");  scif_puthex(maple_hdr[1]);
            scif_puts(" n=");     scif_puthex(maple_count & 0xffffu);
            scif_puts("\n");
        }
    }
    put(rcv, f, n);
}

/* ---- EEPROM ------------------------------------------------------------- *
 * The shim serves the baked image (the captured sub-0x03 reply: 4-byte maple
 * header + the 128-byte EEPROM, maple_jvs.cpp:1931-1940) out of a RAM copy, so
 * that a sub-0x0b write is visible to the next read. SESSION-ONLY: there is no
 * backing store on this port -- the EEPROM lives on the MIE, which does not
 * exist on a Dreamcast, and the shim has no VMU/flash writer -- so anything
 * changed in the game's own test menu holds until power-off and then reverts
 * to the baked image. Free play is baked in (image byte 9 = 0x1a =
 * menu_def.SYSTEM_COIN_SETTING 27 - 1, KB §Steady input), so the one setting the port depends on survives a reset regardless.
 *
 * Bytes 0x24..0x4B are DEFAULT_RECORD's game area (gen_mie_blobs.py game_area),
 * the same bytes loader/main.c pokes at boot. */
static u8 ee[132];                  /* 4-byte reply header + the 128-B image */
static u8 ee_state = 0xff;          /* 0xff = not yet loaded (.data sentinel) */
static void ee_load(void) {
    u32 n = mie_sub03_len;
    if (ee_state != 0xff) return;
    ee_state = 0;
    if (n > sizeof ee) n = sizeof ee;
    xmemcpy(ee, mie_sub03, n);
}

/* BaseMIE's JVSGetId body, verbatim: two frames, 28 + 20 bytes of a 56-byte
 * literal (maple_jvs.cpp:1391-1400). Only the first 48 bytes are ever sent. */
static const char mie_id48[48] __attribute__((nonstring)) =
    "315-6149    COPYRIGHT SEGA ENTERPRISES CO,LTD.  ";

/* MIE subcommand replies (maple frame cmd 0x86). `plen` is the frame's word
 * count: plen <= 1 means the frame carries NO payload, which Flycast answers
 * with a bare JVS ack before it ever looks at a subcommand byte
 * (`if (dma_count_in == 0) { reply(MDRS_JVSReply); return; }`,
 * maple_jvs.cpp:1758-1761) -- that is exactly the boot driver's site-D frame,
 * and the reason the capture logs its subcommand as "ff" (the logger reads
 * p_data[4], which is past the frame). */
static void mie_86(u32 desc, u32 rcv, u32 plen) {
    u32 sub;
    if (plen <= 1u) { put(rcv, mie_86empty, mie_86empty_len); return; }
    sub = UB(desc + 0x0c);
    /* Diagnostic: log every CHANGE of subcommand (and of the JVS command a
     * transmit carries). The boot enumeration is a short burst of distinct
     * subs, the steady state is a single repeated sub -- so change-gating
     * prints the whole handshake once and then goes quiet, which is exactly
     * the evidence a leg needs. Same trick as Cleopatra's `in_last`. */
    if (SHIM_TRACE) {
        static u32 last_key = 0xffffffffu;
        u32 key = (sub << 8) | (sub == 0x17 || sub == 0x19 || sub == 0x21
                                ? UB(desc + 0x14) : 0u);
        if (key != last_key) {
            last_key = key;
            scif_puts("MIE sub="); scif_puthex(key >> 8);
            scif_puts(" jvs=");    scif_puthex(key & 0xffu);
            scif_puts(" rcv=");    scif_puthex(rcv);
            scif_puts(" n=");      scif_puthex(maple_count & 0xffffu);
            scif_puts("\n");
        }
    }
    switch (sub) {
    case 0x17: case 0x19: case 0x21:        /* transmit: latch the JVS command */
        /* cmd = dma_buffer_in[8] = frame byte 12 = descriptor word 5
         * (maple_jvs.cpp:1783-1788, the `dma_count_in >= 8` branch). */
        pending_jvs = UB(desc + 0x14);
        if (sub == 0x21) put(rcv, mie_sub21, mie_sub21_len);
        else             put(rcv, mie_sub17, mie_sub17_len);
        break;
    case 0x15:                              /* receive: the enumeration reply */
        switch (pending_jvs) {
        case 0xf1: put(rcv, mie_jvsf1, mie_jvsf1_len); break;
        case 0x10: put(rcv, mie_jvs10, mie_jvs10_len); break;
        case 0x11: put(rcv, mie_jvs11, mie_jvs11_len); break;
        case 0x12: put(rcv, mie_jvs12, mie_jvs12_len); break;
        case 0x13: put(rcv, mie_jvs13, mie_jvs13_len); break;
        case 0x14: put(rcv, mie_jvs14, mie_jvs14_len); break;
        default:   put(rcv, mie_jvsdflt, mie_jvsdflt_len); break;
        }
        break;
    case 0x33: mie_poll(rcv); break;        /* per-frame poll: live DC pads */
    case 0x03:                              /* EEPROM read. `address` is a byte
                                             * offset (dma_buffer_in[1] % 128,
                                             * maple_jvs.cpp:1931-1940); the
                                             * declared word count is always
                                             * 0x20 but only 128-address bytes
                                             * are written. Every read in the
                                             * capture asks for 0. */
        {   u32 a = UB(desc + 0x0d) & 0x7fu;
            ee_load();
            put(rcv, ee, 4);
            put(rcv + 4, ee + 4 + a, 128u - a);
        }
        break;
    case 0x01: put(rcv, mie_sub01, mie_sub01_len); break;  /* ready ACK: fixed
                                             * `87 00 20 01 | 02 00 00 00`,
                                             * image-independent
                                             * (maple_jvs.cpp:1972-1978) */
    case 0x13: put(rcv, mie_sub13, mie_sub13_len); break;  /* store repeat req */
    case 0x31: put(rcv, mie_sub31, mie_sub31_len); break;  /* DIP switches */
    case 0x0b:                              /* EEPROM write. Payload, in
                                             * descriptor coordinates (Flycast's
                                             * dma_buffer_in = desc + 0x0c,
                                             * maple_jvs.cpp:1899-1908):
                                             * [+0x0d] byte address, [+0x0e]
                                             * size, [+0x10..] data. Both are
                                             * clamped exactly as the emitter
                                             * clamps them (address % 128, size
                                             * to the end of the image), so a
                                             * malformed frame cannot walk off
                                             * the 128-byte copy. The ack echoes
                                             * the image's first 4 bytes
                                             * (:1924-1927). */
        {   u32 a = UB(desc + 0x0d) & 0x7fu, n = UB(desc + 0x0e), k;
            ee_load();
            if (n > 128u - a) n = 128u - a;
            for (k = 0; k < n; k++) ee[4 + a + k] = UB(desc + 0x10 + k);
            put1(rcv, 0x01200087u);         /* `87 00 20 01`: reply(…, 1 word) */
            put(rcv + 4, ee + 4, 4);
            if (SHIM_TRACE) {
                scif_puts("EE WR a="); scif_puthex(a);
                scif_puts(" n=");      scif_puthex(n);
                scif_puts(" cn=");     scif_puthex(ee[4 + 9]);  /* coin setting */
                scif_puts("\n");
            }
        }
        break;
    default:
        put(rcv, mie_86empty, mie_86empty_len);
        if (!(odd_seen & 1u)) {             /* one-shot: an unmodelled sub is a
                                             * finding, not a silent ack */
            odd_seen |= 1u;
            shim_mark(21, 0xffe0);
            scif_puts("MIE odd sub="); scif_puthex(sub); scif_puts("\n");
        }
        break;
    }
}

/* One maple frame. `desc` points at the command block, `rcv` is its (already
 * range-checked) physical recv address. Non-MIE commands are answered exactly
 * as BaseMIE::RawDma does (maple_jvs.cpp:1291-1405) -- reply word =
 * resp | sender_in << 8 | reci_in << 16 | words << 24. */
static void maple_frame(u32 desc, u32 rcv, u32 plen, u32 bus) {
    u32 fh = UW(desc + 8);
    u32 cmd = fh & 0xffu, reci = (fh >> 8) & 0xffu, sender = (fh >> 16) & 0xffu;
    u32 echo = (sender << 8) | (reci << 16);
    u32 k;
    if (bus != 0u || reci != 0x20u) {       /* nothing else on a Naomi bus: the
                                             * MIE is the only device. Flycast
                                             * answers a missing device with the
                                             * no-response marker
                                             * (maple_if.cpp:315-320). */
        put1(rcv, 0xffffffffu);
        return;
    }
    /* Replies below that hardcode the `00 20` sender/recipient pair (the 0x80
     * and 0x82 cases) copy BaseMIE::reply()'s literal `w8(code); w8(0x00);
     * w8(0x20); w8(sizew)` -- it hardcodes them too. Safe here only because of
     * the gate above: the sole recipient that reaches this switch is 0x20, the
     * MIE, and its sender is the host (0). The `echo` form is used wherever
     * Flycast itself echoes (`resp | sender << 8 | reci << 16`). */
    switch (cmd) {
    case 0x01: put1(rcv, 0x05u | echo); break;   /* DeviceRequest -> status, 0 words */
    case 0x02: put1(rcv, 0x06u | echo); break;   /* AllStatusReq */
    case 0x03: case 0x04: put1(rcv, 0x07u | echo); break;   /* Reset/Kill */
    case 0x82:                                   /* JVSGetId: two frames */
        put1(rcv, 0x07200083u);
        put(rcv + 4, (const unsigned char *)mie_id48, 28);
        put1(rcv + 32, 0x05200083u);
        put(rcv + 36, (const unsigned char *)mie_id48 + 28, 20);
        break;
    case 0x80:                                   /* JVS firmware upload (Z80) */
        if (UB(desc + 0x0d) == 0xffu) {          /* finalize marker */
            put1(rcv, 0x00200007u);              /* 07 00 20 00 DeviceReply */
            break;
        }
        {   u32 sum = 0;
            for (k = 0; k < 0x1cu; k++) sum += UB(desc + 0x0c + k);
            put1(rcv, 0x01200080u);              /* 80 00 20 01 */
            put1(rcv + 4, sum & 0xffu);          /* the additive checksum */
            put1(rcv + 8, 0x00200007u);          /* 07 00 20 00 */
        }
        break;
    case 0x86: mie_86(desc, rcv, plen); break;
    default:
        put1(rcv, 0xffffffffu);
        if (!(odd_seen & 2u)) {
            odd_seen |= 2u;
            shim_mark(22, 0xffe0);
            scif_puts("MIE odd cmd="); scif_puthex(cmd); scif_puts("\n");
        }
        break;
    }
}

/* Walk the command list at mirror SB_MDSTAR and complete the transaction.
 * Header decode and the address arithmetic are maple_DoDma's, cell for cell
 * (maple_if.cpp:211-214 header_1, :209 recv addr, :325 next block, and the
 * one-word advance every non-START pattern takes, :340-357). */
static void maple_service(void) {
    u32 addr = MMIR(0x04) & 0x1fffffe0u;
    u32 i;
    /* The list base is game-controlled. Walk it only if it points at DC RAM:
     * a stale/garbage pointer would otherwise feed uncached reads to MMIO and
     * let the reply writes below spray registers or live code. */
    if (addr - 0x0c000000u >= 0x01000000u && !(odd_seen & 8u)) {
        odd_seen |= 8u;
        shim_mark(23, 0xf800);
        scif_puts("MIE skip list="); scif_puthex(addr);
        scif_puts(" n="); scif_puthex(maple_count & 0xffffu); scif_puts("\n");
    }
    if (addr - 0x0c000000u < 0x01000000u)
        for (i = 0; i < 64u; i++) {          /* cap: a list with no terminator
                                              * must not walk RAM forever */
            u32 h1 = UW(addr);
            u32 plen = (h1 & 0xffu) + 1u;
            if (((h1 >> 8) & 7u) == 0u) {    /* pattern 0 = START = a transfer */
                u32 rcv = UW(addr + 4) & 0x1fffffe0u;
                /* Floor at 0x0c01f000 (cart.c DEST_LO precedent): a garbage rcv below
                 * the game image would overwrite loader-placed low RAM -- including the
                 * BIOS syscall vectors at 0xc0000b0 that the DreamShell backend needs
                 * alive. Measured maple buffers are all >= 0x0c1bxxxx (boot-binary.md). */
                if (rcv - 0x0c01f000u < 0x01000000u - 0x0001f000u)
                    maple_frame(addr, rcv, plen, (h1 >> 16) & 3u);
                else if (!(odd_seen & 4u)) {  /* a reply we could not deliver is
                                               * a silent stall -- say so once */
                    odd_seen |= 4u;
                    shim_mark(23, 0xf800);
                    scif_puts("MIE skip rcv="); scif_puthex(rcv);
                    scif_puts(" n="); scif_puthex(maple_count & 0xffffu);
                    scif_puts("\n");
                }
                addr += (2u + plen) * 4u;
            } else {
                addr += 4u;                  /* RESET/NOP/occupy: no transfer */
            }
            if (h1 >> 31) break;             /* last-transfer bit */
        }
    maple_count++;
    MMIR(0x18) = 0;                          /* SB_MDST = 0: the poll's exit */
}

/* MAPLE-BOOT-A..E (src/mtramp.S). The detour window swallowed `SB_MDEN = 1`,
 * the kick, the poll, and -- at A/C/D/E -- the trailing `SB_MDEN = 0`. All
 * four are mirror stores, so the uniform contract the KB pins (:1282-1286) is
 * simply: on return mirror[0x14] = 0 and mirror[0x18] = 0. Site B's window
 * ends before its own `SB_MDEN = 0`, so B's resume instruction writes the
 * same 0 again; harmless. */
/* MAPLE-KICK-HOOK (KB :1077-1093). The steady engine FUN_8c02532a reaches its
 * registers through base->[0x10f4], which MAPLE-BASE (entry 1) repoints, so
 * its kick lands in the mirror and its `SB_MDST reads 0` guard at 0x8c02536e
 * would return -1 forever. The KB's hook is a pool repoint, not a thunk: the
 * `jsr @r3` at 0x8c025444 loads r3 from [0x8c0254c0] (one loader in the whole
 * image), so pointing that word here turns the existing call into the hook,
 * with zero instructions rewritten. We are entered AFTER the kick store (it is
 * that jsr's delay slot), so the mirror is fully programmed.
 *
 * Contract, all three parts: (a) walk the list and synthesize each reply,
 * (b) clear mirror SB_MDST, (c) return what FUN_8c02aac2 returned -- the value
 * is stored to [0x8c19268c] two instructions later. That routine is
 * `d244 e0ff 6322 000b 3038` = `return -1 - *(u32 *)0xffd8000c`, a read of
 * SH-4 TMU TCNT0 (../flycast4naomi2dreamcast/core/hw/sh4/sh4_mmr.h:324-325),
 * which exists identically on Dreamcast -- so recompute it rather than
 * tail-calling into the game. SB_MDEN is deliberately untouched here: unlike
 * the five boot windows, this site's instructions never wrote it.
 *
 * WHY IN TASK 11 (deviation from the task split, evidence in the report):
 * senkosp's JVS I/O-board enumeration -- the thing the boot gate
 * `if (*(u32 *)0x8c1c013c == 0) fatal("I/O BD IS NOT CONNECTED...")` at
 * 0x8c0acf44 tests -- is transacted by THIS engine, not by the boot driver
 * (captures/phase4/pc2.log: every sub-0x17/0x15 enumeration frame is
 * pc=8c025448; the boot driver only uploads the MIE's Z80 firmware). Leg
 * attract1 confirmed it live: 345/345 boot transactions serviced, the error
 * path never taken, and the game then stopped dead at the first steady kick. */
#if SHIM_PREFETCH
void gd_prefetch_tick(void);    /* gd.c: ring fill, one sector per frame */
#else
#define gd_prefetch_tick() ((void)0)
#endif

int shim_maple_service(void);
int shim_maple_service(void) {
    maple_service();
    gd_prefetch_tick();     /* T3: after fg_tick so the meter samples first */
    if (SHIM_TRACE && (maple_count & 0x1ffu) == 0u) {   /* ~8 s heartbeat */
        scif_puts("MS n="); scif_puthex(maple_count & 0xffffu); scif_puts("\n");
    }
    return -1 - (int)*(volatile u32 *)0xffd8000c;      /* TMU TCNT0 */
}

void shim_maple_boot(void);
void shim_maple_boot(void) {
    if (maple_count == 0x10000u) shim_mark(1, 0x07e0);   /* slot1 green: first */
    maple_service();
    MMIR(0x14) = 0;                          /* SB_MDEN = 0 (replayed) */
    if (SHIM_TRACE) {
        scif_puts("MB n=");   scif_puthex(maple_count & 0xffffu);
        scif_puts(" star=");  scif_puthex(MMIR(0x04));
        scif_puts(" h1=");    scif_puthex(UW(MMIR(0x04) & 0x1fffffe0u));
        scif_puts("\n");
    }
}

