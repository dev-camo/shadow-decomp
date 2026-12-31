/* The functions of Matrix34. Definitions are in reverse address order, because deferred inlining
 * emits the last one first. Copy is inlined into the copy constructor and the assignment, which
 * stay calls (see cflags_library in configure.py). The file name is inferred from the class: in the
 * GameCube releases the files of the library are in alphabetical order here, and the names of the
 * classes fit (Heap, Matrix34, MatrixStack, Plane, Quat, Vector2, Vector3). */
#include "Game/Math/SineCosine.h"
#include "Game/Math/Geometry.h"

/* Matching workaround: the original indexes all twelve floats as a single array. Using two
 * indices changes both accessors and the inlined copies. Portable builds keep each access
 * within its row. Revisit if the matrix storage is recovered as a flat array. */
float &Matrix34::At(int row, int column) {
#ifdef SHADOW_MATCHING
    float *elements = values[0];
    return elements[row * 4 + column];
#else
    return values[row][column];
#endif
}

float Matrix34::At(int row, int column) const {
#ifdef SHADOW_MATCHING
    const float *elements = values[0];
    return elements[row * 4 + column];
#else
    return values[row][column];
#endif
}

void Matrix34::Copy(const Matrix34 &other) {
#ifdef SHADOW_MATCHING
    float *to = values[0];
    const float *from = other.values[0];
    for (int i = 0; i < 12; i++) {
        to[i] = from[i];
    }
#else
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 4; ++column) {
            values[row][column] = other.values[row][column];
        }
    }
#endif
}

/* In both inverses, the first two terms of each translation cofactor determine which
 * product rounds before the fused addition. */
Matrix34 Matrix34::Inverse() const {
    const float (&m)[3][4] = values;

    /* Matching workaround: save the first-column entries for the second output row.
     * Reading both directly swaps the first two loads. Declaring the determinant after
     * cofactor00 changes the register allocation. Revisit with the matrix source. */
    const float m20 = m[2][0];
    const float m10 = m[1][0];
    const float m12m20 = m[1][2] * m20;
    const float m10m22 = m10 * m[2][2];

    float determinant;
    const float cofactor00 = m[1][1] * m[2][2] - m[1][2] * m[2][1];
    const float cofactor01 = m12m20 - m10m22;
    const float cofactor02 = m[1][0] * m[2][1] - m[1][1] * m[2][0];
    determinant = m[0][0] * cofactor00 + m[0][1] * cofactor01 + m[0][2] * cofactor02;
    if (determinant == 0.0f) {
        return *this;
    }

    const float scale = 1.0f / determinant;

    /* Entry [1][0] negates the subtraction in the opposite order. Reusing cofactor01
     * there would change the sign of zero for the identity matrix. */
    return Matrix34(scale * cofactor00, scale * -(m[0][1] * m[2][2] - m[0][2] * m[2][1]),
                    scale * (m[0][1] * m[1][2] - m[0][2] * m[1][1]),
                    scale * -(m[0][1] * m[1][2] * m[2][3] + m[0][2] * m[1][3] * m[2][1] +
                              m[0][3] * m[1][1] * m[2][2] - m[0][3] * m[1][2] * m[2][1] -
                              m[0][2] * m[1][1] * m[2][3] - m[0][1] * m[1][3] * m[2][2]),
                    scale * -(m10m22 - m12m20), scale * (m[0][0] * m[2][2] - m[0][2] * m20),
                    scale * -(m[0][0] * m[1][2] - m[0][2] * m10),
                    scale * (m[0][0] * m[1][2] * m[2][3] + m[0][2] * m[1][3] * m20 +
                             m[0][3] * m10 * m[2][2] - m[0][3] * m[1][2] * m20 -
                             m[0][2] * m10 * m[2][3] - m[0][0] * m[1][3] * m[2][2]),
                    scale * (m[1][0] * m[2][1] - m[1][1] * m[2][0]),
                    scale * -(m[0][0] * m[2][1] - m[0][1] * m[2][0]),
                    scale * (m[0][0] * m[1][1] - m[0][1] * m[1][0]),
                    scale * -(m[0][0] * m[1][1] * m[2][3] + m[0][1] * m[1][3] * m[2][0] +
                              m[0][3] * m[1][0] * m[2][1] - m[0][3] * m[1][1] * m[2][0] -
                              m[0][1] * m[1][0] * m[2][3] - m[0][0] * m[1][3] * m[2][1]));
}

