/* Menu logic: EEPROM records and controller words. Usage: test_menu <mie_blobs image as 128 bytes> */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "jvs.c"
#include "../../loader/textmenu_core.h"
extern const unsigned char mie_sub03[];
int main(void) {
    unsigned char ee[128], ref[128];
    memcpy(ee, mie_sub03 + 4, 128); memcpy(ref, ee, 128);
    set_seal(ee); assert(!memcmp(ee, ref, 128));                 /* the generator's image is already sealed */
    assert(ee[EE_AREA] == 0x3c && ee[EE_AREA + 1] == 0x91);      /* CRC measured on the factory record */
    static const int def[] = { 2, 1, 1, 2, 1, 0, 0 };            /* factory values, input-map.md */
    for (int i = 0; i < N_SETTING; i++) {
        assert(set_get(ee, i) == def[i]);
        for (int k = 1; k <= SETTING[i].n; k++) {
            set_step(ee, i, 1);
            assert(set_get(ee, i) == (def[i] + k) % SETTING[i].n);
            for (int j = 0; j < N_SETTING; j++) if (j != i) assert(set_get(ee, j) == def[j]);
            unsigned c = naomi_eeprom_crc(ee + EE_REC, REC_LEN);
            assert(ee[EE_AREA + 4] == (c & 255) && ee[EE_AREA + 5] == c >> 8 && !memcmp(ee + EE_REC, ee + EE_REC + REC_LEN, REC_LEN));
        }
        assert(!memcmp(ee, ref, 128));                           /* a full turn restores the image */
        set_step(ee, i, -1); set_step(ee, i, 1); assert(!memcmp(ee, ref, 128));
    }
    set_step(ee, 5, 1); set_step(ee, 6, 1); assert(ee[EE_REC + 16] == 3);
    controls_t c; ctl_init(&c);
    for (int r = 0; r < N_ROW; r++) assert(ctl_word(&c, r) == JVS_WORD_DEFAULT[ROW_CLS(r)]);
    ctl_step(&c, 1, 1); assert(ctl_word(&c, 1) == JVS_WORD_PAD2 && ctl_word(&c, 0) == JVS_WORD_PAD1);
    ctl_edit(&c, 0, 4, 1);                                       /* L trigger: NONE -> W+M */
    assert(ctl_is_custom(&c, 0) && !ctl_is_custom(&c, 1));
    assert(dc_to_jvs_word(CONT_LTRIG, 0, ctl_word(&c, 0)) == 0x300 && dc_to_jvs_word(CONT_X, 0, ctl_word(&c, 0)) == 0x200);
    assert(jvs_layout_word(1, ctl_word(&c, 0), JVS_CLASS_PAD) == ctl_word(&c, 0));   /* the shim accepts it */
    ctl_step(&c, 0, 1); assert(ctl_word(&c, 0) == JVS_WORD_PAD1);
    ctl_step(&c, 0, -1); assert(dc_to_jvs_word(CONT_LTRIG, 0, ctl_word(&c, 0)) == 0x300);   /* custom is kept */
    for (int k = 0; k < JVS_FUNC_N; k++) ctl_edit(&c, 3, 0, 1);
    assert(ctl_word(&c, 3) == JVS_WORD_STICK);
    puts("menu OK");
    return 0;
}
