#ifndef GAME_GADGET_COMMON_THROWCONTAINER_H
#define GAME_GADGET_COMMON_THROWCONTAINER_H

#include "Game/Common/ScoreData.h"
#include "Game/Math/Geometry.h"
#include "Game/Gadget/Common/ContainerSpawn.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

class CharInfo;
class GadgetModelInfo;

/* The two functions that create a ThrowContainer::Container, the CONTAINER gadget's container after
 * it is thrown (class in ThrowContainer.cpp; names inferred; confirmed cdecl, free or static
 * member functions, in the North American Xbox release at 0x1BB3D0 and 0x1BB320).
 *
 * Both allocate 0x80 bytes and, only when the allocation succeeds, construct the container: a
 * ThrowObject that starts at position with the given velocity and acceleration, a swept sphere of
 * radius 5 units and the given range. It keeps model and, when the model is present, places it at
 * its own position at every update, rotated by a matrix built by multiplying the y, x and z
 * rotations in that order and scaled by scale; every update turns it further about its x axis by
 * spin times the update's dt. When the sweep returns a hit list, the container passes model and
 * modelIndex to SpawnContainerDebris and select and value to SpawnContainerContents. Then, and also
 * when it has moved further than its range, it passes its owner, when the owner still exists, and
 * scoreId to AddScore.
 *
 * The signatures are inferred: the bytes give the eight integer register arguments, the stack words
 * and the floats, but not the pointer or reference spellings or the const qualifiers. The place of
 * the floats among the parameters is from the North American Xbox release (0x1BB3D0 and 0x1BB320).
 * The owner and the acceleration are passed on to ThrowObject's constructor, and the model is
 * assigned to a model pointer; CreateThrowVacuumContainer's caller passes the owner and the
 * position as temporaries. */

/* The CONTAINER gadget's container calls it when it is thrown, with the thrower, its model, its
 * "model", "select" and "value" parameters, 0, 1, its character info's position, the angles of its
 * grab matrix, its character info's velocity, a scaled vector, 600 units and an id. The SECRET
 * CONTAINER gadget's container (ContainerSecret.h) calls it in the same way, with 0,
 * SELECT_SECRET and its "weapon" parameter in place of the three parameters, and the
 * WEAPON_CONTAINER gadget's container (ContainerWeapon.h) with its "kind" parameter,
 * SELECT_WEAPON and its "weapon" parameter. The HRD_CONTAINER gadget's container
 * (ContainerHard.h) calls it as the CONTAINER's does. The result is not kept. */
void CreateThrowContainer(const boost::weak_ptr<CharInfo> &owner,
                          const boost::shared_ptr<GadgetModelInfo> &model, int modelIndex,
                          Container::Select select, int value, float spin, float scale,
                          const Vector3 *position, const Angle3 *angles, const Vector3 *velocity,
                          const Vector3 &acceleration, float range, ScoreId scoreId);
/* The same with an acceleration of (0, 0, 0) and a range of 600 units; afterwards it passes the
 * container (null when the allocation failed) and COMMON_EFFECT_ENE_BULLET_B to
 * ThrowObject::StartEffect. VacuumContainer::Container's Shoot calls it with the character info
 * that pulls the container in, the model, the container's parameters, two floats, the object's
 * position and angles, its argument and an id. */
void CreateThrowVacuumContainer(const boost::weak_ptr<CharInfo> &owner,
                                const boost::shared_ptr<GadgetModelInfo> &model, int modelIndex,
                                Container::Select select, int value, float spin, float scale,
                                const Vector3 &position, const Angle3 *angles,
                                const Vector3 *velocity, ScoreId scoreId);

#endif
