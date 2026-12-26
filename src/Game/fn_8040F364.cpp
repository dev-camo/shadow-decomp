/* Rotation and segment helpers (the unit's original file name is unknown): rotation vectors (angles
 * about the x, y and z axes) from direction vectors, the angle between two vectors, the projection
 * of a vector, the closest point on a segment, axis-angle matrices, and the conversions between
 * rotation vectors, matrices and quaternions. The names and the descriptions of behaviour are
 * inferred from the code. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include <cmath>

#include "Game/SharedConstants.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_80031568.h"
#include "Game/fn_8040_vector_types.h"

using Sonicteam::System::Geometry::Line;

Quat RotationToQuat(const UnkRotation3 *rotation, RotateOrder order) {
    Matrix34 matrix;
    matrix = lbl_805E0720;

    switch (order) {
    case ROTATE_ORDER_XYZ:
        matrix.RotateZ(rotation->z);
        matrix.RotateY(rotation->y);
        matrix.RotateX(rotation->x);
        break;
    case ROTATE_ORDER_YXZ:
        matrix.RotateZ(rotation->z);
        matrix.RotateX(rotation->x);
        matrix.RotateY(rotation->y);
        break;
    case ROTATE_ORDER_ZXY:
        matrix.RotateY(rotation->y);
        matrix.RotateX(rotation->x);
        matrix.RotateZ(rotation->z);
        break;
    }

    /* Matching workaround: constructing the return value explicitly keeps the original's temporary
     * and call of the copy constructor (USA (GUPE8P) 0x804103D0). With a bare return of the call,
     * the copy is elided. Revisit if another form gives the same code. */
    return Quat(Quat::FromMatrix(matrix));
}

/* Every order except ROTATE_ORDER_ZXY gives the zero vector; the cases of the other two are empty
 * in the original. */
UnkRotation3 QuatToRotation(const Quat &quaternion, RotateOrder order) {
    Matrix34 matrix(Matrix34::Rotation(quaternion));

    switch (order) {
    case ROTATE_ORDER_ZXY: {
        Vector3 rotatedUp;
        Vector3 rotatedForward;
        rotatedUp = matrix * Vector3(0.0f, 1.0f, 0.0f);

        rotatedForward = matrix * Vector3(0.0f, 0.0f, -1.0f);

        return ForwardUpToRotationZXY(rotatedForward, rotatedUp);
    }
    case ROTATE_ORDER_XYZ:
    case ROTATE_ORDER_YXZ:
        break;
    }
    return UnkRotation3(0.0f, 0.0f, 0.0f);
}

Vector3 RotateVector(const Vector3 &vector, const UnkRotation3 *rotation, RotateOrder order) {
    Vector3 rotated = vector;

    switch (order) {
    case ROTATE_ORDER_XYZ: {
        rotated = RotateX(rotated, rotation->x);
        rotated = RotateY(rotated, rotation->y);
        rotated = RotateZ(rotated, rotation->z);
        break;
    }
    case ROTATE_ORDER_YXZ: {
        rotated = RotateY(rotated, rotation->y);
        rotated = RotateX(rotated, rotation->x);
        rotated = RotateZ(rotated, rotation->z);
        break;
    }
    case ROTATE_ORDER_ZXY: {
        rotated = RotateZ(rotated, rotation->z);
        rotated = RotateX(rotated, rotation->x);
        rotated = RotateY(rotated, rotation->y);
        break;
    }
    }

    return rotated;
}

Matrix34 GetRotatedMatrix(const Matrix34 &matrix, const UnkRotation3 *rotation, RotateOrder order) {
    Matrix34 rotated;
    rotated = matrix;

    switch (order) {
    case ROTATE_ORDER_XYZ:
        rotated.RotateZ(rotation->z);
        rotated.RotateY(rotation->y);
        rotated.RotateX(rotation->x);
        break;
    case ROTATE_ORDER_YXZ:
        rotated.RotateZ(rotation->z);
        rotated.RotateX(rotation->x);
        rotated.RotateY(rotation->y);
        break;
    case ROTATE_ORDER_ZXY:
        rotated.RotateY(rotation->y);
        rotated.RotateX(rotation->x);
        rotated.RotateZ(rotation->z);
        break;
    }

    return rotated;
}

