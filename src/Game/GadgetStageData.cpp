/* The GadgetStageData set-object types, their hooks and the effect helpers that use the stage's
 * effect launcher. The file name is inferred from the record names and the file's place among the
 * Gadget files. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/GadgetStageData.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/PJSLauncher.h"
#include "Game/ResourceOneFileReq.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkResource_80012700.h"
#include <cstdio>

using Effect::System::EffectElement;

/* The launch info of the current stage's effect file, which GadgetStageDataEnd's first hook sets
 * (name inferred). */
static boost::shared_ptr<SonicteamUSA::System::Effect::EffectLaunchInfoUSA> s_stageLaunchInfo;

GadgetTypeInfo lbl_8052B678 = {
    "GadgetStageDataStart", fn_80168FF4, fn_80168FF0, 0, 0, 0x80, 0x2582, 1, 0, 0, 0,
};
GadgetTypeInfo lbl_8052B69C = {
    "GadgetStageDataEnd", fn_80168E64, fn_80168D68, 0, 0, 0x80, 0x2583, 1, 0, 0, 0,
};

void fn_80168FF4(void) {
    fn_8006B5A0();
}

void fn_80168FF0(void) {}

/* The stage number must fit in eight characters including any sign. The longer path has
 * 15 fixed characters and two copies of the number in a 32-byte buffer. */
void fn_80168E64(void) {
    char gadgetPath[0x20];
    char effectPath[0x20];

    sprintf(gadgetPath, "stg%04d/stg%04d_gdt.one", lbl_8057D6A0.field_0xA8.field_0x0,
            lbl_8057D6A0.field_0xA8.field_0x0);

    UnkFileManager_800371D8 *files = UnkFileManager_800371D8::Instance();
    if (files->m_exists(gadgetPath)) {
        UnkResourceManager_800122D4::Instance()->Register(
            RESOURCE_STAGE_GADGET, new ResourceOneFileReq(gadgetPath, &lbl_80575EE4));
    }

    sprintf(effectPath, "stg%04d/stg%04d_fx.one", lbl_8057D6A0.field_0xA8.field_0x0,
            lbl_8057D6A0.field_0xA8.field_0x0);

    files = UnkFileManager_800371D8::Instance();
    if (files->m_exists(effectPath)) {
        s_stageLaunchInfo = fn_80304F40(effectPath);
    }
}

void fn_80168D68(void) {
    s_stageLaunchInfo.reset();
    UnkResourceManager_800122D4::Instance()->Remove(RESOURCE_STAGE_GADGET);
}

boost::weak_ptr<EffectElement> fn_80168C48(const Fn8040Vector3 *position,
                                           const Fn8040Vector3 *direction, int id) {
    boost::weak_ptr<EffectElement> result;

    result = Effect::PJS::EffectManagerPJS::Instance()->Create(s_stageLaunchInfo.get(), id);

    boost::shared_ptr<EffectElement> effect(result.lock());

    if (effect.get() != 0) {
        const Fn8040Vector3 &negated = fn_80016284(*direction);
        Fn8040Vector3 rotation;

        fn_8003B9E8(negated, &rotation.x, &rotation.y);
        rotation.z = 0.0f;
        fn_80425E4C(effect.get(), *position);
        fn_80425D94(effect.get(), rotation);
        effect->ClearFlags(Effect::System::ELEMENT_FLAG_4);
    }

    return result;
}

boost::weak_ptr<EffectElement> fn_80168B38(const Fn8040Vector3 *position,
                                           const UnkRotation3 *rotation, int id) {
    boost::weak_ptr<EffectElement> result;

    result = Effect::PJS::EffectManagerPJS::Instance()->Create(s_stageLaunchInfo.get(), id);

    boost::shared_ptr<EffectElement> effect(result.lock());

    if (effect.get() != 0) {
        fn_80425E4C(effect.get(), *position);
        fn_80425D94(effect.get(), Fn8040Vector3(rotation->x, rotation->y, rotation->z));
        effect->ClearFlags(Effect::System::ELEMENT_FLAG_4);
    }

    return result;
}

boost::weak_ptr<EffectElement> fn_80168A50(const Fn8040Matrix34 &matrix, int id) {
    boost::weak_ptr<EffectElement> result;

    result = Effect::PJS::EffectManagerPJS::Instance()->Create(s_stageLaunchInfo.get(), id);

    boost::shared_ptr<EffectElement> effect(result.lock());

    if (effect.get() != 0) {
        fn_80425E68(effect.get(), matrix);
        effect->ClearFlags(Effect::System::ELEMENT_FLAG_4);
    }

    return result;
}
