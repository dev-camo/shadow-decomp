#ifndef GAME_GADGET_COMMON_THROWVACUUMBOMB_H
#define GAME_GADGET_COMMON_THROWVACUUMBOMB_H

#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

class CharInfo;
class GadgetModelInfo;

/* Allocates a ThrowVacuumBomb::Bomb task (0x78 bytes, attached to the Task tree via ThrowObject)
 * from owner, model, kind (0 = Bomb::BombBlast on a hit, 1 = HealingUnit::HealingBlast; other
 * values do nothing on hit), spin, scale, position, angles and velocity (with swept-sphere radius 5
 * units, zero acceleration, and range 600 units), and calls StartEffect(COMMON_EFFECT_ENE_BULLET_B)
 * on it. Both the Bomb allocation and the nested ThrowObjectImpl allocation in ThrowObject's
 * constructor must succeed (both are dereferenced without null checks), and angles and velocity
 * must be non-null (dereferenced in the constructor).
 *
 * Behaviour, name and signature are inferred from the body (USA (GUPE8P) 0x8033ED10; confirmed
 * cdecl, free or static member function, in the North American Xbox release at 0x1BB900) and its
 * caller in VacuumBomb.cpp. */
void CreateThrowVacuumBomb(const boost::weak_ptr<CharInfo> &owner,
                           const boost::shared_ptr<GadgetModelInfo> &model, int kind, float spin,
                           float scale, const Vector3 &position, const Angle3 *angles,
                           const Vector3 *velocity);

#endif
