/* The angles of a matrix's rotation for each rotate order, and the interpolation of an angle. The
 * file name is inferred from the contents and the link order: most files of this folder are linked
 * in alphabetical order, and this one stands between main.cpp and MatrixUtility.cpp. */
#include "Game/Math/SharedConstants.h"
#include "Game/Math/SineCosine.h"
#include "Game/Math/Geometry.h"
#include <cmath>

void GetRotZXY(Angle3 *angles, const Matrix34 *matrix) {
    float sine;
    float cosine;
    float initialAngle = std::atan2(matrix->m02, matrix->m22);
    angles->y = initialAngle;
    GetSineCosine(&sine, &cosine, initialAngle);

    float angle;
    if (std::fabs(matrix->m22) > std::fabs(matrix->m02)) {
        angle = std::atan2(-matrix->m12 * cosine, matrix->m22);
        if (cosine < 0.0f) {
            angle += (angle < 0.0f) ? g_pi : -g_pi;
        }
    } else {
        angle = std::atan2(-matrix->m12 * sine, matrix->m02);
        if (sine < 0.0f) {
            angle += (angle < 0.0f) ? g_pi : -g_pi;
        }
    }
    angles->x = angle;
    angles->z = std::atan2(matrix->m21 * sine - matrix->m01 * cosine,
                           matrix->m00 * cosine - matrix->m20 * sine);
}

void GetRotYXZ(Angle3 *angles, const Matrix34 *matrix) {
    float sine;
    float cosine;
    float initialAngle = std::atan2(-matrix->m01, matrix->m11);
    angles->z = initialAngle;
    GetSineCosine(&sine, &cosine, initialAngle);

    float angle;
    if (std::fabs(matrix->m11) > std::fabs(matrix->m01)) {
        angle = std::atan2(matrix->m21 * cosine, matrix->m11);
        if (cosine < 0.0f) {
            angle += (angle < 0.0f) ? g_pi : -g_pi;
        }
    } else {
        angle = std::atan2(matrix->m21 * sine, -matrix->m01);
        if (sine < 0.0f) {
            angle += (angle < 0.0f) ? g_pi : -g_pi;
        }
    }
    angles->x = angle;
    angles->y = std::atan2(matrix->m02 * cosine + matrix->m12 * sine,
                           matrix->m00 * cosine + matrix->m10 * sine);
}

void GetRotXYZ(Angle3 *angles, const Matrix34 *matrix) {
    float sine;
    float cosine;
    float initialAngle = std::atan2(matrix->m10, matrix->m00);
    angles->z = initialAngle;
    GetSineCosine(&sine, &cosine, initialAngle);

    float angle;
    if (std::fabs(matrix->m00) > std::fabs(matrix->m10)) {
        angle = std::atan2(-matrix->m20 * cosine, matrix->m00);
        if (cosine < 0.0f) {
            angle += (angle < 0.0f) ? g_pi : -g_pi;
        }
    } else {
        angle = std::atan2(-matrix->m20 * sine, matrix->m10);
        if (sine < 0.0f) {
            angle += (angle < 0.0f) ? g_pi : -g_pi;
        }
    }
    angles->y = angle;
    angles->x = std::atan2(matrix->m02 * sine - matrix->m12 * cosine,
                           matrix->m11 * cosine - matrix->m01 * sine);
}

float InterDivAngF(float from, float to, float a, float b) {
    float difference = to - from;
    if (difference < -g_pi) {
        difference += 2.0f * g_pi;
    } else if (difference > g_pi) {
        difference -= 2.0f * g_pi;
    }
    return from + difference * a / (a + b);
}
