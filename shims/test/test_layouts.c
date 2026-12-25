/* Approved layouts (docs/kb/input-map.md) against the measured JVS bits. */
#include <assert.h>
#include <stdio.h>
#include "jvs.c"
enum { WEAK = 0x200, MEDIUM = 0x100, STRONG = 0x80 };
static unsigned map(unsigned cls, unsigned word, unsigned b) { return dc_to_jvs_word(b, cls, word); }
int main(void) {
    unsigned p = jvs_layout_word(0, 0, JVS_CLASS_PAD), s = jvs_layout_word(0, 0, JVS_CLASS_STICK);
    assert(map(0, p, CONT_X) == WEAK && map(0, p, CONT_Y) == MEDIUM && map(0, p, CONT_B) == STRONG);
    assert(map(0, p, CONT_A) == 0 && map(0, p, CONT_LTRIG | CONT_RTRIG) == 0);
    assert(map(0, JVS_WORD_PAD2, CONT_A) == WEAK && map(0, JVS_WORD_PAD2, CONT_B) == MEDIUM);
    assert(map(0, JVS_WORD_PAD2, CONT_X) == STRONG && map(0, JVS_WORD_PAD2, CONT_Y) == 0);
    assert(map(1, s, CONT_X) == WEAK && map(1, s, CONT_A) == WEAK);
    assert(map(1, s, CONT_Y) == MEDIUM && map(1, s, CONT_B) == MEDIUM);
    assert(map(1, s, CONT_Z) == STRONG && map(1, s, CONT_C) == STRONG);
    assert(map(0, p, CONT_START | CONT_DPAD_UP | CONT_DPAD_LEFT) == (0x8000 | 0x2000 | 0x0800));
    assert(map(0, p, CONT_DPAD_DOWN | CONT_DPAD_RIGHT) == (0x1000 | 0x0400));
    puts("layouts OK");
    return 0;
}
