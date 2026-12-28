/* The GadgetStageData set-object types, their hooks and the effect helpers that use the stage's
 * effect launcher. The file name is inferred from the record names and the file's place among the
 * Gadget files. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/GadgetStageData.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/PJSLauncher.h"
#include "Game/ResourceOneFileReq.h"
#include "Game/FileManager.h"
#include "Game/GameState.h"
#include "Game/ResourceManager.h"
#include <cstdio>

using Effect::System::EffectElement;

/* The launch info of the current stage's effect file, which GadgetStageDataEnd's first hook sets
 * (name inferred). */
static boost::shared_ptr<SonicteamUSA::System::Effect::EffectLaunchInfoUSA> s_stageLaunchInfo;

GadgetTypeInfo g_gadgetStageDataStartGadgetTypeInfo = {
    "GadgetStageDataStart",
    InitializeGadgetStageDataStart,
    FinalizeGadgetStageDataStart,
    0,
    0,
    0x80,
    0x2582,
    1,
    0,
    0,
    0,
};
GadgetTypeInfo g_gadgetStageDataEndGadgetTypeInfo = {
    "GadgetStageDataEnd",
    InitializeGadgetStageDataEnd,
    FinalizeGadgetStageDataEnd,
    0,
    0,
    0x80,
    0x2583,
    1,
    0,
    0,
    0,
};

void InitializeGadgetStageDataStart() {
    ClearResourceRequests();
}

void FinalizeGadgetStageDataStart() {}

/* The stage number must fit in eight characters including any sign. The longer path has
 * 15 fixed characters and two copies of the number in a 32-byte buffer. */
void InitializeGadgetStageDataEnd() {
    char gadgetPath[0x20];
    char effectPath[0x20];

    sprintf(gadgetPath, "stg%04d/stg%04d_gdt.one", g_gameState.currentStage.stageNumber,
            g_gameState.currentStage.stageNumber);

    FileManager *files = FileManager::Instance();
    if (files->m_exists(gadgetPath)) {
        ResourceManager::Instance()->Register(
            RESOURCE_STAGE_GADGET, new ResourceOneFileReq(gadgetPath, &g_resourceRequests));
    }

    sprintf(effectPath, "stg%04d/stg%04d_fx.one", g_gameState.currentStage.stageNumber,
            g_gameState.currentStage.stageNumber);

    files = FileManager::Instance();
    if (files->m_exists(effectPath)) {
        s_stageLaunchInfo = Effect::PJS::Launcher::Create(effectPath);
    }
}

void FinalizeGadgetStageDataEnd() {
    s_stageLaunchInfo.reset();
    ResourceManager::Instance()->Remove(RESOURCE_STAGE_GADGET);
}

boost::weak_ptr<EffectElement> PlayStageEffect(const Vector3 *position, const Vector3 *direction,
                                               int id) {
    boost::weak_ptr<EffectElement> result;

    result = Effect::PJS::EffectManagerPJS::Instance()->Create(s_stageLaunchInfo.get(), id);

    boost::shared_ptr<EffectElement> effect(result.lock());

    if (effect.get() != 0) {
        const Vector3 &negated = -*direction;
        Vector3 rotation;

        GetAngleXY(negated, &rotation.x, &rotation.y);
        rotation.z = 0.0f;
        effect->SetBasePosition(*position);
        effect->SetBaseRotation(rotation);
        effect->ClearFlags(Effect::System::ELEMENT_PAUSED);
    }

    return result;
}

boost::weak_ptr<EffectElement> PlayStageEffect(const Vector3 *position, const Angle3 *rotation,
                                               int id) {
    boost::weak_ptr<EffectElement> result;

    result = Effect::PJS::EffectManagerPJS::Instance()->Create(s_stageLaunchInfo.get(), id);

    boost::shared_ptr<EffectElement> effect(result.lock());

    if (effect.get() != 0) {
        effect->SetBasePosition(*position);
        effect->SetBaseRotation(Vector3(rotation->x, rotation->y, rotation->z));
        effect->ClearFlags(Effect::System::ELEMENT_PAUSED);
    }

    return result;
}

boost::weak_ptr<EffectElement> PlayStageEffect(const Matrix34 &matrix, int id) {
    boost::weak_ptr<EffectElement> result;

    result = Effect::PJS::EffectManagerPJS::Instance()->Create(s_stageLaunchInfo.get(), id);

    boost::shared_ptr<EffectElement> effect(result.lock());

    if (effect.get() != 0) {
        effect->SetBaseMatrix(matrix);
        effect->ClearFlags(Effect::System::ELEMENT_PAUSED);
    }

    return result;
}
