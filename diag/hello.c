/* Console check disc: no game, no patches. Shows that this console + drive emulator + menu can start our kind of disc,
 * and what the drive and the cable look like. Built by scripts/build_diag.sh. */
#include <kos.h>
static int row;
static void line(uint32 color, const char *fmt, ...) {
    char t[64]; va_list a; va_start(a, fmt); vsnprintf(t, sizeof t, fmt, a); va_end(a);
    bfont_draw_str_ex(vram_s + (24 + row++ * 26) * 640 + 36, 640, color, 0x0008, 16, true, t);
}
int main(void) {
    vid_set_mode(DM_640x480, PM_RGB565);
    vid_clear(0, 0, 64);
    line(0xffe0, "CONSOLE CHECK " DISC_NAME);
    line(0xffff, "THE CONSOLE STARTED THIS DISC: GOOD");
    int c = vid_check_cable();
    line(0xffff, "CABLE  %s", c == CT_VGA ? "VGA" : c == CT_RGB ? "RGB" : c == CT_COMPOSITE ? "TV (COMPOSITE)" : "?");
    line(0xffff, "REGION %.5s   SYSTEM REV %08lx", (char *)0x8c000072, (unsigned long)*(volatile uint32 *)0xa05f689c);
    int st = -1, type = -1, r = cdrom_reinit();
    cdrom_get_status(&st, &type);
    line(r ? 0xf800 : 0xffff, "DRIVE  INIT %d  STATUS %d  TYPE %02x (%s)", r, st, type, type == 0x80 ? "GD-ROM" : type == 0x20 ? "CD-ROM XA" : "OTHER");
    static uint8 b[2048] __attribute__((aligned(32)));
    r = cdrom_read_sectors(b, DATA_FAD + 16, 1);
    line(r || memcmp(b + 1, "CD001", 5) ? 0xf800 : 0x07e0, "READ   RESULT %d  %s", r, memcmp(b + 1, "CD001", 5) ? "WRONG DATA" : "DATA OK");
    for (int i = 0; i < 4; i++) {
        maple_device_t *d = maple_enum_dev(i, 0);
        line(0xffff, "PORT %c %.26s", 'A' + i, d ? d->info.product_name : "-");
    }
    line(0xffe0, "TAKE A PHOTO OF THIS SCREEN.  START: EXIT");
    for (int n = 0;; n++) {
        row = 12; line(0x07ff, "RUNNING %d", n / 60);
        vid_waitvbl();
        MAPLE_FOREACH_BEGIN(MAPLE_FUNC_CONTROLLER, cont_state_t, s)
            if (s->buttons & CONT_START) arch_menu();
        MAPLE_FOREACH_END()
    }
}
