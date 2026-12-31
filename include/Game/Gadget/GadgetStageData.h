#ifndef GAME_GADGET_GADGETSTAGEDATA_H
#define GAME_GADGET_GADGETSTAGEDATA_H

#include "Game/Effect/EffectLauncher.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"

/* The set-object types "GadgetStageDataStart" and "GadgetStageDataEnd" (names from their records),
 * whose hooks load and release the current stage's gadget and effect files. The set-object type
 * table at 0x8052B080 (USA (GUPE8P)) lists the first record at 0x8052B1E4 and the second at
 * 0x8052B428. */
extern GadgetTypeInfo g_gadgetStageDataStartGadgetTypeInfo;
extern GadgetTypeInfo g_gadgetStageDataEndGadgetTypeInfo;

/* The hooks of the two records (names inferred, behaviour from their bodies).
 * GadgetStageDataStart's first hook empties the resource request list g_resourceRequests
 * (ClearResourceRequests); its second hook is empty. GadgetStageDataEnd's first hook formats
 * "stg%04d/stg%04d_gdt.one" with g_gameState.currentStage.stageNumber for both numbers and, when
 * the file manager's m_exists returns true for that path, passes a ResourceOneFileReq for it with
 * g_resourceRequests (or a null resource when the allocation fails) to ResourceManager::Register
 * with RESOURCE_STAGE_GADGET. It then formats "stg%04d/stg%04d_fx.one" the same way and, when that
 * path passes the same test, stores the launcher Effect::PJS::Launcher::Create creates for it as
 * the launch info that PlayStageEffect uses. Its second hook releases that launch info and calls
 * ResourceManager::Remove with RESOURCE_STAGE_GADGET. */
void InitializeGadgetStageDataStart();
void FinalizeGadgetStageDataStart();
void InitializeGadgetStageDataEnd();
void FinalizeGadgetStageDataEnd();

/* PlayStageEffect (name inferred) creates effect id of the stage's effect file, places it, clears
 * its ELEMENT_PAUSED and returns it. The pointer is empty when no effect was created (behaviour
 * from the bodies). The const references are inferred: CandleStick::UpdateBody passes a sum in
 * place as the position. In the PS2 release (SLUS-21261) it loads the character info's pointer
 * directly for that sum (0x43C8B8), while with a named sum it would call operator-> (measured). */

/* At position, turned by the angles of the opposite of direction. */
boost::weak_ptr<Effect::System::EffectElement> PlayStageEffect(const Vector3 &position,
                                                               const Vector3 &direction, int id);
/* At position, turned by rotation. */
boost::weak_ptr<Effect::System::EffectElement> PlayStageEffect(const Vector3 &position,
                                                               const Angle3 &rotation, int id);
/* With matrix as its base transform (SetBaseMatrix). Here the reference shows on the GameCube too:
 * the BK_TANK gadget passes the matrix that BKTank::SetBKTank::GetNodeMatrix returns by value in
 * place at its eight calls (four in Update, four in OnDamage). With a pointer parameter the matrix
 * needs a name: a named matrix adds a copy of it at each call (three instructions more), and a
 * named reference to it sets up the two arguments in the other order (two words differ at each
 * call) (both measured). */
boost::weak_ptr<Effect::System::EffectElement> PlayStageEffect(const Matrix34 &matrix, int id);

#endif
