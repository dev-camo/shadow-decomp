#ifndef GAME_SET_SETFILENAME_H
#define GAME_SET_SETFILENAME_H

extern "C" {
/* Write the path of a set file of the stage with the number stageNumber into path: _ds1, _hrd, _nrm
 * and _cmn (stg%04d/stg%04d_*.dat; names inferred). size is not used. */
void GetDs1SetFileName(char *path, int size, int stageNumber);
void GetHardSetFileName(char *path, int size, int stageNumber);
void GetNormalSetFileName(char *path, int size, int stageNumber);
void GetCommonSetFileName(char *path, int size, int stageNumber);
}

#endif
