/* Container break-effect helper SpawnContainerDebris (USA (GUPE8P) 0x8033E644..0x8033E828; name
 * inferred): looks up up to three debris clumps from model (modelIndex + 1000, +2000, +3000) via
 * GadgetModelInfo::GetPartInfo and ResourceManager::GetData, throws clones of them with
 * SetEffectCrash3D when at least one is found, plays the sound with the id modelIndex in the
 * model's data when there is one, and plays COMMON_EFFECT_SMOKE (PlayCommonEffect).
 *
 * Preconditions (unchecked in the bytes): position and rotation must be non-null; model must be
 * non-null before the sound lookup (model->m_gadgetData is read without a null check even though
 * the earlier clump lookup checks model.get() != 0); ResourceManager::Instance() must be live when
 * there is a debris part; AudioManager::Instance() must return a live sound manager when there is a
 * sound. */
#include "Game/ContainerSpawn.h"
#include "Game/CommonEffectId.h"
#include "Game/GadgetCommand.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetModelInfo.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/AudioManager.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>

static Crash3DObjs s_crashObjs[3] = {
    {"", 3},
    {"", 2},
    {"", 2},
};

void SpawnContainerDebris(boost::shared_ptr<GadgetModelInfo> model, int modelIndex,
                          const Vector3 *position, const Angle3 *rotation) {
    RpClump *clumps[3] = {0, 0, 0};

    if (model.get() != 0) {
        GadgetBuilder::ModelPartInfo *partInfo = model->GetPartInfo(modelIndex + 1000);
        if (partInfo != 0) {
            clumps[0] = (RpClump *)ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET,
                                                                        partInfo->clumpFile);
        }
        partInfo = model->GetPartInfo(modelIndex + 2000);
        if (partInfo != 0) {
            clumps[1] = (RpClump *)ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET,
                                                                        partInfo->clumpFile);
        }
        partInfo = model->GetPartInfo(modelIndex + 3000);
        if (partInfo != 0) {
            clumps[2] = (RpClump *)ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET,
                                                                        partInfo->clumpFile);
        }
    }

    int count = 0;
    for (int i = 0; i < 3; ++i) {
        if (clumps[i] != 0) {
            count++;
        }
    }

    if (count > 0) {
        EffectCrash3DParams params(0);
        params.position = *position;
        params.rotation.x = rotation->x;
        params.rotation.y = rotation->y;
        params.rotation.z = rotation->z;
        params.rotateOrder = ROTATE_ORDER_ZXY;
        params.clumps = clumps;
        params.objs = s_crashObjs;
        params.objCount = 3;
        params.speed = 1.5f;
        params.radius = 1.0f;
        params.groundY = position->y - 10.0f;
        params.FindGround();
        SetEffectCrash3D(&params);
    }

    if (model->m_gadgetData != 0) {
        GadgetBuilder::SoundInfo *soundInfo =
            GadgetBuilder::FindSoundInfo(model->m_gadgetData, modelIndex);
        if (soundInfo != 0) {
            AudioManager::Instance()->Play((u16)soundInfo->soundId, position, 0,
                                           SE_OPTION_POSITION);
        }
    }

    PlayCommonEffect(position, COMMON_EFFECT_SMOKE);
}
