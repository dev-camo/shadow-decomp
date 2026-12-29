#ifndef GAME_GEOMETRY_H
#define GAME_GEOMETRY_H

#include "Game/Angle.h"
#include "Game/Matrix34.h"
#include "Game/Plane.h"
#include "Game/Quat.h"
#include "Game/RotateOrder.h"
#include "Game/Vector2.h"
#include "Game/Vector3.h"
#include "layout_check.h"

namespace Sonicteam {
namespace System {
namespace Geometry {

/* A line segment from start to end. The class name comes from RTTI: CatchStick's constructor
 * allocates one, runs the default constructor and stores it in a shared pointer whose counter
 * (vtable at USA (GUPE8P) 0x80525328) names the type Sonicteam::System::Geometry::Line. The member
 * names are inferred from the constructor at 0x80020A20, which copies both points, and from the
 * closest-point code in Geometry.cpp; ArkLaser::OnHitBefore constructs one and passes it to
 * GetClosestPointOnSegment. The default constructor leaves both points as they are, and the copy
 * constructor and the assignment copy them one after the other with the vector's copy constructor
 * and assignment; all three are called out of line (their copies at 0x80029DA4, 0x80021DE4 and
 * 0x8002CCF0), as the weapon stick does for its array of lines and the debug marker of
 * DebugMissionClearCollision for the lines it copies. The default constructor and the assignment
 * are inline: their kept copies sit in the RangeBox unit next to their first callers. */
struct Line {
    Line() {}
    Line(const Vector3 &start, const Vector3 &end);
    Line(const Line &other);
    Line &operator=(const Line &other) {
        start = other.start;
        end = other.end;
        return *this;
    }

    /* 0x00 */ Vector3 start;
    /* 0x0C */ Vector3 end;
};

/* A sphere. The name is inferred: the collision queries take a Line or one of these
 * (CollisionManager::FindHits, for example). Both constructors are inline; their kept copies are at
 * USA (GUPE8P) 0x8004E6CC in Render.cpp's object and at 0x80021C04 in CollisionManager.cpp's, each
 * behind its first caller. */
struct Sphere {
    Sphere() {}
    Sphere(const Vector3 *center, float radius) : center(*center), radius(radius) {}

    /* 0x0 */ Vector3 center;
    /* 0xC */ float radius;
};

} // namespace Geometry
} // namespace System
} // namespace Sonicteam
CHECK_SIZEOF(Sonicteam::System::Geometry::Line, 0x18);
CHECK_SIZEOF(Sonicteam::System::Geometry::Sphere, 0x10);

/* Rotations by the three angles of an Angle3, in radians. A RotateOrder says about which axis they
 * turn a vector first, second and last; a matrix is multiplied by the three rotations in the
 * opposite order. Pointers must be non-null (unchecked). The names are inferred, except those of
 * the three GetRot functions. */

/* Multiplies the matrix by the rotation. An inline function of the original: the only copy in the
 * GameCube releases (USA (GUPE8P) 0x8001E070) stands behind PathManager::LoadTransformedPath, the
 * first function in the link that calls it, and that of the North American Xbox release (0x37330)
 * among the functions of Game/RangeBox.cpp. */
inline void RotateMatrix(Matrix34 *matrix, const Angle3 *rotation, RotateOrder order) {
    switch (order) {
    case ROTATE_ORDER_XYZ:
        if (rotation->z != 0.0f) {
            *matrix *= Matrix34::RotationZ(rotation->z);
        }
        if (rotation->y != 0.0f) {
            *matrix *= Matrix34::RotationY(rotation->y);
        }
        if (rotation->x != 0.0f) {
            *matrix *= Matrix34::RotationX(rotation->x);
        }
        break;
    case ROTATE_ORDER_YXZ:
        if (rotation->z != 0.0f) {
            *matrix *= Matrix34::RotationZ(rotation->z);
        }
        if (rotation->x != 0.0f) {
            *matrix *= Matrix34::RotationX(rotation->x);
        }
        if (rotation->y != 0.0f) {
            *matrix *= Matrix34::RotationY(rotation->y);
        }
        break;
    case ROTATE_ORDER_ZXY:
        if (rotation->y != 0.0f) {
            *matrix *= Matrix34::RotationY(rotation->y);
        }
        if (rotation->x != 0.0f) {
            *matrix *= Matrix34::RotationX(rotation->x);
        }
        if (rotation->z != 0.0f) {
            *matrix *= Matrix34::RotationZ(rotation->z);
        }
        break;
    }
}

