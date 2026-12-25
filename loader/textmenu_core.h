/* Pre-game menu, the part without screen or controllers (host test: shims/test/test_menu.c).
 * Settings are edited in place in the EEPROM image the shim will hand to the game. */
#ifndef MENU_CORE_H
#define MENU_CORE_H
#include "naomi_crc.h"

#define REC_LEN  28
#define EE_AREA  0x24                   /* two {CRC, length, length} headers, then two copies of the record */
#define EE_REC   (EE_AREA + 8)

/* Items, bytes and values: docs/kb/input-map.md, "GAME ASSIGNMENTS and the EEPROM game record" */
typedef struct { const char *name; unsigned char byte, shift, mask, n; const char *val[5]; } setting_t;
static const setting_t SETTING[] = {
    { "GAME DIFFICULTY",     20, 0, 0xff, 5, { "1", "2", "3", "4", "5" } },
    { "CPU ROUND",           21, 0, 0xff, 5, { "1", "2", "3", "4", "5" } },
    { "VS ROUND",            22, 0, 0xff, 5, { "1", "2", "3", "4", "5" } },
    { "ROUND TIME",          23, 0, 0xff, 5, { "60", "70", "80", "90", "99" } },
    { "PRACTICE MODE TIME",  24, 0, 0xff, 4, { "180", "300", "420", "600" } },
    { "VS CHARACTER CHANGE", 16, 1, 0x02, 2, { "OFF", "ON" } },
    { "EVENT MODE",          16, 0, 0x01, 2, { "OFF", "ON" } },
};
#define N_SETTING ((int)(sizeof SETTING / sizeof SETTING[0]))

static inline int set_get(const unsigned char *ee, int i) {
    int v = (ee[EE_REC + SETTING[i].byte] & SETTING[i].mask) >> SETTING[i].shift;
    return v < SETTING[i].n ? v : 0;
}
/* copy record 1 to record 2 and rebuild both headers */
static inline void set_seal(unsigned char *ee) {
    unsigned c = naomi_eeprom_crc(ee + EE_REC, REC_LEN);
    for (int h = 0; h < 2; h++) {
        unsigned char *p = ee + EE_AREA + 4 * h;
        p[0] = (unsigned char)c; p[1] = (unsigned char)(c >> 8); p[2] = p[3] = REC_LEN;
    }
    for (int k = 0; k < REC_LEN; k++) ee[EE_REC + REC_LEN + k] = ee[EE_REC + k];
}
static inline void set_step(unsigned char *ee, int i, int dir) {
    const setting_t *s = &SETTING[i];
    int v = (set_get(ee, i) + dir + s->n) % s->n;
    unsigned char *p = &ee[EE_REC + s->byte];
    *p = (unsigned char)((*p & ~s->mask) | (v << s->shift));
    set_seal(ee);
}

/* Controls: per device class and port, a preset or a custom word (shims/src/layouts.h: nibble i = function of button i). */
#define N_ROW 4                         /* P1 PAD, P2 PAD, P1 STICK, P2 STICK */
#define ROW_CLS(r)  ((r) / 2)
#define ROW_PORT(r) ((r) % 2)
typedef struct { unsigned sel[N_ROW], custom[N_ROW]; } controls_t;      /* sel = preset number, or n_preset = custom */
static const unsigned PRESET[2][2] = { { JVS_WORD_PAD1, JVS_WORD_PAD2 }, { JVS_WORD_STICK, 0 } };
static const unsigned char N_PRESET[2] = { 2, 1 };

static inline void ctl_init(controls_t *c) {
    for (int r = 0; r < N_ROW; r++) { c->sel[r] = 0; c->custom[r] = PRESET[ROW_CLS(r)][0]; }
}
static inline int ctl_is_custom(const controls_t *c, int r) { return c->sel[r] >= N_PRESET[ROW_CLS(r)]; }
static inline unsigned ctl_word(const controls_t *c, int r) {
    return ctl_is_custom(c, r) ? c->custom[r] : PRESET[ROW_CLS(r)][c->sel[r]];
}
static inline void ctl_step(controls_t *c, int r, int dir) {
    unsigned n = N_PRESET[ROW_CLS(r)] + 1u;
    c->sel[r] = (c->sel[r] + n + (unsigned)dir) % n;
}
/* change one button; editing a preset starts the custom layout from it */
static inline void ctl_edit(controls_t *c, int r, int button, int dir) {
    unsigned w = ctl_word(c, r), sh = 4u * (unsigned)button;
    unsigned f = (((w >> sh) & 15u) + JVS_FUNC_N + (unsigned)dir) % JVS_FUNC_N;
    c->custom[r] = (w & ~(15u << sh)) | (f << sh);
    c->sel[r] = N_PRESET[ROW_CLS(r)];
}
#endif
