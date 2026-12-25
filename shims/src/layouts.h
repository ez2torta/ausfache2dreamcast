/* Button layouts, approved by the operator 2026-12-25 (docs/kb/input-map.md). Included by
 * kit/shims/src/jvs.c after its CONT_ and JVS_ defines; same shape as the header that
 * kit/scripts/gen_menu_assets.py writes, which replaces this file once the menu exists.
 * JVS_M / JVS_S / JVS_BARRAGE are the kit's names for this game's Weak / Medium / Strong bits. */
#ifndef LAYOUTS_H
#define LAYOUTS_H

#define JVS_CLASS_PAD   0
#define JVS_CLASS_STICK 1
#define JVS_LAYOUT_N 6
#define JVS_FUNC_N   4
#define JVS_FUNC_WEAK   0
#define JVS_FUNC_MEDIUM 1
#define JVS_FUNC_STRONG 2
#define JVS_FUNC_NONE   3

static const unsigned JVS_FUNC_MASK[4] = { JVS_M, JVS_S, JVS_BARRAGE, 0 };
static const unsigned JVS_CLASS_BUTTON[2][6] = {
  { CONT_A, CONT_B, CONT_X, CONT_Y, CONT_LTRIG, CONT_RTRIG },
  { CONT_A, CONT_B, CONT_X, CONT_Y, CONT_Z, CONT_C },
};

/* nibble i = function of JVS_CLASS_BUTTON[cls][i] */
#define JVS_WORD_PAD1  0x331023u   /* X Weak, Y Medium, B Strong */
#define JVS_WORD_PAD2  0x333210u   /* A Weak, B Medium, X Strong */
#define JVS_WORD_STICK 0x221010u   /* A/X Weak, B/Y Medium, C/Z Strong */
static const unsigned JVS_WORD_DEFAULT[2] = { JVS_WORD_PAD1, JVS_WORD_STICK };

#endif
