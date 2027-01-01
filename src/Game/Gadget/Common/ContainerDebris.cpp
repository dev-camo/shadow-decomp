/* Container break-effect helper SpawnContainerDebris (USA (GUPE8P) 0x8033E644..0x8033E828, Japan
 * (GUPJ8P) 0x8033EBF4..0x8033EDD8, PAL (GUPP8P) 0x8033F420..0x8033F604; file name
 * ContainerDebris.cpp and function name inferred; confirmed cdecl, free or static member function,
 * in the North American Xbox release at 0x190080): looks up up to three debris clumps from model
 * (modelIndex + 1000, +2000, +3000) via GadgetModelInfo::GetPartInfo and ResourceManager::GetData,
 * throws clones of them with SetEffectCrash3D when at least one is found, plays the sound with the
 * id modelIndex in the model's data when there is one, and plays COMMON_EFFECT_SMOKE
 * (PlayCommonEffect).
 *
 * Translation-unit boundary and name evidence: in all three GameCube releases, .sdata2 repeats
 * 0.0f after PlayerBarrier.cpp, and ContainerItem.cpp repeats 0.0f, 1.0f and 10.0f after
 * this unit. In the PS2 release (SLUS-21261), SpawnContainerDebris (0x649B20) follows
 * SpawnContainerContents (0x649560) and SpawnSecretWeapons (0x649710), whereas the GameCube
 * releases place SpawnContainerDebris before them (USA (GUPE8P) 0x8033E644, 0x8033E828,
 * 0x8033E9A0), consistent with separate translation units. In the North American Xbox release,
 * this folder links alphabetically, placing SpawnContainerDebris (0x190080..0x190373) immediately
 * between ContainerBehavior (last function 0x18FEB0..0x190077) and ContainerHard (starting at
 * 0x190380), so the original file name sorts between ContainerBehavior and ContainerHard.
 *
 * Preconditions (unchecked in the bytes): position and rotation must be non-null; model must be
 * non-null before the sound lookup (model->m_gadgetData is read without a null check even though
 * the earlier clump lookup tests model); ResourceManager::Instance() must be live when there is a
 * debris part; AudioManager::Instance() must return a live sound manager when there is a sound. */
#include "Game/Gadget/Common/ContainerSpawn.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/GadgetCommonData.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Math/Geometry.h"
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

    if (model) {
        GadgetBuilder::ModelPartInfo *partInfo = model->GetPartInfo(modelIndex + 1000);
        if (partInfo) {
            clumps[0] = static_cast<RpClump *>(
                ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET, partInfo->clumpFile));
        }
        partInfo = model->GetPartInfo(modelIndex + 2000);
        if (partInfo) {
            clumps[1] = static_cast<RpClump *>(
                ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET, partInfo->clumpFile));
        }
        partInfo = model->GetPartInfo(modelIndex + 3000);
        if (partInfo) {
            clumps[2] = static_cast<RpClump *>(
                ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET, partInfo->clumpFile));
        }
    }

    int count = 0;
    for (int i = 0; i < 3; ++i) {
        if (clumps[i]) {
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

    if (model->m_gadgetData) {
        GadgetBuilder::SoundInfo *soundInfo =
            GadgetBuilder::FindSoundInfo(model->m_gadgetData, modelIndex);
        if (soundInfo) {
            AudioManager::Instance()->Play((u16)soundInfo->soundId, position, 0,
                                           SE_OPTION_POSITION);
        }
    }

    PlayCommonEffect(position, COMMON_EFFECT_SMOKE);
}
