#ifndef GAME_MATH_VECTOR2_H
#define GAME_MATH_VECTOR2_H

#include "layout_check.h"

/* Two floats: a position on the screen, or an offset in a plane. The name comes from the game's
 * EffCmdVector2Exec class. See Vector3 for the names of the functions and the form of the
 * operators. */
struct Vector2 {
    Vector2() {}
    Vector2(float x_, float y_) : x(x_), y(y_) {}

    void Clear();
    void Add(const Vector2 &other);
    /* Scales the vector to length 1. A vector shorter than 1e-6 becomes zero. */
    void Normalize();

    float Length() const;
    float LengthSquared() const;
    float Dot(const Vector2 &other) const;

    static Vector2 Sum(const Vector2 &left, const Vector2 &right);
    static Vector2 Difference(const Vector2 &left, const Vector2 &right);
    static Vector2 Product(const Vector2 &vector, float factor);

    /* 0x00 */ float x;
    /* 0x04 */ float y;
};
CHECK_SIZEOF(Vector2, 0x8);

inline Vector2 operator+(const Vector2 &left, const Vector2 &right) {
    return Vector2::Sum(left, right);
}

inline Vector2 operator-(const Vector2 &left, const Vector2 &right) {
    return Vector2::Difference(left, right);
}

inline Vector2 operator*(const Vector2 &vector, float factor) {
    return Vector2::Product(vector, factor);
}

/* The vector (0, 0), built at startup (name inferred). */
extern const Vector2 g_zeroVector2;

#endif
