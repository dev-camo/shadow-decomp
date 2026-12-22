#ifndef GAME_FN_8033E644_H
#define GAME_FN_8033E644_H

#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"

class GadgetModelInfo;

/* This header declares fn_8033E644 and fn_8033E828, the container break-effect and reward-spawn
 * helpers. */
extern "C" {
/* Container break-effect helper (USA (GUPE8P) 0x8033E644; original name unknown):
 * - When model is non-null, looks up model entries modelIndex + 1000, +2000 and +3000 via
 *   GadgetModelInfo::fn_8015F7BC and resolves each non-null entry's file name to an RpClump via
 *   UnkResourceManager_800122D4::Instance()->GetData(RESOURCE_COMMON_GADGET, name).
 * - If at least one clump is resolved, fills an UnkEffectParams_8015F4AC from position and
 *   rotation, probes the floor via fn_8015F358, and launches GadgetCrash3D debris via fn_8015D97C.
 * - Reads model->field_0x30 unconditionally; if non-null and fn_80208848 finds a record for
 *   modelIndex, plays its 16-bit sound id at position via
 *   fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), ...).
 * - Finally spawns effect 0xB6 at position via fn_8015D794.
 *
 * - Preconditions (unchecked in the bytes): model must be non-null (model->field_0x30 is
 *   dereferenced without a null check even though the earlier clump lookup tests model.get() != 0),
 *   position and rotation must be non-null (position is passed to fn_8015D794/fn_801D54F4 and both
 *   are dereferenced when any debris clump is present), UnkResourceManager_800122D4::Instance()
 *   must be live when any debris entry is present, and
 *   UnkSoundManagerSingleton_80053164::Instance() must return a live sound manager when a sound
 *   record is found.
 *
 * - Callers: CONTAINER, HRD_CONTAINER, SECRET CONTAINER (Game/ContainerSecret.h, modelIndex = 0),
 *   and WEAPON_CONTAINER (Game/ContainerWeapon.h, modelIndex = kind). The signature is inferred. */
void fn_8033E644(boost::shared_ptr<GadgetModelInfo> model, int modelIndex,
                 const Fn8040Vector3 *position, const UnkRotation3 *rotation);
/* Dispatches container rewards by select through a jump table (USA (GUPE8P) 0x8033E828; original
 * name unknown):
 * - 0, or any value outside 0..6 (unsigned compare): returns without a call.
 * - 1: fn_8010B824 with value, copies of position and rotation, and 0.5f.
 * - 2: fn_80221BA8 with position, rotation, the vector (0, 1, 0), value and -1.
 * - 3: ScatteringRing::ScatteringRing::Create with a local UnkScatterRecord_800B7E40 holding
 *   position and value as the ring count, and true (reads only position, not rotation).
 * - 4: fn_801070CC with a copy of position whose Y is lowered by 10.0f, rotation and 500.0f
 *   (value is unused).
 * - 5: EnergyCore::EnergyCoreTask::Create with value, copies of position and rotation, and 500.0f.
 * - 6: fn_8033E9A0 with position, rotation, the vector (0, 1, 0) and value (spawns unlocked
 *   special weapons from save flags via fn_80221BA8, or falls back to value via fn_80221BA8 when
 *   no unlocked-item calls to fn_80221BA8 were made).
 *
 * Preconditions (unchecked in the bytes): position must be non-null for select in 1..6; rotation
 * must be non-null for select in {1, 2, 4, 5, 6} (case 3 does not read rotation).
 *
 * Callers: CONTAINER, HRD_CONTAINER, SECRET CONTAINER (select = 6, value = weapon), and
 * WEAPON_CONTAINER (select = 2, value = weapon). The signature is inferred. */
void fn_8033E828(int select, int value, const Fn8040Vector3 *position,
                 const UnkRotation3 *rotation);
}

#endif
