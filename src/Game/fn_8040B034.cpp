/* 3x4 matrix helpers (the unit's original file name is unknown): matrices of translation, scale and
 * rotation, products, inverses, and the identity and zero matrices that are built at startup.
 * Function names stay fn_ placeholders; descriptions of behaviour are inferred. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). The file is
 * compiled with automatic inlining (see configure.py), so fn_8040C148 below is expanded where it is
 * called and the matrix's copy constructor and assignment, which call it, stay calls. */
#include "Game/fn_8040_vector_types.h"

extern "C" {

/* Matching workaround: the original indexes all twelve floats as a single array. Using two
 * indices changes both accessors and the inlined copies. Portable builds keep each access
 * within its row. Revisit if the matrix storage is recovered as a flat array. */
float *fn_8040C17C(Fn8040Matrix34 *matrix, int row, int column) {
#ifdef SHADOW_MATCHING
    float *elements = matrix->values[0];
    return &elements[row * 4 + column];
#else
    return &matrix->values[row][column];
#endif
}

float fn_8040C168(const Fn8040Matrix34 *matrix, int row, int column) {
#ifdef SHADOW_MATCHING
    const float *elements = matrix->values[0];
    return elements[row * 4 + column];
#else
    return matrix->values[row][column];
#endif
}

void fn_8040C148(Fn8040Matrix34 *destination, const Fn8040Matrix34 *source) {
#ifdef SHADOW_MATCHING
    float *to = destination->values[0];
    const float *from = source->values[0];
    for (int i = 0; i < 12; i++) {
        to[i] = from[i];
    }
#else
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 4; ++column) {
            destination->values[row][column] = source->values[row][column];
        }
    }
#endif
}

/* In both inverses, the first two terms of each translation cofactor determine which
 * product rounds before the fused addition. */