Matrix34 GetInverseRotatedMatrix(const Matrix34 *matrix, const UnkRotation3 *rotation,
                                 RotateOrder order) {
    Matrix34 rotated;
    rotated = *matrix;

    switch (order) {
    case ROTATE_ORDER_XYZ:
        rotated.RotateX(-rotation->x);
        rotated.RotateY(-rotation->y);
        rotated.RotateZ(-rotation->z);
        break;
    case ROTATE_ORDER_YXZ:
        rotated.RotateY(-rotation->y);
        rotated.RotateX(-rotation->x);
        rotated.RotateZ(-rotation->z);
        break;
    case ROTATE_ORDER_ZXY:
        rotated.RotateZ(-rotation->z);
        rotated.RotateX(-rotation->x);
        rotated.RotateY(-rotation->y);
        break;
    }

    return rotated;
}

Matrix34 fn_8040FD8C(const Vector3 &axis, float angle) {
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float sine = std::sin(angle);
    float cosine = std::cos(angle);
    float complement = 1.0f - cosine;

    return Matrix34(x * x * complement + cosine, x * y * complement - z * sine,
                    z * x * complement + y * sine, 0.0f, x * y * complement + z * sine,
                    y * y * complement + cosine, y * z * complement - x * sine, 0.0f,
                    z * x * complement - y * sine, y * z * complement + x * sine,
                    z * z * complement + cosine, 0.0f);
}

/* The closest point of the segment to the point; fraction receives its position along the segment
 * (0 at the start, 1 at the end, outside that range when the point lies beyond an end) unless it
 * is null. A segment too short to have a direction counts as fraction 1. */
Vector3 fn_8040FC78(float *fraction, const Line *segment, const Vector3 *point) {
    Vector3 direction(segment->end - segment->start);
    Vector3 toPoint(*point - segment->start);

    float lengthSquared = direction.LengthSquared();
    float t = fn_8000A950(lengthSquared) ? 1.0f : Dot(direction, toPoint) / lengthSquared;
    if (fraction) {
        *fraction = t;
    }

    if (t < 0.0f) {
        return segment->start;
    } else if (t > 1.0f) {
        return segment->end;
    } else {
        return segment->start + direction * t;
    }
}

Vector3 fn_8040FC3C(const Line *segment, const Vector3 *point) {
    return fn_8040FC78(0, segment, point);
}

bool fn_8040FB88(const Line *segment, const Vector3 *point) {
    Vector3 direction = segment->end - segment->start;

    if (Dot(*point - segment->start, direction) < 0.0f) {
        return false;
    }

    if (Dot(*point - segment->end, direction) > 0.0f) {
        return false;
    }
    return true;
}

Vector3 fn_8040FB08(const Matrix34 *matrix) {
    return Vector3(matrix->At(0, 3), matrix->At(1, 3), matrix->At(2, 3));
}

void fn_8040FAA0(Vector3 *translation, const Matrix34 *matrix) {
    translation->x = matrix->At(0, 3);
    translation->y = matrix->At(1, 3);
    translation->z = matrix->At(2, 3);
}

void fn_8040FA20(Matrix34 *matrix, const Vector3 &translation) {
    matrix->At(0, 3) = translation.x;
    matrix->At(1, 3) = translation.y;
    matrix->At(2, 3) = translation.z;
}

void fn_8040F990(Vector3 *parallel, Vector3 *perpendicular, const Vector3 &vector,
                 const Vector3 &onto) {
    float length = Dot(vector, onto);
    Vector3 projection = onto * length;

    if (perpendicular) {
        *perpendicular = vector - projection;
    }
    if (parallel) {
        *parallel = projection;
    }
}

float AngleBetween(const Vector3 *a, const Vector3 *b) {
    Vector3 normalizedA = a->Normalized();
    Vector3 normalizedB = b->Normalized();

    float cosine = Dot(normalizedA, normalizedB);
    if (cosine > 1.0f) {
        cosine = 1.0f;
    } else if (cosine < -1.0f) {
        cosine = -1.0f;
    }
    return std::acos(cosine);
}

