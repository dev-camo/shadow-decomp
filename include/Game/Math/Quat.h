#ifndef GAME_MATH_QUAT_H
#define GAME_MATH_QUAT_H

#include "Game/Math/Vector3.h"
#include "layout_check.h"

struct Matrix34;

/* A quaternion whose real part is w. It describes a rotation when its length is 1.
 *
 * The names of the class and its functions are inferred from what they do. See Vector3 for the form
 * of the operators. In the North American Xbox release, Add is at 0x311450 and Slerp at
 * 0x311960. */
struct Quat {
    Quat() {}
    Quat(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
    /* The copy constructor and the assignment call Copy, as those of Vector3 do. The PS2 release
     * (SLUS-21261) keeps Copy at 0x31ED30, and the GameCube releases call the two functions (USA
     * (GUPE8P) 0x801B1DD4 and 0x8007A34C). */
    Quat(const Quat &other) {
        Copy(other);
    }
    Quat &operator=(const Quat &other) {
        Copy(other);
        return *this;
    }
    /* Inferred: ThrowBombImpl::UpdateFlying calls the copies of operator* in the operand (USA
     * (GUPE8P) 0x8020B9C8 and 0x8020B9F4); with Add called directly it calls Product instead. */
    Quat &operator+=(const Quat &other) {
        Add(other);
        return *this;
    }

    void Copy(const Quat &other) {
#ifdef PLATFORM_PS2
        register const Quat *source = &other;
        register Quat *destination = this;
        // clang-format off
        asm {
            lqc2 vf4, 0(source)
            sqc2 vf4, 0(destination)
        }
        // clang-format on
#else
        x = other.x;
        y = other.y;
        z = other.z;
        w = other.w;
#endif
    }
    void SetIdentity();
    void Add(const Quat &other);
    /* Scales the quaternion to length 1. When its squared length is below 1e-5, it becomes zero. */
    void Normalize();

    float LengthSquared() const;
    /* Matching workaround: an inferred function that no release has a copy of. Slerp is its only
     * user, and 13 words differ there with the product written out. In the PS2 release (SLUS-21261)
     * Slerp has the vector-unit instructions of LengthSquared (0x66C040) in the middle of its
     * compiled code (0x66B9A4), which fits an expanded function. Revisit when a copy is found or
     * another form of the product matches. */
    float Dot(const Quat &other) const;

    /* Applies right first. */
    static Quat Product(const Quat &left, const Quat &right);
    static Quat Product(const Quat &quat, float factor);
    /* The rotation by angle radians about the axis, which can have any length. */
    static Quat FromAxisAngle(const Vector3 &axis, float angle);
    static Quat FromMatrix(const Matrix34 &matrix);
    /* The rotation between from (t = 0) and to (t = 1), the shorter way round. */
    static Quat Slerp(const Quat &from, const Quat &to, float t);

    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float z;
    /* 0x0C */ float w;
} QUADWORD_ALIGN;
CHECK_SIZEOF(Quat, 0x10);

inline Quat operator*(const Quat &left, const Quat &right) {
    return Quat::Product(left, right);
}

inline Quat operator*(const Quat &quat, float factor) {
    return Quat::Product(quat, factor);
}

/* The quaternion whose four components are 0, which nothing uses, and the one of no rotation, both
 * built at startup (names inferred). */
extern const Quat g_zeroQuat;
extern const Quat g_identityQuat;

#endif
