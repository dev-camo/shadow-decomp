#ifndef GAME_FN_800CB244_H
#define GAME_FN_800CB244_H

extern "C" {
/* Write the path of stage's set file of each kind into path: _ds1, _hrd, _nrm and _cmn
 * (stg%04d/stg%04d_*.dat). size is not used. */
void fn_800CB244(char *path, int size, int stage);
void fn_800CB274(char *path, int size, int stage);
void fn_800CB2A4(char *path, int size, int stage);
void fn_800CB2D4(char *path, int size, int stage);
}

#endif
