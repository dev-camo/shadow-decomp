/* Container break-effect helper fn_8033E644 (USA (GUPE8P) 0x8033E644..0x8033E828): looks up up to
 * three debris clumps from model (modelIndex + 1000, +2000, +3000) via GadgetModelInfo::fn_8015F7BC
 * and UnkResourceManager_800122D4::GetData, launches GadgetCrash3D debris via fn_8015D97C when at
 * least one clump is found, plays any break sound record for modelIndex from model->field_0x30 via
 * fn_80208848 and fn_801D54F4, and spawns effect 0xB6 via fn_8015D794.
 *
 * Preconditions (unchecked in the bytes): position and rotation must be non-null; model must be
 * non-null before the sound lookup (model->field_0x30 is read without a null check even though the
 * earlier clump lookup checks model.get() != 0); UnkResourceManager_800122D4::Instance() must be
 * live when any debris entry is present; UnkSoundManagerSingleton_80053164::Instance() must return
 * a live sound manager when a sound record is found. */
#include "Game/fn_8033E644.h"
#include "Game/EffectElement.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetModelInfo.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundManager_80053164.h"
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
                            const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    RpClump *clumps[3] = {0, 0, 0};

    if (model.get() != 0) {
        UnkCrashEntry_802086C0 *entry = model->fn_8015F7BC(modelIndex + 1000);
        if (entry != 0) {
            clumps[0] = (RpClump *)UnkResourceManager_800122D4::Instance()->GetData(
                RESOURCE_COMMON_GADGET, entry->fileName);
        }
        entry = model->fn_8015F7BC(modelIndex + 2000);
        if (entry != 0) {
            clumps[1] = (RpClump *)UnkResourceManager_800122D4::Instance()->GetData(
                RESOURCE_COMMON_GADGET, entry->fileName);
        }
        entry = model->fn_8015F7BC(modelIndex + 3000);
        if (entry != 0) {
            clumps[2] = (RpClump *)UnkResourceManager_800122D4::Instance()->GetData(
                RESOURCE_COMMON_GADGET, entry->fileName);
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
        params.field_0x38 = 2;
        params.field_0x2C = clumps;
        params.field_0x30 = s_parts;
        params.field_0x34 = 3;
        params.field_0x1C = 1.5f;
        params.field_0x24 = 1.0f;
        params.field_0x28 = position->y - 10.0f;
        params.fn_8015F358();
        fn_8015D97C(&params);
    }

    if (model->field_0x30 != 0) {
        UnkResourceRecord_80208848 *record = fn_80208848(model->field_0x30, modelIndex);
        if (record != 0) {
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), (u16)record->field_0x8,
                        position, 0, 1);
        }
    }

    fn_8015D794(position, 0xB6);
}
