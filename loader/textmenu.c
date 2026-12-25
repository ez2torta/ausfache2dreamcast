/* Pre-game menu, drawn with the console's BIOS font. Own code instead of the kit's kit/loader/menu.c, which takes
 * 16-byte settings records and senkosp's artwork. Logic and its test: textmenu_core.h, shims/test/test_menu.c. */
#include <kos.h>
#include "textmenu.h"
#include "shim_iface.h"
#define CONT_LTRIG 0                    /* layouts.h wants jvs.c's names; the menu only uses its words and names */
#define CONT_RTRIG 0
#define JVS_M 0
#define JVS_S 0
#define JVS_BARRAGE 0
#pragma GCC diagnostic ignored "-Wunused-variable"
#include "layouts.h"
#include "textmenu_core.h"

#define BG   0x0000
#define TEXT 0xffff
#define DIM  0x8410
#define HI   0xffe0                     /* selected line */
#define RED  0xf8a2

static uint32 held;

/* MENU_SCRIPT (test builds): fake presses, one letter per 200 ms: U D L R, A, B, S = Start, W = wait */
#define STR_(x) #x
#define STR(x) STR_(x)
static uint32 scripted(void) {
#ifdef MENU_SCRIPT
    static const char script[] = STR(MENU_SCRIPT), key[] = "UDLRABS";
    static const uint32 mask[] = { CONT_DPAD_UP, CONT_DPAD_DOWN, CONT_DPAD_LEFT, CONT_DPAD_RIGHT, CONT_A, CONT_B, CONT_START };
    static uint64 t0;
    uint64 now = timer_ms_gettime64();
    if (!t0) t0 = now;
    unsigned i = (unsigned)((now - t0) / 200);
    if (i < sizeof script - 1 && (now - t0) % 200 < 100) {
        const char *k = strchr(key, script[i]);
        if (k) return mask[k - key];
    }
#endif
    return 0;
}

/* One 60 Hz poll of every controller; returns the newly pressed buttons. */
static uint32 edge(void) {
    uint32 cur = scripted();
    for (int n = 0; n < 4; n++) {
        maple_device_t *d = maple_enum_type(n, MAPLE_FUNC_CONTROLLER);
        cont_state_t *st = d ? (cont_state_t *)maple_dev_status(d) : NULL;
        if (!st) continue;
        uint32 b = st->buttons;
        if (st->joyy < -64) b |= CONT_DPAD_UP;
        if (st->joyy > 64)  b |= CONT_DPAD_DOWN;
        if (st->joyx < -64) b |= CONT_DPAD_LEFT;
        if (st->joyx > 64)  b |= CONT_DPAD_RIGHT;
        cur |= b;
    }
    uint32 e = cur & ~held;
    held = cur;
    thd_sleep(16);
    return e;
}

/* `s` at text column 0-52, line 0-17, padded to `w` characters so a redraw covers the old text */
static void put(int col, int line, int w, uint32 color, const char *s) {
    char t[54];
    snprintf(t, sizeof t, "%-*.*s", w, w, s);
    bfont_draw_str_ex(vram_s + (24 + line * 24) * 640 + col * 12 + 2, 640, color, BG, 16, true, t);
}
static void screen(const char *title, const char *foot1, const char *foot2) {
    for (int i = 0; i < 640 * 480; i++) vram_s[i] = BG;
    put(3, 0, 47, RED, title);
    put(3, 16, 47, DIM, foot1);
    put(3, 17, 47, DIM, foot2);
}
static int move(int cur, int n, uint32 e) {
    if (e & CONT_DPAD_UP)   cur = (cur + n - 1) % n;
    if (e & CONT_DPAD_DOWN) cur = (cur + 1) % n;
    return cur;
}
static int side(uint32 e) { return (e & CONT_DPAD_RIGHT) ? 1 : (e & CONT_DPAD_LEFT) ? -1 : 0; }

static int settings_screen(unsigned char *ee, const unsigned char *factory) {
    int cur = 0;
    screen("GAME SETTINGS", "LEFT/RIGHT: CHANGE   B: BACK", "START: PLAY");
    for (;;) {
        for (int i = 0; i < N_SETTING; i++) {
            put(3, 3 + i, 24, i == cur ? HI : TEXT, SETTING[i].name);
            put(30, 3 + i, 6, i == cur ? HI : TEXT, SETTING[i].val[set_get(ee, i)]);
        }
        put(3, 4 + N_SETTING, 24, cur == N_SETTING ? HI : TEXT, "FACTORY SETTINGS");
        uint32 e;
        while (!(e = edge())) ;
        if (e & CONT_START) return 1;
        if (e & CONT_B) return 0;
        cur = move(cur, N_SETTING + 1, e);
        if (cur == N_SETTING) { if (e & CONT_A) memcpy(ee, factory, 128); }
        else if (side(e)) set_step(ee, cur, side(e));
        else if (e & CONT_A) set_step(ee, cur, 1);
    }
}

