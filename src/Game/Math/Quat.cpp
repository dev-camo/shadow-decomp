/* The functions of Quat (file name inferred from the class, see Matrix34.cpp). Definitions are in
 * reverse address order, because deferred inlining emits the last one first. */
#include "Game/Math/SineCosine.h"
#include "Game/Math/Geometry.h"
#include <cmath>

const Quat g_zeroQuat(0.0f, 0.0f, 0.0f, 0.0f);
const Quat g_identityQuat(0.0f, 0.0f, 0.0f, 1.0f);

static const int nextIndex[3] = {1, 2, 0};

void Quat::Add(const Quat &other) {
    x += other.x;
    y += other.y;
    z += other.z;
    w += other.w;
}

float Quat::Dot(const Quat &other) const {
    return x * other.x + y * other.y + z * other.z + w * other.w;
}

float Quat::LengthSquared() const {
    return x * x + y * y + z * z + w * w;
}

Quat Quat::Product(const Quat &left, const Quat &right) {
    return Quat(left.w * right.x + left.x * right.w + left.y * right.z - left.z * right.y,
                left.w * right.y + left.y * right.w + left.z * right.x - left.x * right.z,
                left.w * right.z + left.z * right.w + left.x * right.y - left.y * right.x,
                left.w * right.w - left.x * right.x - left.y * right.y - left.z * right.z);
}

void Quat::Normalize() {
    float lengthSquared = LengthSquared();
    if (lengthSquared >= 1.0e-5f) {
        float inverse = 1.0f / std::sqrt(lengthSquared);
        x *= inverse;
        y *= inverse;
        z *= inverse;
        w *= inverse;
    } else {
        x = y = z = w = 0.0f;
    }
}

Quat Quat::Product(const Quat &quat, float factor) {
    return Quat(quat.x * factor, quat.y * factor, quat.z * factor, quat.w * factor);
}

void Quat::SetIdentity() {
    x = 0.0f;
    y = 0.0f;
    z = 0.0f;
    w = 1.0f;
}

Quat Quat::FromAxisAngle(const Vector3 &axis, float angle) {
    float sine;
    float cosine;
    Vector3 unitAxis = axis.Normalized();
    GetSineCosine(&sine, &cosine, 0.5f * angle);
    return Quat(sine * unitAxis.x, sine * unitAxis.y, sine * unitAxis.z, cosine);
}

Quat Quat::FromMatrix(const Matrix34 &matrix) {
    float trace = matrix.At(0, 0) + matrix.At(1, 1) + matrix.At(2, 2);
    if (trace > 0.0f) {
        float root = std::sqrt(1.0f + trace);
        float scale = 0.5f / root;
        return Quat(scale * (matrix.At(2, 1) - matrix.At(1, 2)),
                    scale * (matrix.At(0, 2) - matrix.At(2, 0)),
                    scale * (matrix.At(1, 0) - matrix.At(0, 1)), 0.5f * root);
    } else {
        int i = 0;
        if (matrix.At(1, 1) > matrix.At(0, 0)) {
            i = 1;
        }
        if (matrix.At(2, 2) > matrix.At(i, i)) {
            i = 2;
        }
        int j = nextIndex[i];
        int k = nextIndex[j];
        float components[3];
        float root = std::sqrt(1.0f + (matrix.At(i, i) - (matrix.At(j, j) + matrix.At(k, k))));
        components[i] = 0.5f * root;
        if (root != 0.0f) {
            root = 0.5f / root;
        }
        components[j] = root * (matrix.At(i, j) + matrix.At(j, i));
        components[k] = root * (matrix.At(i, k) + matrix.At(k, i));
        return Quat(components[0], components[1], components[2],
                    root * (matrix.At(k, j) - matrix.At(j, k)));
    }
}

Quat Quat::Slerp(const Quat &from, const Quat &to, float t) {
    float dot = from.Dot(to);
    float fromWeight;
    float toWeight = 1.0f;
    if (dot < 0.0f) {
        dot = -dot;
        toWeight = -toWeight;
    }

    if (dot <= 0.99999f) {
        float angle = std::acos(dot);
        float sine = std::sin(angle);
        fromWeight = std::sin((1.0f - t) * angle) / sine;
        toWeight *= std::sin(t * angle) / sine;
    } else {
        fromWeight = 1.0f - t;
        toWeight *= t;
    }

    return Quat(fromWeight * from.x + toWeight * to.x, fromWeight * from.y + toWeight * to.y,
                fromWeight * from.z + toWeight * to.z, fromWeight * from.w + toWeight * to.w);
}
