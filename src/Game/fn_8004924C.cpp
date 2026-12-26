/* The angles of a matrix's rotation for each rotate order, and the interpolation of an angle (the
 * original filename is unknown). */
#include "Game/SharedConstants.h"
#include "Game/SineCosine.h"
#include "Game/fn_8040_vector_types.h"
#include <cmath>

void GetRotZXY(UnkRotation3 *angles, const Matrix34 *matrix) {
    float sine;
    float cosine;
    float initialAngle = std::atan2(matrix->values[0][2], matrix->values[2][2]);
    angles->y = initialAngle;
    GetSineCosine(&sine, &cosine, initialAngle);

    float angle;
    if (std::fabs(matrix->values[2][2]) > std::fabs(matrix->values[0][2])) {
        angle = std::atan2(-matrix->values[1][2] * cosine, matrix->values[2][2]);
        if (cosine < 0.0f) {
            angle += (angle < 0.0f) ? g_pi : -g_pi;
        }
    } else {
        angle = std::atan2(-matrix->values[1][2] * sine, matrix->values[0][2]);
        if (sine < 0.0f) {
            angle += (angle < 0.0f) ? g_pi : -g_pi;
        }
    }
    angles->x = angle;
    angles->z = std::atan2(matrix->values[2][1] * sine - matrix->values[0][1] * cosine,
                           matrix->values[0][0] * cosine - matrix->values[2][0] * sine);
}

void GetRotYXZ(UnkRotation3 *angles, const Matrix34 *matrix) {
    float sine;
    float cosine;
    float initialAngle = std::atan2(-matrix->values[0][1], matrix->values[1][1]);
    angles->z = initialAngle;
    GetSineCosine(&sine, &cosine, initialAngle);

    float angle;
    if (std::fabs(matrix->values[1][1]) > std::fabs(matrix->values[0][1])) {
        angle = std::atan2(matrix->values[2][1] * cosine, matrix->values[1][1]);
        if (cosine < 0.0f) {
            angle += (angle < 0.0f) ? g_pi : -g_pi;
        }
    } else {
        angle = std::atan2(matrix->values[2][1] * sine, -matrix->values[0][1]);
        if (sine < 0.0f) {
            angle += (angle < 0.0f) ? g_pi : -g_pi;
        }
    }
    angles->x = angle;
    angles->y = std::atan2(matrix->values[0][2] * cosine + matrix->values[1][2] * sine,
                           matrix->values[0][0] * cosine + matrix->values[1][0] * sine);
}

void GetRotXYZ(UnkRotation3 *angles, const Matrix34 *matrix) {
    float sine;
    float cosine;
    float initialAngle = std::atan2(matrix->values[1][0], matrix->values[0][0]);
    angles->z = initialAngle;
    GetSineCosine(&sine, &cosine, initialAngle);

    float angle;
    if (std::fabs(matrix->values[0][0]) > std::fabs(matrix->values[1][0])) {
        angle = std::atan2(-matrix->values[2][0] * cosine, matrix->values[0][0]);
        if (cosine < 0.0f) {
            angle += (angle < 0.0f) ? g_pi : -g_pi;
        }
    } else {
        angle = std::atan2(-matrix->values[2][0] * sine, matrix->values[1][0]);
        if (sine < 0.0f) {
            angle += (angle < 0.0f) ? g_pi : -g_pi;
        }
    }
    angles->y = angle;
    angles->x = std::atan2(matrix->values[0][2] * sine - matrix->values[1][2] * cosine,
                           matrix->values[1][1] * cosine - matrix->values[0][1] * sine);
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
