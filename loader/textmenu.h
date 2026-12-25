/* Pre-game menu. Blocks until START GAME. `eeprom` = the 128-byte image inside the staged shim, edited in place;
 * `state` = the staged SHIM_STATE words, where the controller layouts go. Nothing is saved: no VMU access. */
#ifndef MENU_H
#define MENU_H
void menu_run(unsigned char *eeprom, unsigned *state);
#endif
