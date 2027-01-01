#ifndef GAME_MATH_VECTOR3_H
#define GAME_MATH_VECTOR3_H

#include "layout_check.h"

/* The PS2 loads and stores a vector, a quaternion or a column of a matrix as one quadword, which
 * has to be aligned. */
#ifdef PLATFORM_PS2
#define QUADWORD_ALIGN __attribute__((aligned(16)))
#else
#define QUADWORD_ALIGN
#endif

/* Three floats: a position, a direction or a scale.
 *
 * The name comes from the game's EffCmdVector3Exec class, which handles the vector values of effect
 * commands. The names of the functions are inferred from what they do. Which of them are members is
 * known from the Xbox version of the game, where a member function receives its object in ecx: in
 * the North American release, Length is at 0x30EE10, operator+= at 0x274D0, operator+ at 0x130F0
 * and the free Dot at 0x13170. Sum, Difference and Product take no object there, so they could also
 * be free functions.
 *
 * The operators are inline functions that call the named ones. That shows in the game's code: a
 * call in the operand of an operator that is a statement of its own stays a call when it could be
 * expanded, while the arguments of a named function are expanded. */
struct Vector3 {
    Vector3() {}
#ifdef PLATFORM_PS2
    Vector3(float x_, float y_, float z_) : x(x_), y(y_), z(z_), w(1.0f) {}
#else
    Vector3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
#endif
    /* The copy constructor and the assignment call Copy (name inferred). The PS2 release
     * (SLUS-21261) keeps Copy at 0x291590, and its copy constructor at 0x291C30 and assignment at
     * 0x293E80 have the instructions of Copy and return the vector. The GameCube releases keep the
     * two callers (USA (GUPE8P) 0x800091EC and 0x800091D0): the game is compiled with one level of
     * inlining, which leaves an inline function that calls another one as a call. */
    Vector3(const Vector3 &other) {
        Copy(other);
    }
    Vector3 &operator=(const Vector3 &other) {
        Copy(other);
        return *this;
    }
    Vector3 &operator+=(const Vector3 &other) {
        Add(other);
        return *this;
    }
    Vector3 &operator-=(const Vector3 &other) {
        Subtract(other);
        return *this;
    }
    /* Inferred: with Scale called directly, BkChibiChaos::Update is 1,968 bytes long, not the
     * original's 1,980. */
    Vector3 &operator*=(float factor) {
        Scale(factor);
        return *this;
    }
    /* Inferred: CollisionResultList::Size stays a call in the divisor (USA (GUPE8P) 0x8026F060). */
    Vector3 &operator/=(float divisor) {
        Scale(1.0f / divisor);
        return *this;
    }
    /* Inferred from the size of its user: with the five comparisons written out,
     * RemoveSharedEdgeHits is 932 bytes long, not the original's 1,012. No release has a copy. */
    bool operator==(const Vector3 &other) const {
        return x == other.x && y == other.y && z == other.z;
    }

    void Set(float x_, float y_, float z_) {
        x = x_;
        y = y_;
        z = z_;
    }
    void Copy(const Vector3 &other) {
#ifdef PLATFORM_PS2
        register const Vector3 *source = &other;
        register Vector3 *destination = this;
        // clang-format off
        asm {
            lq $6, 0(source)
            sq $6, 0(destination)
        }
        // clang-format on
#else
        x = other.x;
        y = other.y;
        z = other.z;
#endif
    }
    void Clear();
    void Add(const Vector3 &other);
    void Subtract(const Vector3 &other);
    void Scale(float factor);
    /* Scales the vector to length 1 and returns its previous length. A vector shorter than 1e-6
     * becomes zero, and the result is 0. */
    float Normalize();
    Vector3 Normalized() const;

    float Length() const;
    float LengthSquared() const;
    float Dot(const Vector3 &other) const;
    Vector3 Cross(const Vector3 &other) const;

    static Vector3 Sum(const Vector3 &left, const Vector3 &right);
    static Vector3 Difference(const Vector3 &left, const Vector3 &right);
    static Vector3 Product(const Vector3 &vector, float factor);

    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float z;
#ifdef PLATFORM_PS2
    /* The constructor from three floats (SLUS-21261 0x291C40) and Clear (0x66C3F0) set it to 1. The
     * functions of Matrix34 do not read it. */
    /* 0x0C */ float w;
#endif
} QUADWORD_ALIGN;
CHECK_SIZEOF_GC(Vector3, 0xC);
CHECK_SIZEOF_PS2(Vector3, 0x10);

inline Vector3 operator+(const Vector3 &left, const Vector3 &right) {
    return Vector3::Sum(left, right);
}

inline Vector3 operator-(const Vector3 &left, const Vector3 &right) {
    return Vector3::Difference(left, right);
}

inline Vector3 operator-(const Vector3 &vector) {
    return Vector3(-vector.x, -vector.y, -vector.z);
}

inline Vector3 operator*(const Vector3 &vector, float factor) {
    return Vector3::Product(vector, factor);
}

inline Vector3 operator*(float factor, const Vector3 &vector) {
    return Vector3::Product(vector, factor);
}

inline Vector3 operator/(const Vector3 &vector, float divisor) {
    return Vector3::Product(vector, 1.0f / divisor);
}

inline float Dot(const Vector3 &left, const Vector3 &right) {
    return left.Dot(right);
}

inline Vector3 Cross(const Vector3 &left, const Vector3 &right) {
    return left.Cross(right);
}

/* Rotate the vector about one axis by an angle in radians. */
Vector3 RotateX(const Vector3 &vector, float angle);
Vector3 RotateY(const Vector3 &vector, float angle);
Vector3 RotateZ(const Vector3 &vector, float angle);
float Distance(const Vector3 &left, const Vector3 &right);
float DistanceSquared(const Vector3 &left, const Vector3 &right);

/* The vector (0, 0, 0), built at startup (name inferred). */
extern const Vector3 g_zeroVector;

#endif