UnkRotation3 ZAxisToRotation(const Vector3 *direction) {
    UnkRotation3 rotation;
    rotation.y = std::atan2(direction->x, direction->z);
    float reference;
    if (fn_8000A980(direction->x) > fn_8000A980(direction->z)) {
        reference = std::sin(rotation.y);
        rotation.x = std::atan2(-direction->y * reference, direction->x);
    } else {
        reference = std::cos(rotation.y);
        rotation.x = std::atan2(-direction->y * reference, direction->z);
    }
    if (reference < 0.0f) {
        rotation.x += (rotation.x < 0.0f) ? lbl_805FAD38 : -lbl_805FAD38;
    }
    rotation.z = 0.0f;
    return rotation;
}

UnkRotation2 ForwardToAngles(const Vector3 &direction) {
    UnkRotation2 rotation;
    float horizontalLength = std::sqrt(direction.x * direction.x + direction.z * direction.z);
    float yaw = std::atan2(-direction.x, -direction.z);
    float pitch = std::atan2(direction.y, horizontalLength);
    rotation.x = pitch;
    rotation.y = yaw;
    return rotation;
}

UnkRotation2 ZAxisToAngles(const Vector3 &direction) {
    UnkRotation2 rotation;
    float yaw = std::atan2(direction.x, direction.z);
    float pitch;
    float reference;
    if (fn_8000A980(direction.x) > fn_8000A980(direction.z)) {
        reference = std::sin(yaw);
        pitch = std::atan2(-direction.y * reference, direction.x);
    } else {
        reference = std::cos(yaw);
        pitch = std::atan2(-direction.y * reference, direction.z);
    }
    if (reference < 0.0f) {
        pitch += (pitch < 0.0f) ? lbl_805FAD38 : -lbl_805FAD38;
    }
    rotation.x = pitch;
    rotation.y = yaw;
    return rotation;
}

UnkRotation3 ForwardUpToRotation(const Vector3 *forward, const Vector3 *up, RotateOrder order) {
    switch (order) {
    case ROTATE_ORDER_XYZ:
        return ForwardUpToRotationXYZ(forward, up);
    case ROTATE_ORDER_ZXY:
        return ForwardUpToRotationZXY(*forward, *up);
    default:
        return UnkRotation3(0.0f, 0.0f, 0.0f);
    }
}

UnkRotation3 ForwardUpToRotationXYZ(const Vector3 *forward, const Vector3 *up) {
    UnkRotation3 rotation;
    Vector3 cross;
    Vector3 upCopy;
    Vector3 negatedForward;
    cross = Cross(*forward, *up);
    upCopy = *up;
    negatedForward = -*forward;

    rotation.z = std::atan2(cross.y, cross.x);
    float sine;
    float cosine;
    fn_80031568(&sine, &cosine, rotation.z);

    if (fn_8000A980(cross.x) > fn_8000A980(cross.y)) {
        rotation.y = std::atan2(-cross.z * cosine, cross.x);
        if (cosine < 0.0f) {
            rotation.y += (rotation.y < 0.0f) ? lbl_805FAD38 : -lbl_805FAD38;
        }
    } else {
        rotation.y = std::atan2(-cross.z * sine, cross.y);
        if (sine < 0.0f) {
            rotation.y += (rotation.y < 0.0f) ? lbl_805FAD38 : -lbl_805FAD38;
        }
    }

    rotation.x = std::atan2(negatedForward.x * sine - negatedForward.y * cosine,
                            upCopy.y * cosine - upCopy.x * sine);
    return rotation;
}

UnkRotation3 ForwardUpToRotationZXY(const Vector3 &forward, const Vector3 &up) {
    UnkRotation3 rotation;
    float horizontalLength = std::sqrt(forward.x * forward.x + forward.z * forward.z);
    float yaw = std::atan2(-forward.x, -forward.z);
    float pitch = std::atan2(forward.y, horizontalLength);

    Vector3 rotatedUp = RotateY(up, -yaw);
    rotatedUp = RotateX(rotatedUp, -pitch);
    float roll = std::atan2(-rotatedUp.x, rotatedUp.y);

    rotation.x = pitch;
    rotation.y = yaw;
    rotation.z = roll;
    return rotation;
}