/* Sets the matrix to the rotation, with a zero translation. */
void SetRotationMatrix(Matrix34 *matrix, const Angle3 *rotation, RotateOrder order);
/* All three arm callbacks copy the result by value. In USA (GUPE8P), AimSoldierArm
 * is followed by Enemy::GetTimeScale and then this function at 0x8018F870.
 * The inline definition and const pointer parameter are inferred. */
inline Matrix34 GetRotationMatrix(const Angle3 *rotation, RotateOrder order) {
    Matrix34 matrix;
    SetRotationMatrix(&matrix, rotation, order);
    return matrix;
}
/* Returns the matrix multiplied by the rotation.
 *
 * The result by value and the const reference are inferred (the body passes matrix directly to
 * Matrix34::Copy without a null check, and Vehicle::BirdBase::AirBolt::UpdateWeaponMatrices at USA
 * (GUPE8P) 0x802CC4BC passes Matrix34::Translation's temporary directly as matrix). In that
 * release, 12 of its 13 call sites pass a stack slot for the result and copy it with Matrix34::Copy
 * right after the call, for example Weapon::ChaosSpear::ChaosSpear's UpdateMatrix at 0x802F0B30 and
 * 0x802F0B3C; the thirteenth (0x80237FDC) passes on the result pointer it was given. In
 * UpdateMatrix and in Katana's RequestBullet (0x80275E50) the slot lies below the slot of
 * Matrix34::Translation's result from the statement before, which is where this compiler puts the
 * temporary of a later statement. */
Matrix34 GetRotatedMatrix(const Matrix34 &matrix, const Angle3 *rotation, RotateOrder order);
/* Returns the matrix multiplied by the inverse rotation. As for GetRotatedMatrix, the return
 * by value is inferred. Vehicle::AirSaucer::OnMoveWithSurface (USA (GUPE8P) 0x801B0D34) passes
 * a stack slot below its two earlier matrix temporaries and copies the result with
 * Matrix34::Copy at 0x801B0D40. */
Matrix34 GetInverseRotatedMatrix(const Matrix34 *matrix, const Angle3 *rotation, RotateOrder order);
/* Returns the vector turned by the rotation. The reference is inferred (the code is that of a
 * pointer parameter): Boss::Camera's LamborghiniImpl::UpdatePoints passes a vector built for the
 * call, at r1+0x90 below its named locals (USA (GUPE8P) 0x8031A668-0x8031A694). A named vector is
 * placed among them instead and moves the other locals' stack offsets (measured); the instructions
 * are otherwise the same. */
Vector3 RotateVector(const Vector3 &vector, const Angle3 *rotation, RotateOrder order);
/* Returns the rotation as a quaternion. The result by value is inferred: SlerpRotation,
 * ThrowBombImpl::UpdateFlying, and PierrotBall::Update place the result in a call temporary's stack
 * slot below named locals and pass it straight to Quat's copy constructor. */
Quat RotationToQuat(const Angle3 *rotation, RotateOrder order);
/* Returns the angles of the quaternion's rotation for ROTATE_ORDER_ZXY, and zero angles for the
 * other two orders. The const reference is inferred: with it, SlerpRotation passes the result of
 * Quat::Slerp straight through and compiles to the original's argument order. */
Angle3 QuatToRotation(const Quat &quaternion, RotateOrder order);
/* Store the angles of the matrix's rotation for ROTATE_ORDER_ZXY, ROTATE_ORDER_YXZ and
 * ROTATE_ORDER_XYZ. The names are those of three functions in an unstripped PS2 binary of Sonic
 * Heroes, which do the same for an RwMatrix and three integer angles. */
void GetRotZXY(Angle3 *angles, const Matrix34 *matrix);
void GetRotYXZ(Angle3 *angles, const Matrix34 *matrix);
void GetRotXYZ(Angle3 *angles, const Matrix34 *matrix);

/* Returns the angle between the two vectors, 0 to pi. */
float AngleBetween(const Vector3 *a, const Vector3 *b);

/* Directions as angles in radians: the pitch turns about the x axis, the yaw about the y axis and
 * the roll about the z axis, and a vector is turned by the pitch before the yaw or the roll. The
 * forward direction is (0, 0, -1) and the up direction (0, 1, 0). Pointers must be non-null
 * (unchecked). GetAngleXY and GetAngleXZ have the names of two functions with the same formulas in
 * an unstripped PS2 binary of Sonic Heroes; the other names are inferred. */

