/* Matrices that turn about an axis, the translation of a matrix and a test of a vector. The names
 * of the functions are inferred, and so is that of the file, from the contents and the link order:
 * most files of this folder are linked in alphabetical order, and this one stands between Math.cpp
 * and Memory.cpp. Definitions are in reverse address order, because deferred inlining emits the
 * last one first. */
#include <cmath>

#include "Game/Math/NearZero.h"
#include "Game/Math/Geometry.h"

void SetAxisAngleMatrix(Matrix34 *matrix, const Vector3 &axis, float angle) {
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float sine = std::sin(angle);
    float cosine = std::cos(angle);
    float oneMinusCosine = 1.0f - cosine;

    matrix->At(0, 0) = oneMinusCosine * (x * x) + cosine;
    matrix->At(1, 0) = oneMinusCosine * (x * y) + z * sine;
    matrix->At(2, 0) = oneMinusCosine * (z * x) - y * sine;
    matrix->At(0, 1) = oneMinusCosine * (x * y) - z * sine;
    matrix->At(1, 1) = oneMinusCosine * (y * y) + cosine;
    matrix->At(2, 1) = oneMinusCosine * (y * z) + x * sine;
    matrix->At(0, 2) = oneMinusCosine * (z * x) + y * sine;
    matrix->At(1, 2) = oneMinusCosine * (y * z) - x * sine;
    matrix->At(2, 2) = oneMinusCosine * (z * z) + cosine;
    matrix->At(0, 3) = 0.0f;
    matrix->At(1, 3) = 0.0f;
    matrix->At(2, 3) = 0.0f;
}

Matrix34 GetAxisAngleMatrix(const Vector3 &axis, float angle) {
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float sine = std::sin(angle);
    float cosine = std::cos(angle);
    float oneMinusCosine = 1.0f - cosine;

    return Matrix34(x * x * oneMinusCosine + cosine, x * y * oneMinusCosine - z * sine,
                    z * x * oneMinusCosine + y * sine, 0.0f, x * y * oneMinusCosine + z * sine,
                    y * y * oneMinusCosine + cosine, y * z * oneMinusCosine - x * sine, 0.0f,
                    z * x * oneMinusCosine - y * sine, y * z * oneMinusCosine + x * sine,
                    z * z * oneMinusCosine + cosine, 0.0f);
}

Vector3 GetMatrixTranslation(const Matrix34 &matrix) {
    return Vector3(matrix.At(0, 3), matrix.At(1, 3), matrix.At(2, 3));
}

void GetMatrixTranslation(Vector3 *translation, const Matrix34 *matrix) {
    translation->x = matrix->At(0, 3);
    translation->y = matrix->At(1, 3);
    translation->z = matrix->At(2, 3);
}

bool IsZero(const Vector3 &v) {
    if (IsZero(v.x) && IsZero(v.y) && IsZero(v.z)) {
        return true;
    }
    return false;
}
