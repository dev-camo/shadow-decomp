/* The functions of Matrix34. Definitions are in reverse address order, because deferred inlining
 * emits the last one first. In the GameCube releases Copy is inlined into the copy constructor and
 * the assignment, which stay calls (see cflags_library in configure.py). In the PS2 release
 * (SLUS-21261) both call it. The file name is inferred from the class: in the GameCube releases the
 * files of the library are in alphabetical order here, and the names of the classes fit (Heap,
 * Matrix34, MatrixStack, Plane, Quat, Vector2, Vector3). */
#include "Game/Math/SineCosine.h"
#include "Game/Math/Geometry.h"

#ifndef SHADOW_MATCHING
static float Matrix34::*const s_elements[3][4] = {
    {&Matrix34::m00, &Matrix34::m01, &Matrix34::m02, &Matrix34::m03},
    {&Matrix34::m10, &Matrix34::m11, &Matrix34::m12, &Matrix34::m13},
    {&Matrix34::m20, &Matrix34::m21, &Matrix34::m22, &Matrix34::m23},
};
#endif

/* Matching workaround: the original reaches every element with one index from the first of them.
 * C++ does not define that for separate members, so portable builds look the member up. Revisit if
 * a build shows how the original declares the elements. */
float &Matrix34::At(int row, int column) {
#if defined(PLATFORM_PS2)
    return (&m00)[column * 4 + row];
#elif defined(SHADOW_MATCHING)
    /* cppcheck-suppress objectIndex ; m00 is the first of twelve floats in a row */
    return (&m00)[row * 4 + column];
#else
    return this->*s_elements[row][column];
#endif
}

float Matrix34::At(int row, int column) const {
#if defined(PLATFORM_PS2)
    return (&m00)[column * 4 + row];
#elif defined(SHADOW_MATCHING)
    /* cppcheck-suppress objectIndex ; m00 is the first of twelve floats in a row */
    return (&m00)[row * 4 + column];
#else
    return this->*s_elements[row][column];
#endif
}

void Matrix34::Copy(const Matrix34 &other) {
#if defined(PLATFORM_PS2)
    register const Matrix34 *source = &other;
    register Matrix34 *destination = this;
    // clang-format off
    asm {
        lq $6, 0x00(source)
        lq $7, 0x10(source)
        lq $8, 0x20(source)
        lq $9, 0x30(source)
        sq $6, 0x00(destination)
        sq $7, 0x10(destination)
        sq $8, 0x20(destination)
        sq $9, 0x30(destination)
    }
    // clang-format on
#elif defined(SHADOW_MATCHING)
    float *to = &m00;
    const float *from = &other.m00;
    for (int i = 0; i < 12; i++) {
        /* cppcheck-suppress objectIndex ; as above */
        to[i] = from[i];
    }
#else
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 4; ++column) {
            At(row, column) = other.At(row, column);
        }
    }
#endif
}

/* In both inverses, the first two terms of each translation cofactor determine which
 * product rounds before the fused addition. */
