#ifndef GAME_FN_80305BE8_H
#define GAME_FN_80305BE8_H

extern "C" {
/* Returns non-zero when the PAL (GUPP8P) selection screen, UnkPalSel_803070B4, ended with 50 Hz
 * (behaviour from its body and the screen's; placeholder name). That is also the result without a
 * choice: when the screen cannot be allocated, or when its textures cannot be loaded and the
 * initial selection (50 Hz unless EURGB60 mode was set) stands. USA (GUPE8P) and Japan (GUPJ8P)
 * have no such screen, so it returns 0 there. The int type is provisional: its callers only test
 * whether the result is 0. */
int fn_80305BE8(void);
}

#endif
