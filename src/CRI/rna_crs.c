/* CRI AXRNA (rna_crs.c): the lock of the sound output, which is that of the stream joints
 * (sj_crs.c). */
#include "CRI/adx_rna.h"
#include "CRI/sj.h"

void GCRNA_LockCs(void) {
    SJCRS_Lock();
}

void GCRNA_UnlockCs(void) {
    SJCRS_Unlock();
}