/* Each output row depends on all three input rows. */
void Matrix34::Invert() {
    const float (&m)[3][4] = values;
    const float cofactor00 = m[1][1] * m[2][2] - m[1][2] * m[2][1];
    const float cofactor01 = m[1][2] * m[2][0] - m[1][0] * m[2][2];
    const float cofactor02 = m[1][0] * m[2][1] - m[1][1] * m[2][0];
    const float determinant = m[0][0] * cofactor00 + m[0][1] * cofactor01 + m[0][2] * cofactor02;
    if (determinant == 0.0f) {
        return;
    }

    const float scale = 1.0f / determinant;

    const float m00 = m[0][0];
    const float m01 = m[0][1];
    const float m02 = m[0][2];
    const float m03 = m[0][3];

    const float m10 = m[1][0];
    const float m11 = m[1][1];
    const float m12 = m[1][2];
    const float m13 = m[1][3];

    const float m20 = m[2][0];
    const float m21 = m[2][1];
    const float m22 = m[2][2];
    const float m23 = m[2][3];

    /* Matching workaround: these products also contribute to the translation.
     * Writing them out twice changes the determinant register. Revisit if the
     * original matrix code becomes available. */
    const float m01m12 = m01 * m12;
    const float m00m12 = m00 * m12;
    const float m00m11 = m00 * m11;

    values[0][0] = scale * (m11 * m22 - m12 * m21);
    values[0][1] = scale * -(m01 * m22 - m02 * m21);
    values[0][2] = scale * (m01m12 - m02 * m11);
    values[0][3] = scale * -(m23 * m01m12 + m02 * m13 * m21 + m03 * m11 * m22 - m03 * m12 * m21 -
                             m02 * m11 * m23 - m01 * m13 * m22);

    values[1][0] = scale * -(m10 * m22 - m12 * m20);
    values[1][1] = scale * (m00 * m22 - m02 * m20);
    values[1][2] = scale * -(m00m12 - m02 * m10);
    values[1][3] = scale * (m23 * m00m12 + m02 * m13 * m20 + m03 * m10 * m22 - m03 * m12 * m20 -
                            m02 * m10 * m23 - m00 * m13 * m22);

    values[2][0] = scale * (m10 * m21 - m11 * m20);
    values[2][1] = scale * -(m00 * m21 - m01 * m20);
    values[2][2] = scale * (m00m11 - m01 * m10);
    values[2][3] = scale * -(m23 * m00m11 + m01 * m13 * m20 + m03 * m10 * m21 - m03 * m11 * m20 -
                             m01 * m10 * m23 - m00 * m13 * m21);
}

void Matrix34::Multiply(const Matrix34 &other) {
    Matrix34 previous(*this);

    values[0][0] = previous.values[0][0] * other.values[0][0] +
                   previous.values[0][1] * other.values[1][0] +
                   previous.values[0][2] * other.values[2][0];
    values[0][1] = previous.values[0][0] * other.values[0][1] +
                   previous.values[0][1] * other.values[1][1] +
                   previous.values[0][2] * other.values[2][1];
    values[0][2] = previous.values[0][0] * other.values[0][2] +
                   previous.values[0][1] * other.values[1][2] +
                   previous.values[0][2] * other.values[2][2];
    values[0][3] = previous.values[0][0] * other.values[0][3] +
                   previous.values[0][1] * other.values[1][3] +
                   previous.values[0][2] * other.values[2][3] + previous.values[0][3];
    values[1][0] = previous.values[1][0] * other.values[0][0] +
                   previous.values[1][1] * other.values[1][0] +
                   previous.values[1][2] * other.values[2][0];
    values[1][1] = previous.values[1][0] * other.values[0][1] +
                   previous.values[1][1] * other.values[1][1] +
                   previous.values[1][2] * other.values[2][1];
    values[1][2] = previous.values[1][0] * other.values[0][2] +
                   previous.values[1][1] * other.values[1][2] +
                   previous.values[1][2] * other.values[2][2];
    values[1][3] = previous.values[1][0] * other.values[0][3] +
                   previous.values[1][1] * other.values[1][3] +
                   previous.values[1][2] * other.values[2][3] + previous.values[1][3];
    values[2][0] = previous.values[2][0] * other.values[0][0] +
                   previous.values[2][1] * other.values[1][0] +
                   previous.values[2][2] * other.values[2][0];
    values[2][1] = previous.values[2][0] * other.values[0][1] +
                   previous.values[2][1] * other.values[1][1] +
                   previous.values[2][2] * other.values[2][1];
    values[2][2] = previous.values[2][0] * other.values[0][2] +
                   previous.values[2][1] * other.values[1][2] +
                   previous.values[2][2] * other.values[2][2];
    values[2][3] = previous.values[2][0] * other.values[0][3] +
                   previous.values[2][1] * other.values[1][3] +
                   previous.values[2][2] * other.values[2][3] + previous.values[2][3];
}

