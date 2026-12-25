/* BOOT_DEBUG=1 builds: say every step on screen and hold the last page for a photo. The first line shows before anything
 * touches the disc, so what is missing from the screen names the step that failed. The game itself starts on A, or after 30 s.
 * Used by main.c, which provides say(). */
#ifndef BOOT_DEBUG
#define BOOT_DEBUG 0
#endif
#if BOOT_DEBUG
#define STEP(...) do { char s_[64]; snprintf(s_, sizeof s_, __VA_ARGS__); say(s_); thd_sleep(250); } while (0)
static void debug_hold(void) {
    say("TAKE A PHOTO NOW. A: START THE GAME (OR WAIT 30 S)");
    int up = 0;
    for (int n = 0; n < 1800; n++) {
        vid_waitvbl();
        int down = 0;
        MAPLE_FOREACH_BEGIN(MAPLE_FUNC_CONTROLLER, cont_state_t, s)
            down |= s->buttons & CONT_A;
        MAPLE_FOREACH_END()
        if (!down) up = 1; else if (up) break;
    }
}
static void debug_hello(void) {
    int st = -1, type = -1, c = vid_check_cable();
    STEP("1 PROGRAM RUNNING  (DEBUG BUILD, DISC AT %d)", CART_FAD);
    STEP("2 CABLE %s  REGION %.5s  REV %08lx", c == CT_VGA ? "VGA" : c == CT_RGB ? "RGB" : "TV", (char *)0x8c000072,
         (unsigned long)*(volatile uint32 *)0xa05f689c);
    int r = cdrom_reinit(); cdrom_get_status(&st, &type);
    STEP("3 DRIVE INIT %d  STATUS %d  DISC TYPE %02x", r, st, type);
}
#else
#define STEP(...) ((void)0)
#define debug_hold() ((void)0)
#define debug_hello() ((void)0)
#endif
