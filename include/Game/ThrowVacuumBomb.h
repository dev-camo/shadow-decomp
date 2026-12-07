#ifndef GAME_THROWVACUUMBOMB_H
#define GAME_THROWVACUUMBOMB_H

#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

class CharInfo;
class GadgetModelInfo;

extern "C" {
/* Allocates a ThrowVacuumBomb::Bomb task (0x78 bytes, attached to the Task tree via ThrowObject)
 * from owner, model, kind (0 = bomb blast via fn_800ED9E8, 1 = healing blast via fn_80107060;
 * other values do nothing on hit), position, angles, velocity, spin and scale (with swept-sphere
 * radius 5.0f, zero acceleration, and range 600.0f), and calls StartEffect(0x254) on it.
 * Both the Bomb allocation and the nested ThrowObjectImpl allocation in ThrowObject's constructor
 * must succeed (both are dereferenced without null checks), and angles and velocity must be
 * non-null (dereferenced in the constructor).
 *
 * Behaviour and signature inferred from the body (USA (GUPE8P) 0x8033ED10) and its caller in
 * Game/VacuumBomb.cpp. */
void fn_8033ED10(const boost::weak_ptr<CharInfo> &owner,
                 const boost::shared_ptr<GadgetModelInfo> &model, int kind,
                 const Fn8040Vector3 &position, const UnkRotation3 *angles,
                 const Fn8040Vector3 *velocity, float spin, float scale);
}

#endif