Matrix34 Matrix34::Product(const Matrix34 &left, const Matrix34 &right) {
    return Matrix34(
        left.values[0][0] * right.values[0][0] + left.values[0][1] * right.values[1][0] +
            left.values[0][2] * right.values[2][0],
        left.values[0][0] * right.values[0][1] + left.values[0][1] * right.values[1][1] +
            left.values[0][2] * right.values[2][1],
        left.values[0][0] * right.values[0][2] + left.values[0][1] * right.values[1][2] +
            left.values[0][2] * right.values[2][2],
        left.values[0][0] * right.values[0][3] + left.values[0][1] * right.values[1][3] +
            left.values[0][2] * right.values[2][3] + left.values[0][3],
        left.values[1][0] * right.values[0][0] + left.values[1][1] * right.values[1][0] +
            left.values[1][2] * right.values[2][0],
        left.values[1][0] * right.values[0][1] + left.values[1][1] * right.values[1][1] +
            left.values[1][2] * right.values[2][1],
        left.values[1][0] * right.values[0][2] + left.values[1][1] * right.values[1][2] +
            left.values[1][2] * right.values[2][2],
        left.values[1][0] * right.values[0][3] + left.values[1][1] * right.values[1][3] +
            left.values[1][2] * right.values[2][3] + left.values[1][3],
        left.values[2][0] * right.values[0][0] + left.values[2][1] * right.values[1][0] +
            left.values[2][2] * right.values[2][0],
        left.values[2][0] * right.values[0][1] + left.values[2][1] * right.values[1][1] +
            left.values[2][2] * right.values[2][1],
        left.values[2][0] * right.values[0][2] + left.values[2][1] * right.values[1][2] +
            left.values[2][2] * right.values[2][2],
        left.values[2][0] * right.values[0][3] + left.values[2][1] * right.values[1][3] +
            left.values[2][2] * right.values[2][3] + left.values[2][3]);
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
    values[0][0] *= scale.x;
    values[0][1] *= scale.y;
    values[0][2] *= scale.z;
    values[1][0] *= scale.x;
    values[1][1] *= scale.y;
    values[1][2] *= scale.z;
    values[2][0] *= scale.x;
    values[2][1] *= scale.y;
    values[2][2] *= scale.z;
}

void Matrix34::Scale(float x, float y, float z) {
    values[0][0] *= x;
    values[0][1] *= y;
    values[0][2] *= z;
    values[1][0] *= x;
    values[1][1] *= y;
    values[1][2] *= z;
    values[2][0] *= x;
    values[2][1] *= y;
    values[2][2] *= z;
}

void Matrix34::SetIdentity() {
    *this = g_identityMatrix;
}

Vector3 Matrix34::TransformPoint(const Vector3 &point) const {
    return Vector3(
        values[0][0] * point.x + values[0][1] * point.y + values[0][2] * point.z + values[0][3],
        values[1][0] * point.x + values[1][1] * point.y + values[1][2] * point.z + values[1][3],
        values[2][0] * point.x + values[2][1] * point.y + values[2][2] * point.z + values[2][3]);
}

Vector3 Matrix34::TransformDirection(const Vector3 &direction) const {
    return Vector3(
        values[0][0] * direction.x + values[0][1] * direction.y + values[0][2] * direction.z,
        values[1][0] * direction.x + values[1][1] * direction.y + values[1][2] * direction.z,
        values[2][0] * direction.x + values[2][1] * direction.y + values[2][2] * direction.z);
}

void Matrix34::Translate(const Vector3 &offset) {
    values[0][3] += values[0][0] * offset.x + values[0][1] * offset.y + values[0][2] * offset.z;
    values[1][3] += values[1][0] * offset.x + values[1][1] * offset.y + values[1][2] * offset.z;
    values[2][3] += values[2][0] * offset.x + values[2][1] * offset.y + values[2][2] * offset.z;
}

void Matrix34::Translate(float x, float y, float z) {
    values[0][3] += values[0][0] * x + values[0][1] * y + values[0][2] * z;
    values[1][3] += values[1][0] * x + values[1][1] * y + values[1][2] * z;
    values[2][3] += values[2][0] * x + values[2][1] * y + values[2][2] * z;
}

Matrix34 Matrix34::Transposed() const {
    return Matrix34(values[0][0], values[1][0], values[2][0], 0.0f, values[0][1], values[1][1],
                    values[2][1], 0.0f, values[0][2], values[1][2], values[2][2], 0.0f);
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
