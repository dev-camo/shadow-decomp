#ifndef GAME_FN_80015B60_H
#define GAME_FN_80015B60_H

#include "Game/fn_8040_vector_types.h"

struct RwMatrix;

/* Joint-chain helpers after Unk80015A7C's functions (placeholder names; the original names and the
 * owning file are unknown). The parameter roles are inferred from Player::Shadow::ShadowMotion's
 * calls: the matrices of a chain's joints, a target position, a frame matrix and the chain's
 * segment lengths. */
extern "C" {
/* Three-joint solvers (fn_80015B60, fn_80015DBC, fn_80015EC8; fn_80015DBC calls fn_80015EC8 with
 * bendPositive = false). All pointer arguments must be non-null. Returns 0.0f when target distance
 * is < 0.0001f; writes the extended three-joint pose and returns distance when out of reach
 * (dist > length2 + (length0 + length1)); otherwise returns 0.0f after writing first if the
 * quadratic discriminant is < 0.0f, or solves all three joints and returns distance. When solving
 * an in-reach target, length0 * length2 and cosTheta * (length0 + length2) + length1 must be
 * non-zero (original performs unchecked divisions). */
float fn_80015B60(Fn8040Matrix34 *first, Fn8040Matrix34 *second, Fn8040Matrix34 *third,
                  const Fn8040Vector3 *target, const Fn8040Matrix34 *frame, float length0,
                  float length1, float length2);
/* Returns 0.0f for value > 1.0f, half of lbl_805FAD38 (pi) for value < -1.0f, and acos(value) for
 * value in [-1.0f, 1.0f] (including -1.0f and 1.0f; behaviour from its body). */
float fn_80015D68(float value);
float fn_80015DBC(Fn8040Matrix34 *first, Fn8040Matrix34 *second, Fn8040Matrix34 *third,
                  const Fn8040Vector3 *target, const Fn8040Matrix34 *frame, float length0,
                  float length1, float length2);
/* Solves the two-joint chain first, second towards target from the node matrix, returning the
 * target distance or 0.0f when degenerate (behaviour inferred). All pointer arguments must be
 * non-null and length0 * length1 must be non-zero (fn_800162AC performs an unchecked division).
 * The reference is inferred: ShadowMotion passes the vector that fn_8040FB08 returns in place
 * (0x800B16E0-0x800B1704). The lengths are declared before target and node: in that order the
 * arguments of ShadowMotion's calls are evaluated as in the original (0x800B16EC-0x800B1700). */
float fn_80015DE0(Fn8040Matrix34 *first, Fn8040Matrix34 *second, float length0, float length1,
                  const Fn8040Vector3 &target, const Fn8040Matrix34 *node);
float fn_80015EC8(Fn8040Matrix34 *first, Fn8040Matrix34 *second, Fn8040Matrix34 *third,
                  const Fn8040Vector3 *target, const Fn8040Matrix34 *frame, float length0,
                  float length1, float length2, bool bendPositive);
/* Copies a row-major Fn8040Matrix34 into RwMatrix right/up/at/pos without modifying flags/pad
 * words (both pointers must be non-null). */
void fn_80016390(RwMatrix *dst, const Fn8040Matrix34 *src);
/* Copies RwMatrix right/up/at/pos into a row-major Fn8040Matrix34 (both pointers must be
 * non-null). */
void fn_80016414(Fn8040Matrix34 *dst, const RwMatrix *src);
}

#endif