/* Returns the pitch and the yaw that turn the forward direction into direction. The reference is
 * inferred (the code is that of a pointer parameter): the laser bullet's Update (USA (GUPE8P)
 * 0x80220DC4) and Weapon::Bullet::InitMotion (0x8005A290) pass a negated vector in place, its
 * temporary in the slot below the expression's result as for an argument bound to a reference; a
 * named vector passed by address takes the slots the other way round (measured on the laser
 * bullet). */
Angle2 ForwardToAngles(const Vector3 &direction);
/* Returns the pitch and the yaw that turn the z axis (0, 0, 1) into direction. The reference is
 * inferred (the code is that of a pointer parameter): six of the seven calls pass a temporary built
 * just before the call, five a negated vector and one a copy of a transformed point, and load the
 * result slot's address into r3 before the temporary's into r4 (USA (GUPE8P) calls at 0x80087624,
 * 0x800A4128, 0x801ACCEC, 0x801B07A4, 0x802F1D5C and 0x8030542C); the seventh (0x800AC5AC) passes a
 * member. */
Angle2 ZAxisToAngles(const Vector3 &direction);
/* The same angles with a zero roll added. */
Angle3 ZAxisToRotation(const Vector3 *direction);
/* Stores the same two angles. The const reference is inferred: TVehicleCarMove passes the result of
 * a negation directly. */
void GetAngleXY(const Vector3 &direction, float *pitch, float *yaw);
/* Stores the pitch and the roll that turn the up direction into direction. */
void GetAngleXZ(const Vector3 *direction, float *pitch, float *roll);
/* Returns the pitch and the yaw with a zero roll (its copy is at USA (GUPE8P) 0x800576CC; the
 * by-value result and the reference are inferred, the code is that of pointer parameters). */
inline Angle3 AnglesToRotation(const Angle2 &angles) {
    return Angle3(angles, 0.0f);
}
/* Return the rotation that turns the forward direction into forward and the up direction into up,
 * for ROTATE_ORDER_ZXY, for ROTATE_ORDER_XYZ and for order, where ROTATE_ORDER_YXZ gives zero
 * angles. The two directions are assumed to be perpendicular and of unit length (unchecked). The
 * references of the first are inferred from VacuumContainer::Container::Update, which passes two
 * temporaries in place (the code is that of pointer parameters). */
Angle3 ForwardUpToRotationZXY(const Vector3 &forward, const Vector3 &up);
Angle3 ForwardUpToRotationXYZ(const Vector3 *forward, const Vector3 *up);
Angle3 ForwardUpToRotation(const Vector3 *forward, const Vector3 *up, RotateOrder order);

/* Interpolation from one value to another (names inferred, except those of InterDivAngF and
 * InterDivPosF). t is 0 at from and 1 at to; when it lies outside this range, LerpVector,
 * SlerpRotation and SlerpMatrix return from or to. Pointers must be non-null (unchecked). */

/* Goes the shorter way round (NormalizeAngle). */
float LerpAngle(float from, float to, float t);
Vector3 LerpVector(const Vector3 *from, const Vector3 *to, float t);
/* Turns through quaternions. Between from and to only ROTATE_ORDER_ZXY gives a rotation; the other
 * orders give zero angles, as QuatToRotation does. */
Angle3 SlerpRotation(const Angle3 *from, const Angle3 *to, RotateOrder order, float t);
/* Turns through quaternions and moves linearly. The result by value is inferred (the code is that
 * of a result pointer): GravitySignBoard copies the result into its member with Matrix34::Copy, and
 * Player::Shadow::ShadowMotion copies it into a second stack matrix (USA (GUPE8P) 0x800B2018),
 * which a result temporary reproduces. */
Matrix34 SlerpMatrix(const Matrix34 *from, const Matrix34 *to, float t);
/* Return the value that divides the range between from and to in the ratio a to b. The first is for
 * angles and goes the shorter way round when they differ by at most one and a half turns (it
 * corrects the difference by one turn at most). The names are those of two functions that lie side
 * by side in an unstripped PS2 binary of Sonic Heroes and take the same arguments, the first with
 * integer angles.
 *
 * The second is an inline function here: no copy of it is known, and its callers contain the
 * formula of the first, not Sonic Heroes' (from * b + to * a) / (a + b). ElecCube and ElecSmallCube
 * divide by t + (1.0f - t) (USA (GUPE8P) 0x8021BDFC and 0x8021AF48), the sum of the last two
 * arguments that PathCtrl passes to InterDivAngF (0x80018564), and Vehicle::TVehicleCarMove, which
 * passes 1.0f as b to InterDivAngF, adds 1.0f to a in the operand order of a parameter
 * (0x801BD834). Written out at the seven places of its UpdateInput, the formula gives 152 or 158
 * words instead of 161. */
