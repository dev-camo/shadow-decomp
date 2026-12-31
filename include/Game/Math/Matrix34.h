#ifndef GAME_MATH_MATRIX34_H
#define GAME_MATH_MATRIX34_H

#include "Game/Math/Quat.h"
#include "Game/Math/Vector3.h"
#include "layout_check.h"

/* A transform of three rows and four columns: a rotation, which may be scaled, and a translation in
 * the last column. It transforms column vectors, so a product applies its right factor first.
 *
 * The names of the class and its functions are inferred from what they do. Which functions are
 * members is known from the Xbox version of the game: there a member function receives its object
 * in ecx, for example Copy at 0x30F1D0, Invert at 0x30F220 and RotateZ at 0x310810 in the North
 * American release. The static functions take no object there. They could also be plain functions.
 *
 * The operators are inline functions that call the named ones. The game keeps an out-of-line copy
 * of the assignment (USA (GUPE8P) 0x80325384) and of both products (0x8001E044 and 0x8007E4E8). */
struct Matrix34 {
    Matrix34() {}
    Matrix34(const Matrix34 &other) {
        Copy(other);
    }
    /* Stores the elements itself: delegating to Set changes the startup code of the identity and
     * zero matrices (37 instead of 29 instructions). */
    Matrix34(float m00, float m01, float m02, float m03, float m10, float m11, float m12, float m13,
             float m20, float m21, float m22, float m23) {
        values[0][0] = m00;
        values[0][1] = m01;
        values[0][2] = m02;
        values[0][3] = m03;
        values[1][0] = m10;
        values[1][1] = m11;
        values[1][2] = m12;
        values[1][3] = m13;
        values[2][0] = m20;
        values[2][1] = m21;
        values[2][2] = m22;
        values[2][3] = m23;
    }

    Matrix34 &operator=(const Matrix34 &other) {
        Copy(other);
        return *this;
    }
    /* Inferred: an operator-> in the argument stays a call at USA (GUPE8P) 0x801FBF40 and
     * 0x800A6E34, as in the argument of an inline function. */
    Matrix34 &operator*=(const Matrix34 &other) {
        Multiply(other);
        return *this;
    }

    void Set(float m00, float m01, float m02, float m03, float m10, float m11, float m12, float m13,
             float m20, float m21, float m22, float m23) {
        values[0][0] = m00;
        values[0][1] = m01;
        values[0][2] = m02;
        values[0][3] = m03;
        values[1][0] = m10;
        values[1][1] = m11;
        values[1][2] = m12;
        values[1][3] = m13;
        values[2][0] = m20;
        values[2][1] = m21;
        values[2][2] = m22;
        values[2][3] = m23;
    }
    void SetIdentity();
    void Copy(const Matrix34 &other);

    float &At(int row, int column);
    float At(int row, int column) const;

    /* These change the matrix to matrix * other, so that the new transform is applied first. */
    void Multiply(const Matrix34 &other);
    void Rotate(const Quat &rotation);
    void RotateX(float angle);
    void RotateY(float angle);
    void RotateZ(float angle);
    void Scale(const Vector3 &scale);
    void Scale(float x, float y, float z);
    void Translate(const Vector3 &offset);
    void Translate(float x, float y, float z);

    /* Inverts the matrix. A matrix whose computed determinant is zero stays as it is. */
    void Invert();
    /* The inverse, or a copy of the matrix when the computed determinant is zero. */
    Matrix34 Inverse() const;
    /* The transpose of the rotation, without a translation. */
    Matrix34 Transposed() const;

    Vector3 TransformPoint(const Vector3 &point) const;
    /* Applies the rotation and scale only. */
    Vector3 TransformDirection(const Vector3 &direction) const;

    static Matrix34 Product(const Matrix34 &left, const Matrix34 &right);
    static Matrix34 Rotation(const Quat &rotation);
    static Matrix34 RotationX(float angle);
    static Matrix34 RotationY(float angle);
    static Matrix34 RotationZ(float angle);
    static Matrix34 Scaling(const Vector3 &scale);
    static Matrix34 Translation(const Vector3 &offset);
    /* The view from eye towards target. */
    static Matrix34 LookAt(const Vector3 &eye, const Vector3 &up, const Vector3 &target);

    /* 0x00 */ float values[3][4];
};
CHECK_SIZEOF(Matrix34, 0x30);

/* Applies right first. */
inline Matrix34 operator*(const Matrix34 &left, const Matrix34 &right) {
    return Matrix34::Product(left, right);
}

inline Vector3 operator*(const Matrix34 &matrix, const Vector3 &point) {
    return matrix.TransformPoint(point);
}

/* The identity and the matrix of zeros, both built at startup (names inferred). */
extern const Matrix34 g_identityMatrix;
extern const Matrix34 g_zeroMatrix;

#endif
