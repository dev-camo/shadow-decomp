#ifndef GAME_MATRIX34_H
#define GAME_MATRIX34_H

#include "layout_check.h"

/* 3x4 matrix (three rows of rotation and translation) used by the fn_8040xxxx matrix helpers. The
 * original builds a whole matrix from twelve element values, which it evaluates before the first
 * store, and constructs its identity and zero matrices at startup, so the C++ view has a
 * twelve-value constructor and setter (names inferred). */
struct Matrix34 {
    Matrix34() {}
    Matrix34(const Matrix34 &other);
    Matrix34 &operator=(const Matrix34 &other);
    Matrix34 &operator*=(const Matrix34 &other);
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

    /* 0x00 */ float values[3][4];
};
CHECK_SIZEOF(Matrix34, 0x30);

#endif