Matrix34 Matrix34::Inverse() const {
    /* Matching workaround: save the first-column entries for the second output row.
     * Reading both directly swaps the first two loads. Declaring the determinant after
     * cofactor00 changes the register allocation. Revisit with the matrix source. */
    const float saved20 = m20;
    const float saved10 = m10;
    const float m12m20 = m12 * saved20;
    const float m10m22 = saved10 * m22;

    float determinant;
    const float cofactor00 = m11 * m22 - m12 * m21;
    const float cofactor01 = m12m20 - m10m22;
    const float cofactor02 = m10 * m21 - m11 * m20;
    determinant = m00 * cofactor00 + m01 * cofactor01 + m02 * cofactor02;
    if (determinant == 0.0f) {
        return *this;
    }

    const float scale = 1.0f / determinant;

    /* Entry [1][0] negates the subtraction in the opposite order. Reusing cofactor01
     * there would change the sign of zero for the identity matrix. */
    return Matrix34(scale * cofactor00, scale * -(m01 * m22 - m02 * m21),
                    scale * (m01 * m12 - m02 * m11),
                    scale * -(m01 * m12 * m23 + m02 * m13 * m21 + m03 * m11 * m22 -
                              m03 * m12 * m21 - m02 * m11 * m23 - m01 * m13 * m22),
                    scale * -(m10m22 - m12m20), scale * (m00 * m22 - m02 * saved20),
                    scale * -(m00 * m12 - m02 * saved10),
                    scale * (m00 * m12 * m23 + m02 * m13 * saved20 + m03 * saved10 * m22 -
                             m03 * m12 * saved20 - m02 * saved10 * m23 - m00 * m13 * m22),
                    scale * (m10 * m21 - m11 * m20), scale * -(m00 * m21 - m01 * m20),
                    scale * (m00 * m11 - m01 * m10),
                    scale * -(m00 * m11 * m23 + m01 * m13 * m20 + m03 * m10 * m21 -
                              m03 * m11 * m20 - m01 * m10 * m23 - m00 * m13 * m21));
}

/* Each output row depends on all three input rows. */
void Matrix34::Invert() {
    const float cofactor00 = m11 * m22 - m12 * m21;
    const float cofactor01 = m12 * m20 - m10 * m22;
    const float cofactor02 = m10 * m21 - m11 * m20;
    const float determinant = m00 * cofactor00 + m01 * cofactor01 + m02 * cofactor02;
    if (determinant == 0.0f) {
        return;
    }

    const float scale = 1.0f / determinant;

    const float old00 = m00;
    const float old01 = m01;
    const float old02 = m02;
    const float old03 = m03;

    const float old10 = m10;
    const float old11 = m11;
    const float old12 = m12;
    const float old13 = m13;

    const float old20 = m20;
    const float old21 = m21;
    const float old22 = m22;
    const float old23 = m23;

    /* Matching workaround: these products also contribute to the translation.
     * Writing them out twice changes the determinant register. Revisit if the
     * original matrix code becomes available. */
    const float product01x12 = old01 * old12;
    const float product00x12 = old00 * old12;
    const float product00x11 = old00 * old11;

    m00 = scale * (old11 * old22 - old12 * old21);
    m01 = scale * -(old01 * old22 - old02 * old21);
    m02 = scale * (product01x12 - old02 * old11);
    m03 = scale * -(old23 * product01x12 + old02 * old13 * old21 + old03 * old11 * old22 -
                    old03 * old12 * old21 - old02 * old11 * old23 - old01 * old13 * old22);

    m10 = scale * -(old10 * old22 - old12 * old20);
    m11 = scale * (old00 * old22 - old02 * old20);
    m12 = scale * -(product00x12 - old02 * old10);
    m13 = scale * (old23 * product00x12 + old02 * old13 * old20 + old03 * old10 * old22 -
                   old03 * old12 * old20 - old02 * old10 * old23 - old00 * old13 * old22);

    m20 = scale * (old10 * old21 - old11 * old20);
    m21 = scale * -(old00 * old21 - old01 * old20);
    m22 = scale * (product00x11 - old01 * old10);
    m23 = scale * -(old23 * product00x11 + old01 * old13 * old20 + old03 * old10 * old21 -
                    old03 * old11 * old20 - old01 * old10 * old23 - old00 * old13 * old21);
#ifdef PLATFORM_PS2
    m30 = 0.0f;
    m31 = 0.0f;
    m32 = 0.0f;
    m33 = 1.0f;
#endif
}

