#ifndef GAME_SETFILENAME_H
#define GAME_SETFILENAME_H

extern "C" {
/* Write the path of stage's set file of each kind into path: _ds1, _hrd, _nrm and _cmn
 * (stg%04d/stg%04d_*.dat; names inferred). size is not used. */
void GetDs1SetFileName(char *path, int size, int stage);
void GetHardSetFileName(char *path, int size, int stage);
void GetNormalSetFileName(char *path, int size, int stage);
void GetCommonSetFileName(char *path, int size, int stage);
}

#endif
