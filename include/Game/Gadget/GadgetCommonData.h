#ifndef GAME_GADGET_GADGETCOMMONDATA_H
#define GAME_GADGET_GADGETCOMMONDATA_H

#include "Game/Effect/EffectLauncher.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"

/* The set-object types "GadgetCommonDataStart" and "GadgetCommonDataEnd" (names from their
 * records), whose hooks set up and release data shared by the gadgets (purpose inferred from the
 * names and the hooks). The set-object type table at 0x8052B080 (USA (GUPE8P)) starts with the
 * first record; the second is its entry at 0x8052B160. */
extern GadgetTypeInfo g_gadgetCommonDataStartGadgetTypeInfo;
extern GadgetTypeInfo g_gadgetCommonDataEndGadgetTypeInfo;

/* The hooks of the two records (names inferred, behaviour from their bodies).
 * GadgetCommonDataStart's first hook resets the resource request list g_resourceRequests, creates
 * the random number generator and the tables of the crash effects (GadgetCrash3D::Initialize) and
 * the table of the SwitchManager and calls GadgetModelInfo::InitializeFlags; its second hook is
 * empty. GadgetCommonDataEnd's first hook passes a ResourceOneFileReq for "stg_cmn_gdt.one" with
 * g_resourceRequests (or a null resource when the allocation fails) to ResourceManager::Register
 * with RESOURCE_COMMON_GADGET, which registers it when that key is absent; its second hook deletes
 * the SwitchManager's table and what the crash effects have (GadgetCrash3D::Finalize) and calls
 * ResourceManager::Remove with RESOURCE_COMMON_GADGET. */
void InitializeGadgetCommonDataStart();
void FinalizeGadgetCommonDataStart();
void InitializeGadgetCommonDataEnd();
void FinalizeGadgetCommonDataEnd();

/* PlayCommonEffect (name inferred) creates effect id of the common effects and returns it. The
 * pointer is empty when no effect was created (behaviour from the bodies). */

/* At position, turned by the angles of the opposite of direction (LaunchEffectAtDirection). */
boost::weak_ptr<Effect::System::EffectElement> PlayCommonEffect(const Vector3 *position,
                                                                const Vector3 *direction, int id);
/* The same with the direction (0, 1, 0). */
boost::weak_ptr<Effect::System::EffectElement> PlayCommonEffect(const Vector3 *position, int id);
/* At a copy of matrix (LaunchEffectAtMatrix); the SECRETDOOR gadget passes a frame's world
 * matrix. */
boost::weak_ptr<Effect::System::EffectElement> PlayCommonEffect(const Matrix34 *matrix, int id);

#endif
