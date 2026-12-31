#ifndef GAME_MOTION_MOTIONUTILITY_H
#define GAME_MOTION_MOTIONUTILITY_H

#include "Game/Math/Geometry.h"

typedef struct RwMatrixTag RwMatrix;

/* Functions for the matrices of motions: conversions and the solvers of joint chains. No release
 * names them, so their names and the names of their parameters are inferred. All pointers must be
 * non-null. */

/* Convert between the matrices and vectors of the motion library and those of the game and of
 * RenderWare. Both sides have the layout of Matrix34 and Vector3 here, but the original has a
 * function for each direction: MotionMatrixToMatrix34 and Matrix34ToMotionMatrix have the same
 * code, and the game calls the first only for a matrix of a motion (MotionTransform::matrix,
 * _stMtnCallbackParam::matrix) and the second only for one that goes to a motion. */
void MotionVectorToVector3(Vector3 *vector, const Vector3 *motionVector);
void MotionMatrixToMatrix34(Matrix34 *matrix, const Matrix34 *motionMatrix);
void Matrix34ToMotionMatrix(Matrix34 *motionMatrix, const Matrix34 *matrix);
/* These two copy right, up, at and pos, and not the flags and the padding of an RwMatrix. */
void MotionMatrixToRwMatrix(RwMatrix *rwMatrix, const Matrix34 *motionMatrix);
void RwMatrixToMotionMatrix(Matrix34 *motionMatrix, const RwMatrix *rwMatrix);

/* Turn a chain of two or three joints so that its end reaches target (inverse kinematics; IK is the
 * original's word, as in Player::IKEventArgs). The chain starts at the position of frame, and each
 * joint gets a matrix whose z axis points along its segment; frame also gives the plane in which
 * the chain bends. All of them return the distance from frame to target, or 0.0f when it is smaller
 * than 0.0001f; the matrices are not written then.
 *
 * The two-joint chain needs length0 * length1 != 0. When the target is too far away or too near,
 * the chain is straight or folded (GetTriangleAngle limits the cosine). The reference and the place
 * of the lengths are inferred from ShadowMotion's calls: they pass the vector that GetTranslation
 * returns (USA (GUPE8P) 0x800B16E0 to 0x800B1704), and in this order the compiler evaluates their
 * arguments as in the original.
 *
 * In the three-joint chain the second and the third joint bend by the same angle. With bendPositive
 * the first joint turns in the positive direction about its x axis and the other two turn back in
 * the negative one; without it, it is the other way round. When the target is too far away, the
 * chain is straight. When the target is too near, there is no solution: only first is written then,
 * and the result is 0.0f. The divisors 4 * length0 * length2 and cos(angle) * (length0 + length2) +
 * length1 must not be 0. */
float SolveTwoJointIK(Matrix34 *first, Matrix34 *second, float length0, float length1,
                      const Vector3 &target, const Matrix34 *frame);
float SolveThreeJointIK(Matrix34 *first, Matrix34 *second, Matrix34 *third, float length0,
                        float length1, float length2, const Vector3 *target, const Matrix34 *frame,
                        bool bendPositive);
/* SolveThreeJointIK with bendPositive = false. */
float SolveThreeJointIKNegative(Matrix34 *first, Matrix34 *second, Matrix34 *third, float length0,
                                float length1, float length2, const Vector3 *target,
                                const Matrix34 *frame);
/* The same with bendPositive = true for a chain whose segments point along the negative z axes. */
float SolveThreeJointIKReversed(Matrix34 *first, Matrix34 *second, Matrix34 *third, float length0,
                                float length1, float length2, const Vector3 *target,
                                const Matrix34 *frame);

#endif