Fn8040Matrix34 fn_8040BEF8(const Fn8040Matrix34 *source) {
    const float (&m)[3][4] = source->values;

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
        return *source;
    }

    const float scale = 1.0f / determinant;

    /* Entry [1][0] negates the subtraction in the opposite order. Reusing cofactor01
     * there would change the sign of zero for the identity matrix. */
    return Fn8040Matrix34(scale * cofactor00, scale * -(m[0][1] * m[2][2] - m[0][2] * m[2][1]),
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
void fn_8040BCD4(Fn8040Matrix34 *matrix) {
    const float (&m)[3][4] = matrix->values;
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

    matrix->values[0][0] = scale * (m11 * m22 - m12 * m21);
    matrix->values[0][1] = scale * -(m01 * m22 - m02 * m21);
    matrix->values[0][2] = scale * (m01m12 - m02 * m11);
    matrix->values[0][3] = scale * -(m23 * m01m12 + m02 * m13 * m21 + m03 * m11 * m22 -
                                     m03 * m12 * m21 - m02 * m11 * m23 - m01 * m13 * m22);

    matrix->values[1][0] = scale * -(m10 * m22 - m12 * m20);
    matrix->values[1][1] = scale * (m00 * m22 - m02 * m20);
    matrix->values[1][2] = scale * -(m00m12 - m02 * m10);
    matrix->values[1][3] = scale * (m23 * m00m12 + m02 * m13 * m20 + m03 * m10 * m22 -
                                    m03 * m12 * m20 - m02 * m10 * m23 - m00 * m13 * m22);

    matrix->values[2][0] = scale * (m10 * m21 - m11 * m20);
    matrix->values[2][1] = scale * -(m00 * m21 - m01 * m20);
    matrix->values[2][2] = scale * (m00m11 - m01 * m10);
    matrix->values[2][3] = scale * -(m23 * m00m11 + m01 * m13 * m20 + m03 * m10 * m21 -
                                     m03 * m11 * m20 - m01 * m10 * m23 - m00 * m13 * m21);
}

void fn_8040BAC4(Fn8040Matrix34 *matrix, const Fn8040Matrix34 &other) {
    Fn8040Matrix34 previous(*matrix);

    matrix->values[0][0] = previous.values[0][0] * other.values[0][0] +
                           previous.values[0][1] * other.values[1][0] +
                           previous.values[0][2] * other.values[2][0];
    matrix->values[0][1] = previous.values[0][0] * other.values[0][1] +
                           previous.values[0][1] * other.values[1][1] +
                           previous.values[0][2] * other.values[2][1];
    matrix->values[0][2] = previous.values[0][0] * other.values[0][2] +
                           previous.values[0][1] * other.values[1][2] +
                           previous.values[0][2] * other.values[2][2];
    matrix->values[0][3] = previous.values[0][0] * other.values[0][3] +
                           previous.values[0][1] * other.values[1][3] +
                           previous.values[0][2] * other.values[2][3] + previous.values[0][3];
    matrix->values[1][0] = previous.values[1][0] * other.values[0][0] +
                           previous.values[1][1] * other.values[1][0] +
                           previous.values[1][2] * other.values[2][0];
    matrix->values[1][1] = previous.values[1][0] * other.values[0][1] +
                           previous.values[1][1] * other.values[1][1] +
                           previous.values[1][2] * other.values[2][1];
    matrix->values[1][2] = previous.values[1][0] * other.values[0][2] +
                           previous.values[1][1] * other.values[1][2] +
                           previous.values[1][2] * other.values[2][2];
    matrix->values[1][3] = previous.values[1][0] * other.values[0][3] +
                           previous.values[1][1] * other.values[1][3] +
                           previous.values[1][2] * other.values[2][3] + previous.values[1][3];
    matrix->values[2][0] = previous.values[2][0] * other.values[0][0] +
                           previous.values[2][1] * other.values[1][0] +
                           previous.values[2][2] * other.values[2][0];
    matrix->values[2][1] = previous.values[2][0] * other.values[0][1] +
                           previous.values[2][1] * other.values[1][1] +
                           previous.values[2][2] * other.values[2][1];
    matrix->values[2][2] = previous.values[2][0] * other.values[0][2] +
                           previous.values[2][1] * other.values[1][2] +
                           previous.values[2][2] * other.values[2][2];
    matrix->values[2][3] = previous.values[2][0] * other.values[0][3] +
                           previous.values[2][1] * other.values[1][3] +
                           previous.values[2][2] * other.values[2][3] + previous.values[2][3];
}

void fn_8040B8FC(Fn8040Matrix34 *result, const Fn8040Matrix34 *left, const Fn8040Matrix34 *right) {
    result->Set(
        left->values[0][0] * right->values[0][0] + left->values[0][1] * right->values[1][0] +
            left->values[0][2] * right->values[2][0],
        left->values[0][0] * right->values[0][1] + left->values[0][1] * right->values[1][1] +
            left->values[0][2] * right->values[2][1],
        left->values[0][0] * right->values[0][2] + left->values[0][1] * right->values[1][2] +
            left->values[0][2] * right->values[2][2],
        left->values[0][0] * right->values[0][3] + left->values[0][1] * right->values[1][3] +
            left->values[0][2] * right->values[2][3] + left->values[0][3],
        left->values[1][0] * right->values[0][0] + left->values[1][1] * right->values[1][0] +
            left->values[1][2] * right->values[2][0],
        left->values[1][0] * right->values[0][1] + left->values[1][1] * right->values[1][1] +
            left->values[1][2] * right->values[2][1],
        left->values[1][0] * right->values[0][2] + left->values[1][1] * right->values[1][2] +
            left->values[1][2] * right->values[2][2],
        left->values[1][0] * right->values[0][3] + left->values[1][1] * right->values[1][3] +
            left->values[1][2] * right->values[2][3] + left->values[1][3],
        left->values[2][0] * right->values[0][0] + left->values[2][1] * right->values[1][0] +
            left->values[2][2] * right->values[2][0],
        left->values[2][0] * right->values[0][1] + left->values[2][1] * right->values[1][1] +
            left->values[2][2] * right->values[2][1],
        left->values[2][0] * right->values[0][2] + left->values[2][1] * right->values[1][2] +
            left->values[2][2] * right->values[2][2],
        left->values[2][0] * right->values[0][3] + left->values[2][1] * right->values[1][3] +
            left->values[2][2] * right->values[2][3] + left->values[2][3]);
}

void fn_8040B8C0(Fn8040Matrix34 *matrix, const Fn8040Vector4 *quaternion) {
    fn_8040BAC4(matrix, fn_8040B228(*quaternion));
}

void fn_8040B884(Fn8040Matrix34 *matrix, float angle) {
    fn_8040BAC4(matrix, fn_8040B1B0(angle));
}

void fn_8040B848(Fn8040Matrix34 *matrix, float angle) {
    fn_8040BAC4(matrix, fn_8040B138(angle));
}

void fn_8040B80C(Fn8040Matrix34 *matrix, float angle) {
    fn_8040BAC4(matrix, fn_8040B0C0(angle));
}

void fn_8040B790(Fn8040Matrix34 *matrix, const Fn8040Vector3 &scale) {
    matrix->values[0][0] *= scale.x;
    matrix->values[0][1] *= scale.y;
    matrix->values[0][2] *= scale.z;
    matrix->values[1][0] *= scale.x;
    matrix->values[1][1] *= scale.y;
    matrix->values[1][2] *= scale.z;
    matrix->values[2][0] *= scale.x;
    matrix->values[2][1] *= scale.y;
    matrix->values[2][2] *= scale.z;
}

void fn_8040B720(Fn8040Matrix34 *matrix, float x, float y, float z) {
    matrix->values[0][0] *= x;
    matrix->values[0][1] *= y;
    matrix->values[0][2] *= z;
    matrix->values[1][0] *= x;
    matrix->values[1][1] *= y;
    matrix->values[1][2] *= z;
    matrix->values[2][0] *= x;
    matrix->values[2][1] *= y;
    matrix->values[2][2] *= z;
}

void fn_8040B6F8(Fn8040Matrix34 *matrix) {
    *matrix = lbl_805E0720;
}

Fn8040Vector3 fn_8040B67C(const Fn8040Matrix34 &matrix, const Fn8040Vector3 &vector) {
    return Fn8040Vector3(matrix.values[0][0] * vector.x + matrix.values[0][1] * vector.y +
                             matrix.values[0][2] * vector.z + matrix.values[0][3],
                         matrix.values[1][0] * vector.x + matrix.values[1][1] * vector.y +
                             matrix.values[1][2] * vector.z + matrix.values[1][3],
                         matrix.values[2][0] * vector.x + matrix.values[2][1] * vector.y +
                             matrix.values[2][2] * vector.z + matrix.values[2][3]);
}

Fn8040Vector3 fn_8040B618(const Fn8040Matrix34 &matrix, const Fn8040Vector3 &vector) {
    return Fn8040Vector3(matrix.values[0][0] * vector.x + matrix.values[0][1] * vector.y +
                             matrix.values[0][2] * vector.z,
                         matrix.values[1][0] * vector.x + matrix.values[1][1] * vector.y +
                             matrix.values[1][2] * vector.z,
                         matrix.values[2][0] * vector.x + matrix.values[2][1] * vector.y +
                             matrix.values[2][2] * vector.z);
}

void fn_8040B59C(Fn8040Matrix34 *matrix, const Fn8040Vector3 &offset) {
    matrix->values[0][3] += matrix->values[0][0] * offset.x + matrix->values[0][1] * offset.y +
                            matrix->values[0][2] * offset.z;
    matrix->values[1][3] += matrix->values[1][0] * offset.x + matrix->values[1][1] * offset.y +
                            matrix->values[1][2] * offset.z;
    matrix->values[2][3] += matrix->values[2][0] * offset.x + matrix->values[2][1] * offset.y +
                            matrix->values[2][2] * offset.z;
}

void fn_8040B52C(Fn8040Matrix34 *matrix, float x, float y, float z) {
    matrix->values[0][3] +=
        matrix->values[0][0] * x + matrix->values[0][1] * y + matrix->values[0][2] * z;
    matrix->values[1][3] +=
        matrix->values[1][0] * x + matrix->values[1][1] * y + matrix->values[1][2] * z;
    matrix->values[2][3] +=
        matrix->values[2][0] * x + matrix->values[2][1] * y + matrix->values[2][2] * z;
}

void fn_8040B4D0(Fn8040Matrix34 *destination, const Fn8040Matrix34 *source) {
    destination->Set(source->values[0][0], source->values[1][0], source->values[2][0], 0.0f,
                     source->values[0][1], source->values[1][1], source->values[2][1], 0.0f,
                     source->values[0][2], source->values[1][2], source->values[2][2], 0.0f);
}

Fn8040Matrix34 fn_8040B33C(const Fn8040Vector3 &eye, const Fn8040Vector3 &up,
                           const Fn8040Vector3 &target) {
    Fn8040Vector3 zAxis = eye - target;
    fn_8040CE74(&zAxis);

    Fn8040Vector3 xAxis = fn_8040CFB8(up, zAxis);
    fn_8040CE74(&xAxis);

    Fn8040Vector3 yAxis = fn_8040CFB8(zAxis, xAxis);

    return Fn8040Matrix34(xAxis.x, xAxis.y, xAxis.z, -fn_8040CF90(eye, xAxis), yAxis.x, yAxis.y,
                          yAxis.z, -fn_8040CF90(eye, yAxis), zAxis.x, zAxis.y, zAxis.z,
                          -fn_8040CF90(eye, zAxis));
}

Fn8040Matrix34 fn_8040B228(const Fn8040Vector4 &quaternion) {
    float scale = 2.0f / fn_8040CA84(&quaternion);
    float xs = quaternion.x * scale;
    float ys = quaternion.y * scale;
    float zs = quaternion.z * scale;
    float wx = quaternion.w * xs;
    float wy = quaternion.w * ys;
    float wz = quaternion.w * zs;
    float xx = quaternion.x * xs;
    float xy = quaternion.x * ys;
    float xz = quaternion.x * zs;
    float yy = quaternion.y * ys;
    float yz = quaternion.y * zs;
    float zz = quaternion.z * zs;

    return Fn8040Matrix34(1.0f - (yy + zz), xy - wz, xz + wy, 0.0f, xy + wz, 1.0f - (xx + zz),
                          yz - wx, 0.0f, xz - wy, yz + wx, 1.0f - (xx + yy), 0.0f);
}

Fn8040Matrix34 fn_8040B1B0(float angle) {
    float sine;
    float cosine;
    fn_80031568(&sine, &cosine, angle);
    return Fn8040Matrix34(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, cosine, -sine, 0.0f, 0.0f, sine, cosine,
                          0.0f);
}

Fn8040Matrix34 fn_8040B138(float angle) {
    float sine;
    float cosine;
    fn_80031568(&sine, &cosine, angle);
    return Fn8040Matrix34(cosine, 0.0f, sine, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, -sine, 0.0f, cosine,
                          0.0f);
}

Fn8040Matrix34 fn_8040B0C0(float angle) {
    float sine;
    float cosine;
    fn_80031568(&sine, &cosine, angle);
    return Fn8040Matrix34(cosine, -sine, 0.0f, 0.0f, sine, cosine, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
                          0.0f);
}

Fn8040Matrix34 fn_8040B07C(const Fn8040Vector3 &scale) {
    return Fn8040Matrix34(scale.x, 0.0f, 0.0f, 0.0f, 0.0f, scale.y, 0.0f, 0.0f, 0.0f, 0.0f, scale.z,
                          0.0f);
}

Fn8040Matrix34 fn_8040B034(const Fn8040Vector3 &translation) {
    return Fn8040Matrix34(1.0f, 0.0f, 0.0f, translation.x, 0.0f, 1.0f, 0.0f, translation.y, 0.0f,
                          0.0f, 1.0f, translation.z);
}
}

/* The two matrices are made at startup (a __sinit_ function and a .ctors entry). */
Fn8040Matrix34 lbl_805E0720(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
Fn8040Matrix34 lbl_805E0750(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
