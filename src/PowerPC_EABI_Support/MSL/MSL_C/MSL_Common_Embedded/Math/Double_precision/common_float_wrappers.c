/* Metrowerks MSL single-precision math wrappers calling the double-precision library routines
 * (filename inferred from the MSL math library layout). */
#include "fdlibm.h"

float cosf(float x) {
    return (float)cos(x);
}

float powf(float x, float y) {
    return (float)pow(x, y);
}
