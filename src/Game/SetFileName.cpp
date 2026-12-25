/* The paths of a stage's set files (USA (GUPE8P) 0x800CB244-0x800CB304). File name inferred; the
 * original name is unknown. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * That they are a file of their own is inferred from the North American Xbox release, which
 * repeats the constant 0.0001f among the data of each source file: one copy stands in front of the
 * four paths (0x4726D0), the next one in front of the set files' tag (0x472734). */
#include "Game/SetFileName.h"
#include <cstdio>

extern "C" {

void GetCommonSetFileName(char *path, int size, int stage) {
    sprintf(path, "stg%04d/stg%04d_cmn.dat", stage, stage);
}

void GetNormalSetFileName(char *path, int size, int stage) {
    sprintf(path, "stg%04d/stg%04d_nrm.dat", stage, stage);
}

void GetHardSetFileName(char *path, int size, int stage) {
    sprintf(path, "stg%04d/stg%04d_hrd.dat", stage, stage);
}

void GetDs1SetFileName(char *path, int size, int stage) {
    sprintf(path, "stg%04d/stg%04d_ds1.dat", stage, stage);
}

} // extern "C"