float InterDivAngF(float from, float to, float a, float b);
inline float InterDivPosF(float from, float to, float a, float b) {
    float difference = to - from;
    return from + difference * a / (a + b);
}

/* Translations of matrices and rotations about an axis, whose angle is in radians (names inferred).
 * The axis is assumed to be of unit length; it is not normalised. Pointers must be non-null
 * (unchecked). GetMatrixTranslation, GetAxisAngleMatrix and SetAxisAngleMatrix are in
 * Game/MatrixUtility.cpp and repeat what the functions of Game/Geometry.cpp do. */

/* Return or store the matrix's translation, its fourth column. */
Vector3 GetTranslation(const Matrix34 *matrix);
void GetTranslation(Vector3 *translation, const Matrix34 *matrix);
/* Do the same. The result by value and the const reference of the first are inferred (the code is
 * that of pointer parameters): the healing unit gadget takes the destination's address before the
 * call and assigns the result to it, and ThrowBombImpl's SetMatrix passes the product that
 * Matrix34::Product returns straight from its stack slot (USA (GUPE8P) 0x8020C454). */
Vector3 GetMatrixTranslation(const Matrix34 &matrix);
void GetMatrixTranslation(Vector3 *translation, const Matrix34 *matrix);
/* Stores translation in the matrix's fourth column. The const reference is inferred (the code is
 * that of a pointer parameter): Player::Shadow::ShadowMotion passes vectors built for the call in
 * place, for example the sum that the call at USA (GUPE8P) 0x800B4974 returns and the zero vector
 * at 0x800B2080-0x800B2098. */
void SetTranslation(Matrix34 *matrix, const Vector3 &translation);

/* Returns the matrix that turns by angle about axis. The result by value is inferred: in
 * Boss::Diablon::Parts::Beam's Aim the operator-> in the angle's expression stays a call (USA
 * (GUPE8P) 0x8031D320), where a function with an output pointer lets the compiler expand it. The
 * const reference is inferred: Vehicle::AirSaucer's turn helper passes the vector that
 * Vector3::Normalized returns straight to it (0x801B2A7C). */
Matrix34 AxisAngleToMatrix(const Vector3 &axis, float angle);
/* Return or store the same matrix. The const references are inferred (the code is that of pointer
 * parameters): Player::Shadow::ShadowMotion passes the axis that Vector3::Normalized returns in
 * place (USA (GUPE8P) 0x800B2154), and CameraModeGeneral the axes that its view's GetUpAxis and
 * GetSideAxis return, setting the matrix argument before the temporary's address (0x801C2414 and
 * 0x801C2488). */
Matrix34 GetAxisAngleMatrix(const Vector3 &axis, float angle);
void SetAxisAngleMatrix(Matrix34 *matrix, const Vector3 &axis, float angle);

typedef struct RwMatrixTag RwMatrix;
typedef struct RwFrame RwFrame;
/* Returns the RenderWare matrix as a Matrix34 whose columns are its right, up, at and pos vectors,
 * the reverse of ToRwMatrix (name inferred). The result by value is supported by the North
 * American Xbox release (0x27340), which returns the hidden result pointer in eax while callers
 * pass the result slot and matrix pointer on the stack (cdecl); in USA (GUPE8P) every caller
 * passes a stack slot, except ToMatrix34(RwFrame *), which forwards its own result pointer. */
Matrix34 ToMatrix34(const RwMatrix *matrix);
/* Returns the frame's local-to-world matrix (RwFrameGetLTM) as a Matrix34 (name inferred alongside
 * ToMatrix34(const RwMatrix *); frame and its root must be non-null). The North American Xbox
 * release places it right after ToMatrix34(const RwMatrix *) at 0x273F0 with the same cdecl
 * return-by-value convention (ret; callers clean the stack). */
Matrix34 ToMatrix34(RwFrame *frame);

/* Splits vector into its part along onto (parallel) and the remainder (perpendicular); either
 * output may be null (name inferred). onto is assumed to be of unit length; it is not normalised.
 * The const references are inferred: neither is checked for null, and VacuumEgg::Update passes the
 * vector that Matrix34::TransformDirection returns directly as onto (USA (GUPE8P)
 * 0x80277B40-0x80277B54). */
void SplitVector(Vector3 *parallel, Vector3 *perpendicular, const Vector3 &vector,
                 const Vector3 &onto);
