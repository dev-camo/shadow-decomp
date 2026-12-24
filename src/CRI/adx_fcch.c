/* CRI ADXF (adx_fcch.c): takes a buffer that the disc drive is going to write out of the data
 * cache. The function is named after the SH-4's instruction for this. */
#include <dolphin/os.h>

#include "CRI/adx_f.h"

void ADXF_Ocbi(void *addr, Uint32 nbyte) {
    DCInvalidateRange(addr, nbyte);
}
