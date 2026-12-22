/* The functions of the two-component vector (the original file name is unknown). Definitions are in
 * reverse address order, because deferred inlining emits the last one first. */
#include "Game/Vector2.h"
#include <cmath>

Vector2 lbl_805F1358(0.0f, 0.0f);

void Vector2::Add(const Vector2 &other) {
    x += other.x;
    y += other.y;
}

float Vector2::Dot(const Vector2 &other) const {
    return x * other.x + y * other.y;
}

float Vector2::Length() const {
    return std::sqrt(x * x + y * y);
}

float Vector2::LengthSquared() const {
    return x * x + y * y;
}

void Vector2::Normalize() {
    float length = Length();

    if (length < 1e-6f) {
        x = lbl_805F1358.x;
        y = lbl_805F1358.y;
    } else {
        x /= length;
        y /= length;
    }
}

void Vector2::Clear() {
    y = 0.0f;
    x = 0.0f;
}

Vector2 Vector2::Sum(const Vector2 &left, const Vector2 &right) {
    return Vector2(left.x + right.x, left.y + right.y);
}

Vector2 Vector2::Product(const Vector2 &vector, float factor) {
    return Vector2(vector.x * factor, vector.y * factor);
}

Vector2 Vector2::Difference(const Vector2 &left, const Vector2 &right) {
    return Vector2(left.x - right.x, left.y - right.y);
}