void Matrix34::Multiply(const Matrix34 &other) {
    Matrix34 previous(*this);

    m00 = previous.m00 * other.m00 + previous.m01 * other.m10 + previous.m02 * other.m20;
    m01 = previous.m00 * other.m01 + previous.m01 * other.m11 + previous.m02 * other.m21;
    m02 = previous.m00 * other.m02 + previous.m01 * other.m12 + previous.m02 * other.m22;
    m03 = previous.m00 * other.m03 + previous.m01 * other.m13 + previous.m02 * other.m23 +
          previous.m03;
    m10 = previous.m10 * other.m00 + previous.m11 * other.m10 + previous.m12 * other.m20;
    m11 = previous.m10 * other.m01 + previous.m11 * other.m11 + previous.m12 * other.m21;
    m12 = previous.m10 * other.m02 + previous.m11 * other.m12 + previous.m12 * other.m22;
    m13 = previous.m10 * other.m03 + previous.m11 * other.m13 + previous.m12 * other.m23 +
          previous.m13;
    m20 = previous.m20 * other.m00 + previous.m21 * other.m10 + previous.m22 * other.m20;
    m21 = previous.m20 * other.m01 + previous.m21 * other.m11 + previous.m22 * other.m21;
    m22 = previous.m20 * other.m02 + previous.m21 * other.m12 + previous.m22 * other.m22;
    m23 = previous.m20 * other.m03 + previous.m21 * other.m13 + previous.m22 * other.m23 +
          previous.m23;
}

Matrix34 Matrix34::Product(const Matrix34 &left, const Matrix34 &right) {
    return Matrix34(left.m00 * right.m00 + left.m01 * right.m10 + left.m02 * right.m20,
                    left.m00 * right.m01 + left.m01 * right.m11 + left.m02 * right.m21,
                    left.m00 * right.m02 + left.m01 * right.m12 + left.m02 * right.m22,
                    left.m00 * right.m03 + left.m01 * right.m13 + left.m02 * right.m23 + left.m03,
                    left.m10 * right.m00 + left.m11 * right.m10 + left.m12 * right.m20,
                    left.m10 * right.m01 + left.m11 * right.m11 + left.m12 * right.m21,
                    left.m10 * right.m02 + left.m11 * right.m12 + left.m12 * right.m22,
                    left.m10 * right.m03 + left.m11 * right.m13 + left.m12 * right.m23 + left.m13,
                    left.m20 * right.m00 + left.m21 * right.m10 + left.m22 * right.m20,
                    left.m20 * right.m01 + left.m21 * right.m11 + left.m22 * right.m21,
                    left.m20 * right.m02 + left.m21 * right.m12 + left.m22 * right.m22,
                    left.m20 * right.m03 + left.m21 * right.m13 + left.m22 * right.m23 + left.m23);
}

void Matrix34::Rotate(const Quat &rotation) {
    Multiply(Rotation(rotation));
}

void Matrix34::RotateX(float angle) {
    Multiply(RotationX(angle));
}

void Matrix34::RotateY(float angle) {
    Multiply(RotationY(angle));
}

void Matrix34::RotateZ(float angle) {
    Multiply(RotationZ(angle));
}

void Matrix34::Scale(const Vector3 &scale) {
    m00 *= scale.x;
    m01 *= scale.y;
    m02 *= scale.z;
    m10 *= scale.x;
    m11 *= scale.y;
    m12 *= scale.z;
    m20 *= scale.x;
    m21 *= scale.y;
    m22 *= scale.z;
}

void Matrix34::Scale(float x, float y, float z) {
    m00 *= x;
    m01 *= y;
    m02 *= z;
    m10 *= x;
    m11 *= y;
    m12 *= z;
    m20 *= x;
    m21 *= y;
    m22 *= z;
}

void Matrix34::SetIdentity() {
    *this = g_identityMatrix;
}

Vector3 Matrix34::TransformPoint(const Vector3 &point) const {
    return Vector3(m00 * point.x + m01 * point.y + m02 * point.z + m03,
                   m10 * point.x + m11 * point.y + m12 * point.z + m13,
                   m20 * point.x + m21 * point.y + m22 * point.z + m23);
}

