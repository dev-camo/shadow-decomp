#include "Game/fn_8040DB6C.h"
#include <cmath>

/* Inferred name. Remove the dead zone on each axis before limiting the radius. */
static void ClampStick(short *x, short *y, short range, short deadZone) {
    int dx = *x;
    int dy = *y;
    if (-deadZone < dx && dx < deadZone) {
        dx = 0;
    } else if (dx > 0) {
        dx -= deadZone;
    } else {
        dx += deadZone;
    }
    if (-deadZone < dy && dy < deadZone) {
        dy = 0;
    } else if (dy > 0) {
        dy -= deadZone;
    } else {
        dy += deadZone;
    }

    int squared = dx * dx + dy * dy;
    if (range * range < squared) {
        // Truncate the length before dividing, even just outside the circle.
        int length = std::sqrt(static_cast<float>(squared));
        dx = dx * range / length;
        dy = dy * range / length;
    }
    *x = dx;
    *y = dy;
}

/* The pad poll supplies signed byte readings widened to short and a positive
 * range. Adjust copies so the raw readings remain available to the input merger. */
void NormalizeStick(Fn8040DD24Stick *stick, short deadZone, short range) {
    short x = stick->raw[0];
    short y = stick->raw[1];
    ClampStick(&x, &y, range, deadZone);
    stick->x = static_cast<float>(x) / range;
    stick->y = static_cast<float>(y) / range;
}