/* Moves a position and its velocity on by duration under a constant acceleration and a drag
 * coefficient; without drag when it is not above 0 (name inferred; the formulas are in
 * IntegrateMotion.cpp). */
void IntegrateMotion(Vector3 *position, Vector3 *velocity, const Vector3 *acceleration, float drag,
                     float duration);

/* Distances to and between segments, and where they are reached (names inferred). Pointers must be
 * non-null (unchecked), except fraction and the outputs closest, closestA, closestB and hit, which
 * may be null. */

/* Return the segment's point closest to point. fraction receives the place of point's projection
 * along the segment: 0 at the start and 1 at the end, outside that range when it lies beyond an
 * end, and 1 for a segment whose squared length counts as 0 (IsNearZero). */
Vector3 GetClosestPointOnSegment(const Sonicteam::System::Geometry::Line *segment,
                                 const Vector3 *point);
Vector3 GetClosestPointOnSegment(float *fraction, const Sonicteam::System::Geometry::Line *segment,
                                 const Vector3 *point);
/* Whether point lies between the planes that stand at right angles on the segment's ends, or on one
 * of them. */
bool IsBetweenSegmentEnds(const Sonicteam::System::Geometry::Line *segment, const Vector3 *point);
/* Returns the squared distance from point to the line through the segment's ends; closest receives
 * the line's point nearest to point. It divides by the segment's squared length unchecked, so the
 * segment must not have zero length. */
float DistanceSquaredToLine(const Vector3 *point, const Sonicteam::System::Geometry::Line *segment,
                            Vector3 *closest);
/* Return the squared distance and the distance from point to the segment; closest receives the
 * segment's point nearest to point: the start when point projects before it, the end when it
 * projects at or past the end. */
float DistanceSquaredToSegment(const Vector3 *point,
                               const Sonicteam::System::Geometry::Line *segment, Vector3 *closest);
float DistanceToSegment(const Vector3 *point, const Sonicteam::System::Geometry::Line *segment,
                        Vector3 *closest);
/* Return the squared distance between the segments a and b; closestA and closestB receive the
 * points of a and b at that distance. directionA and directionB are the segments' unit directions,
 * which the first function computes. Parallel segments (each component of the directions' cross
 * product below 0.0001 in magnitude) are compared along a; otherwise the closest points of the two
 * lines are used, or DistanceSquaredToSegment from an end when they fall outside the segments. */
float DistanceSquaredBetweenSegments(const Sonicteam::System::Geometry::Line *a,
                                     const Sonicteam::System::Geometry::Line *b, Vector3 *closestA,
                                     Vector3 *closestB);
float DistanceSquaredBetweenSegments(const Sonicteam::System::Geometry::Line *a,
                                     const Sonicteam::System::Geometry::Line *b,
                                     const Vector3 *directionA, const Vector3 *directionB,
                                     Vector3 *closestA, Vector3 *closestB);
/* Whether the segment crosses the plane. With s and e as the signed distances of its start and its
 * end from the plane, the result is true when s is at least -0.0001 and s and e have opposite
 * signs; an end that lies exactly on the plane does not count. hit, unless it is null, then
 * receives start + (end - start) * s / (s + |e|), or the start when s + |e| is at most 0.0001 in
 * magnitude. That is the crossing point for a start in front of the plane. For a start just behind
 * it s is negative, and the point lies before the start instead. */
bool IntersectSegmentPlane(const Sonicteam::System::Geometry::Line *segment, const Plane *plane,
                           Vector3 *hit);

/* Solve equations and return whether they stored roots (names inferred). Nothing checks the stored
 * roots. Pointers must be non-null (unchecked). */

/* a * t * t + b * t + c = 0, with its two roots in no particular order. A double root goes in both,
 * and when c is zero the roots are -b / a and 0. When a is zero it solves b * t + c = 0 instead,
 * storing the root in both, and returns false when |b| is at most 0.0001. */
bool SolveQuadratic(float a, float b, float c, float *root0, float *root1);
/* t * t * t * t + b * t * t * t + c * t * t + d * t + e = 0, through a cubic equation and two
 * quadratic ones. When only one of the two quadratic equations has roots, its pair is stored in
 * both pairs. The result can be true with values that are no roots, because rounding can make the
 * number under one of its square roots negative (see the definition): for t * t * t * t + 1 = 0,
 * which has no real root, it stores -sqrt(2), 0, sqrt(2) and 0. RangeCylinder's swept sphere test
 * passes the coefficients of a sphere meeting the rim of a cap. */
bool SolveQuartic(float *root0, float *root1, float *root2, float *root3, float b, float c, float d,
                  float e);

#endif
