/* Rotation-order helper (behaviour inferred; original name and filename unknown). */
#include "Game/fn_8040_vector_types.h"

extern "C" void fn_8001E070(Fn8040Matrix34 *matrix, const UnkRotation3 *rotation, int order) {
    switch (order) {
    case 0:
        if (rotation->z != 0.0f) {
            *matrix *= fn_8040B0C0(rotation->z);
        }
        if (rotation->y != 0.0f) {
            *matrix *= fn_8040B138(rotation->y);
        }
        if (rotation->x != 0.0f) {
            *matrix *= fn_8040B1B0(rotation->x);
        }
        break;
    case 1:
        if (rotation->z != 0.0f) {
            *matrix *= fn_8040B0C0(rotation->z);
        }
        if (rotation->x != 0.0f) {
            *matrix *= fn_8040B1B0(rotation->x);
        }
        if (rotation->y != 0.0f) {
            *matrix *= fn_8040B138(rotation->y);
        }
        break;
    case 2:
        if (rotation->y != 0.0f) {
            *matrix *= fn_8040B138(rotation->y);
        }
        if (rotation->x != 0.0f) {
            *matrix *= fn_8040B1B0(rotation->x);
        }
        if (rotation->z != 0.0f) {
            *matrix *= fn_8040B0C0(rotation->z);
        }
        break;
    }
}
