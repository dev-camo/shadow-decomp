/* The functions of Vector3 (file name inferred from the class, see Matrix34.cpp). Definitions are
 * in reverse address order, because deferred inlining emits the last one first. */
#include "Game/Math/Vector3.h"

#include <cmath>

const Vector3 g_zeroVector(0.0f, 0.0f, 0.0f);

void Vector3::Add(const Vector3 &other) {
    x += other.x;
    y += other.y;
    z += other.z;
}

Vector3 Vector3::Cross(const Vector3 &other) const {
    return Vector3(y * other.z - z * other.y, z * other.x - x * other.z, x * other.y - y * other.x);
}

float Vector3::Dot(const Vector3 &other) const {
    return x * other.x + y * other.y + z * other.z;
}

float Vector3::Length() const {
    return std::sqrt(x * x + y * y + z * z);
}

float Vector3::LengthSquared() const {
    return x * x + y * y + z * z;
}

Vector3 Vector3::Normalized() const {
    Vector3 result = *this;
    result.Normalize();
    return result;
}

float Vector3::Normalize() {
    float length = Length();

    if (length < 1e-6f) {
        *this = g_zeroVector;
        return 0.0f;
    }

    x /= length;
    y /= length;
    z /= length;
    return length;
}

void Vector3::Clear() {
#ifdef PLATFORM_PS2
    /* The register vf0 always holds (0, 0, 0, 1). */
    register Vector3 *destination = this;
    // clang-format off
    asm {
        sqc2 vf0, 0(destination)
    }
    // clang-format on
#else
    z = 0.0f;
    y = 0.0f;
    x = 0.0f;
#endif
}

void Vector3::Scale(float factor) {
    x *= factor;
    y *= factor;
    z *= factor;
}

void Vector3::Subtract(const Vector3 &other) {
    x -= other.x;
    y -= other.y;
    z -= other.z;
}

Vector3 Vector3::Sum(const Vector3 &left, const Vector3 &right) {
    return Vector3(left.x + right.x, left.y + right.y, left.z + right.z);
}

Vector3 Vector3::Product(const Vector3 &vector, float factor) {
    return Vector3(vector.x * factor, vector.y * factor, vector.z * factor);
}

Vector3 Vector3::Difference(const Vector3 &left, const Vector3 &right) {
    return Vector3(left.x - right.x, left.y - right.y, left.z - right.z);
}
