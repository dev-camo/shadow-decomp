#ifndef GAME_QUAT_H
#define GAME_QUAT_H

#include "layout_check.h"

/* 4-float vector; the matrix helpers read a rotation quaternion (x, y, z, w) from it. */
struct Quat {
    Quat() {}
    Quat(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
    /* Copy constructor (USA (GUPE8P) 0x801B1DD4, Japan (GUPJ8P) 0x801B2138, PAL (GUPP8P)
     * 0x801B2174, emitted after Vehicle::AirSaucer::Update) and copy assignment (USA 0x8007A34C,
     * emitted after Player::PlayerBase::PlayerBase). Both emit the same nine instructions.
     * Matching workaround: same inline-level mechanism as Vector3's copy members calling Set
     * above: delegating to Copy (name inferred) keeps both members out of line as weak copies at
     * inline depth 1 and allocates f1/f0 in the original alternation (calling Set with four float
     * parameters swaps f0/f1). Revisit together with Vector3 when the original vector header
     * is identified. */
    Quat(const Quat &other) {
        Copy(other);
    }
    Quat &operator=(const Quat &other) {
        Copy(other);
        return *this;
    }
    void Copy(const Quat &other) {
        x = other.x;
        y = other.y;
        z = other.z;
        w = other.w;
    }
    /* Stores the four components (name inferred): the arguments are evaluated before the first
     * store, as the original does where a vector is assigned in place. */
    void Set(float x_, float y_, float z_, float w_) {
        x = x_;
        y = y_;
        z = z_;
        w = w_;
    }

    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float z;
    /* 0x0C */ float w;
};
CHECK_SIZEOF(Quat, 0x10);

#endif