Vector3 Matrix34::TransformDirection(const Vector3 &direction) const {
    return Vector3(m00 * direction.x + m01 * direction.y + m02 * direction.z,
                   m10 * direction.x + m11 * direction.y + m12 * direction.z,
                   m20 * direction.x + m21 * direction.y + m22 * direction.z);
}

void Matrix34::Translate(const Vector3 &offset) {
    m03 += m00 * offset.x + m01 * offset.y + m02 * offset.z;
    m13 += m10 * offset.x + m11 * offset.y + m12 * offset.z;
    m23 += m20 * offset.x + m21 * offset.y + m22 * offset.z;
}

void Matrix34::Translate(float x, float y, float z) {
    m03 += m00 * x + m01 * y + m02 * z;
    m13 += m10 * x + m11 * y + m12 * z;
    m23 += m20 * x + m21 * y + m22 * z;
}

Matrix34 Matrix34::Transposed() const {
    return Matrix34(m00, m10, m20, 0.0f, m01, m11, m21, 0.0f, m02, m12, m22, 0.0f);
}

Matrix34 Matrix34::LookAt(const Vector3 &eye, const Vector3 &up, const Vector3 &target) {
    Vector3 zAxis = eye - target;
    zAxis.Normalize();

    Vector3 xAxis = up.Cross(zAxis);
    xAxis.Normalize();

    Vector3 yAxis = zAxis.Cross(xAxis);

    return Matrix34(xAxis.x, xAxis.y, xAxis.z, -eye.Dot(xAxis), yAxis.x, yAxis.y, yAxis.z,
                    -eye.Dot(yAxis), zAxis.x, zAxis.y, zAxis.z, -eye.Dot(zAxis));
}

Matrix34 Matrix34::Rotation(const Quat &rotation) {
    float scale = 2.0f / rotation.LengthSquared();
    float xs = rotation.x * scale;
    float ys = rotation.y * scale;
    float zs = rotation.z * scale;
    float wx = rotation.w * xs;
    float wy = rotation.w * ys;
    float wz = rotation.w * zs;
    float xx = rotation.x * xs;
    float xy = rotation.x * ys;
    float xz = rotation.x * zs;
    float yy = rotation.y * ys;
    float yz = rotation.y * zs;
    float zz = rotation.z * zs;

    return Matrix34(1.0f - (yy + zz), xy - wz, xz + wy, 0.0f, xy + wz, 1.0f - (xx + zz), yz - wx,
                    0.0f, xz - wy, yz + wx, 1.0f - (xx + yy), 0.0f);
}

Matrix34 Matrix34::RotationX(float angle) {
    float sine;
    float cosine;
    GetSineCosine(&sine, &cosine, angle);
    return Matrix34(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, cosine, -sine, 0.0f, 0.0f, sine, cosine, 0.0f);
}

Matrix34 Matrix34::RotationY(float angle) {
    float sine;
    float cosine;
    GetSineCosine(&sine, &cosine, angle);
    return Matrix34(cosine, 0.0f, sine, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, -sine, 0.0f, cosine, 0.0f);
}

Matrix34 Matrix34::RotationZ(float angle) {
    float sine;
    float cosine;
    GetSineCosine(&sine, &cosine, angle);
    return Matrix34(cosine, -sine, 0.0f, 0.0f, sine, cosine, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
}

Matrix34 Matrix34::Scaling(const Vector3 &scale) {
    return Matrix34(scale.x, 0.0f, 0.0f, 0.0f, 0.0f, scale.y, 0.0f, 0.0f, 0.0f, 0.0f, scale.z,
                    0.0f);
}

Matrix34 Matrix34::Translation(const Vector3 &offset) {
    return Matrix34(1.0f, 0.0f, 0.0f, offset.x, 0.0f, 1.0f, 0.0f, offset.y, 0.0f, 0.0f, 1.0f,
                    offset.z);
}

/* The two matrices are made at startup (a __sinit_ function and a .ctors entry). */
const Matrix34 g_identityMatrix(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
                                0.0f);
const Matrix34 g_zeroMatrix(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