static const char *const ROW_NAME[N_ROW] = { "PLAYER 1 PAD", "PLAYER 2 PAD", "PLAYER 1 STICK", "PLAYER 2 STICK" };
static const char *const BUTTON[2][6] = {
    { "A", "B", "X", "Y", "L TRIGGER", "R TRIGGER" }, { "A", "B", "X", "Y", "Z", "C" } };
static const char *const FUNC[JVS_FUNC_N] = JVS_FUNC_NAMES;

static int controls_screen(controls_t *c) {
    int row = 0, btn = -1;              /* btn >= 0: editing the buttons of `row` */
    screen("CONTROLS", "", "");
    for (;;) {
        for (int r = 0; r < N_ROW; r++) {
            const char *v = ctl_is_custom(c, r) ? "CUSTOM" : ROW_CLS(r) ? "STANDARD" : c->sel[r] ? "TYPE 2" : "TYPE 1";
            uint32 col = r != row ? TEXT : btn < 0 ? HI : RED;
            put(3, 2 + r, 24, col, ROW_NAME[r]);
            put(30, 2 + r, 10, col, v);
        }
        unsigned w = ctl_word(c, row);
        for (int b = 0; b < 6; b++) {
            put(6, 8 + b, 20, b == btn ? HI : TEXT, BUTTON[ROW_CLS(row)][b]);
            put(30, 8 + b, 8, b == btn ? HI : TEXT, FUNC[((w >> (4 * b)) & 15u) % JVS_FUNC_N]);
        }
        put(3, 16, 47, DIM, btn < 0 ? "LEFT/RIGHT: LAYOUT   A: EDIT BUTTONS" : "UP/DOWN: BUTTON   LEFT/RIGHT: ACTION");
        put(3, 17, 47, DIM, btn < 0 ? "B: BACK   START: PLAY" : "B: DONE   START: PLAY");
        uint32 e;
        while (!(e = edge())) ;
        if (e & CONT_START) return 1;
        if (btn < 0) {
            if (e & CONT_B) return 0;
            row = move(row, N_ROW, e);
            if (e & CONT_A) btn = 0;
            else if (side(e)) ctl_step(c, row, side(e));
        } else {
            if (e & CONT_B) { btn = -1; continue; }
            btn = move(btn, 6, e);
            if (side(e)) ctl_edit(c, row, btn, side(e));
        }
    }
}

void menu_run(unsigned char *ee, unsigned *state) {
    static const char *const item[3] = { "START GAME", "GAME SETTINGS", "CONTROLS" };
    unsigned char factory[128];
    controls_t c;
    int cur = 0, play = 0;
    memcpy(factory, ee, sizeof factory);
    ctl_init(&c);
    while (!play) {
        screen("AKATSUKI BLITZKAMPF AUSF. ACHSE", "UP/DOWN: MOVE   A: SELECT   START: PLAY", "SETTINGS LAST UNTIL POWER OFF");
        for (;;) {
            for (int i = 0; i < 3; i++) put(18, 6 + 2 * i, 16, i == cur ? HI : TEXT, item[i]);
            uint32 e;
            while (!(e = edge())) ;
            cur = move(cur, 3, e);
            if ((e & CONT_START) || ((e & CONT_A) && cur == 0)) { play = 1; break; }
            if (e & CONT_A) { play = cur == 1 ? settings_screen(ee, factory) : controls_screen(&c); break; }
        }
    }
    while (held) edge();                /* the game must not see the press that started it */
    for (int r = 0; r < N_ROW; r++) state[SHIM_STATE_LAYOUT_WORD(ROW_CLS(r), ROW_PORT(r))] = ctl_word(&c, r);
    state[SHIM_STATE_LAYOUT_VALID] = 1;
    for (int i = 0; i < 640 * 480; i++) vram_s[i] = BG;
    put(20, 9, 14, TEXT, "NOW LOADING");
    dbglog(DBG_INFO, "MENU: record %02x %02x%02x%02x%02x%02x crc %02x%02x layouts %06x %06x %06x %06x\n", ee[EE_REC + 16],
           ee[EE_REC + 20], ee[EE_REC + 21], ee[EE_REC + 22], ee[EE_REC + 23], ee[EE_REC + 24], ee[EE_AREA + 1], ee[EE_AREA],
           ctl_word(&c, 0), ctl_word(&c, 1), ctl_word(&c, 2), ctl_word(&c, 3));
}
