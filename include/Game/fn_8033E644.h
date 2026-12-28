#ifndef GAME_FN_8033E644_H
#define GAME_FN_8033E644_H

#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"

class GadgetModelInfo;

/* This header declares fn_8033E644 and fn_8033E828, the container break-effect and reward-spawn
 * helpers. */
extern "C" {
/* Container break-effect helper (USA (GUPE8P) 0x8033E644; original name unknown):
 * - When model is non-null, looks up the parts modelIndex + 1000, +2000 and +3000 via
 *   GadgetModelInfo::GetPartInfo and gets the clump of each one that exists via
 *   ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET, clumpFile).
 * - If at least one clump is resolved, fills an EffectCrash3DParams from position and rotation,
 *   looks for the ground (FindGround) and throws clones of the clumps with SetEffectCrash3D.
 * - Reads the model's data (model->m_gadgetData) unconditionally; if it is non-null and has a sound
 *   with the id modelIndex, plays it at position via AudioManager::Instance()->Play(...).
 * - Finally plays the common effect 0xB6 at position (PlayCommonEffect).
 *
 * - Preconditions (unchecked in the bytes): model must be non-null (model->m_gadgetData is read
 *   without a null check even though the earlier clump lookup tests model.get() != 0), position and
 *   rotation must be non-null (position is passed to PlayCommonEffect/AudioManager::Play and both
 *   are dereferenced when any debris clump is present), ResourceManager::Instance() must be live
 *   when there is a debris part, and AudioManager::Instance() must return a live sound manager when
 *   there is a sound.
 *
 * - Callers: CONTAINER, HRD_CONTAINER, SECRET CONTAINER (Game/ContainerSecret.h, modelIndex = 0),
 *   and WEAPON_CONTAINER (Game/ContainerWeapon.h, modelIndex = kind). The signature is inferred. */
void fn_8033E644(boost::shared_ptr<GadgetModelInfo> model, int modelIndex, const Vector3 *position,
                 const Angle3 *rotation);
/* Dispatches container rewards by select through a jump table (USA (GUPE8P) 0x8033E828; original
 * name unknown):
 * - 0, or any value outside 0..6 (unsigned compare): returns without a call.
 * - 1: SetItem::ItemBoxTask::Create with value, copies of position and rotation, and 0.5f.
 * - 2: SpawnScatteringWeapon with position, rotation, the vector (0, 1, 0), value and -1.
 * - 3: ScatteringRing::ScatteringRing::Create with a local UnkScatterRecord_800B7E40 holding
 *   position and value as the ring count, and true (reads only position, not rotation).
 * - 4: HealingUnit::HealingUnit::Create with a copy of position whose Y is lowered by 10.0f,
 *   rotation and 500.0f (value is unused).
 * - 5: EnergyCore::EnergyCoreTask::Create with value, copies of position and rotation, and 500.0f.
 * - 6: fn_8033E9A0 with position, rotation, the vector (0, 1, 0) and value (spawns unlocked
 *   special weapons from save flags via SpawnScatteringWeapon, or falls back to value via
 *   SpawnScatteringWeapon when no unlocked-item calls to SpawnScatteringWeapon were made).
 *
 * Preconditions (unchecked in the bytes): position must be non-null for select in 1..6; rotation
 * must be non-null for select in {1, 2, 4, 5, 6} (case 3 does not read rotation).
 *
 * Callers: CONTAINER, HRD_CONTAINER, SECRET CONTAINER (select = 6, value = weapon), and
 * WEAPON_CONTAINER (select = 2, value = weapon). The signature is inferred. */
void fn_8033E828(int select, int value, const Vector3 *position, const Angle3 *rotation);
}

#endif
