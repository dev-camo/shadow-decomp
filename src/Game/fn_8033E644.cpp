/* Container break-effect helper fn_8033E644 (USA (GUPE8P) 0x8033E644..0x8033E828): looks up up to
 * three debris clumps from model (modelIndex + 1000, +2000, +3000) via GadgetModelInfo::GetPartInfo
 * and ResourceManager::GetData, launches GadgetCrash3D debris via fn_8015D97C when at least one
 * clump is found, plays the sound with the id modelIndex in the model's data when there is one, and
 * plays the common effect 0xB6 (PlayCommonEffect).
 *
 * Preconditions (unchecked in the bytes): position and rotation must be non-null; model must be
 * non-null before the sound lookup (model->m_gadgetData is read without a null check even though
 * the earlier clump lookup checks model.get() != 0); ResourceManager::Instance() must be live when
 * there is a debris part; AudioManager::Instance() must return a live sound manager when there is a
 * sound. */
#include "Game/fn_8033E644.h"
#include "Game/GadgetCommand.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetModelInfo.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/AudioManager.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>

static const float s_partZero = 0.0f;

static UnkEffectPart_8055DB78 s_parts[3] = {
    {&s_partZero, 3},
    {&s_partZero, 2},
    {&s_partZero, 2},
};

extern "C" void fn_8033E644(boost::shared_ptr<GadgetModelInfo> model, int modelIndex,
                            const Vector3 *position, const UnkRotation3 *rotation) {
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
        UnkEffectParams_8015F4AC params(0);
        params.field_0x4 = *position;
        params.field_0x10.x = rotation->x;
        params.field_0x10.y = rotation->y;
        params.field_0x10.z = rotation->z;
        params.rotateOrder = ROTATE_ORDER_ZXY;
        params.field_0x2C = clumps;
        params.field_0x30 = s_parts;
        params.field_0x34 = 3;
        params.field_0x1C = 1.5f;
        params.field_0x24 = 1.0f;
        params.field_0x28 = position->y - 10.0f;
        params.fn_8015F358();
        fn_8015D97C(&params);
    }

    if (model->m_gadgetData != 0) {
        GadgetBuilder::SoundInfo *soundInfo =
            GadgetBuilder::FindSoundInfo(model->m_gadgetData, modelIndex);
        if (soundInfo != 0) {
            AudioManager::Instance()->Play((u16)soundInfo->soundId, position, 0,
                                           SE_OPTION_POSITION);
        }
    }

    PlayCommonEffect(position, 0xB6);
}
