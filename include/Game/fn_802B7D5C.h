#ifndef GAME_FN_802B7D5C_H
#define GAME_FN_802B7D5C_H

extern "C" {
/* Returns false while fn_802E5810 reports false for UnkManager_80117514's instance; otherwise
 * passes entry pad of lbl_804FE628 and mask to fn_80356260 and returns its result (a button test;
 * parameter names inferred). pad indexes lbl_804FE628 unchecked. */
bool fn_802B7D5C(int pad, int mask);
}

#endif
