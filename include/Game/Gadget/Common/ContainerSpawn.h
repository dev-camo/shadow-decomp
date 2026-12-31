#ifndef GAME_GADGET_COMMON_CONTAINERSPAWN_H
#define GAME_GADGET_COMMON_CONTAINERSPAWN_H

#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"

class GadgetModelInfo;

/* Container break-effect and reward-spawn helpers (header and function names inferred) and the
 * enumeration that tells SpawnContainerContents what a container holds. */

namespace Container {

/* What a container holds, and what the value next to it means: the "select" parameter of the
 * CONTAINER and HRD_CONTAINER gadgets, named after its labels. An enumeration in the original too:
 * it is a word in the GameCube releases (USA (GUPE8P) 0x8027B88C) and a single byte in the PS2
 * release (SLUS-21261, 0x54F5A8), as the enumerations of the two compilers are. The type's name is
 * inferred. */
enum Select {
    SELECT_NONE = 0,
    SELECT_ITEM = 1,        /* the value is a SetItem::ItemBox::Type */
    SELECT_WEAPON = 2,      /* a Weapon::Kind::Id; WEAPON_CONTAINER always passes this one */
    SELECT_RING = 3,        /* the number of rings */
    SELECT_HEAL_UNIT = 4,   /* the value is not used */
    SELECT_ENERGY_CORE = 5, /* an EnergyCore::Type */
    /* Has no label; the SECRET CONTAINER gadget always passes it (name inferred from the gadget's).
     * The value is the weapon that appears when no special weapon is unlocked. */
    SELECT_SECRET = 6
};

} // namespace Container

/* Container break-effect helper (USA (GUPE8P) 0x8033E644; name and signature inferred; confirmed
 * cdecl, free or static member function, in the North American Xbox release at 0x190080):
 * - When model is non-null, looks up the parts modelIndex + 1000, +2000 and +3000 via
 *   GadgetModelInfo::GetPartInfo and gets the clump of each one that exists via
 *   ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET, clumpFile).
 * - If at least one clump is resolved, fills an EffectCrash3DParams from position and rotation,
 *   looks for the ground (FindGround) and throws clones of the clumps with SetEffectCrash3D.
 * - Reads the model's data (model->m_gadgetData) unconditionally; if it is non-null and has a sound
 *   with the id modelIndex, plays it at position via AudioManager::Instance()->Play(...).
 * - Finally plays COMMON_EFFECT_SMOKE at position (PlayCommonEffect).
 *
 * - Preconditions (unchecked in the bytes): model must be non-null (model->m_gadgetData is read
 *   without a null check even though the earlier clump lookup tests model), position and rotation
 *   must be non-null (position is passed to PlayCommonEffect/AudioManager::Play and both are
 *   dereferenced when any debris clump is present), ResourceManager::Instance() must be live when
 *   there is a debris part, and AudioManager::Instance() must return a live sound manager when
 *   there is a sound.
 *
 * - Callers: CONTAINER, HRD_CONTAINER, SECRET CONTAINER (ContainerSecret.h, modelIndex = 0),
 *   WEAPON_CONTAINER (ContainerWeapon.h, modelIndex = kind) and ThrowContainer::Container,
 *   with what those four passed to it. */
void SpawnContainerDebris(boost::shared_ptr<GadgetModelInfo> model, int modelIndex,
                          const Vector3 *position, const Angle3 *rotation);

/* Dispatches container rewards by select through a jump table (USA (GUPE8P) 0x8033E828; name and
 * signature inferred; confirmed cdecl, free or static member function, in the North American Xbox
 * release at 0x191A40):
 * - SELECT_NONE, or any value outside the enumeration (unsigned compare): returns without a call.
 * - SELECT_ITEM: SetItem::ItemBoxTask::Create with value, copies of position and rotation, and
 *   0.5f.
 * - SELECT_WEAPON: SpawnScatteringWeapon with position, rotation, the vector (0, 1, 0), value and
 *   -1.
 * - SELECT_RING: ScatteringRing::ScatteringRing::Create with a local ScatteringRingParams holding
 *   position and value as the ring count, and true (reads only position, not rotation).
 * - SELECT_HEAL_UNIT: HealingUnit::HealingUnit::Create with a copy of position whose Y is lowered
 *   by 10.0f, rotation and 500.0f (value is unused).
 * - SELECT_ENERGY_CORE: EnergyCore::EnergyCoreTask::Create with value, copies of position and
 *   rotation, and 500.0f.
 * - SELECT_SECRET: SpawnSecretWeapons with position, rotation, the vector (0, 1, 0) and value
 *   (spawns unlocked special weapons from save flags via SpawnScatteringWeapon, or falls back to
 *   value via SpawnScatteringWeapon when no unlocked-item calls to SpawnScatteringWeapon were
 *   made).
 *
 * Preconditions (unchecked in the bytes): position must be non-null for every value but
 * SELECT_NONE; rotation must be non-null for every value but SELECT_NONE and SELECT_RING.
 *
 * Callers: CONTAINER, HRD_CONTAINER, SECRET CONTAINER (SELECT_SECRET, value = weapon),
 * WEAPON_CONTAINER (SELECT_WEAPON, value = weapon) and ThrowContainer::Container, with what those
 * four passed to it. */
void SpawnContainerContents(Container::Select select, int value, const Vector3 *position,
                            const Angle3 *rotation);

#endif
