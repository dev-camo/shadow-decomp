/* SonicteamUSA::System::Effect::EffectManagerUSA::CreateElement and the manager's seven render
 * passes (class name from RTTI). This file holds no part of the class's vtable or RTTI, which sit
 * with its other out-of-line members; the file name is inferred. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/EffectManagerUSA.h"
#include "Game/EffectArrangerUSA.h"
#include "Game/EffectGlobalParamUSA.h"
#include "Game/EffectLaunchInfoUSA.h"
#include "Game/EffectLocusUSA.h"
#include "Game/EffectObjectUSA.h"
#include "Game/EffectParticleUSA.h"
#include "Game/EffectRayUSA.h"
#include "Game/EffectShimmerUSA.h"
#include "Game/EffectSystemUSA.h"
#include "Game/EffectFileData.h"
#include "rw/rwcore.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* With launch information from the USA resource loader, creates the USA element class for the
 * definition's type tag (EFFECT_ELEMENT_PARTICLE through EFFECT_ELEMENT_GLOBAL_PARAM and
 * EFFECT_ELEMENT_SHIMMER). EFFECT_ELEMENT_LENS_FLARE and other launch information go to the RW3
 * manager. Unchecked: definition must be non-null and its dynamic type must match its tag; each
 * new expression returns 0 when allocation fails. */
::Effect::System::EffectElement *
EffectManagerUSA::CreateElement(::Effect::System::EffectElementDefinition *definition,
                                ::Effect::System::EffectLaunchInfo *info) {
    EffectLaunchInfoUSA *usaInfo = dynamic_cast<EffectLaunchInfoUSA *>(info);
    if (usaInfo != 0) {
        switch (definition->type) {
        case ::Effect::System::EFFECT_ELEMENT_PARTICLE:
            return new EffectParticleUSA(
                static_cast< ::Effect::System::EffectParticleDefinition *>(definition), usaInfo,
                this);
        case ::Effect::System::EFFECT_ELEMENT_ARRANGER:
            return new EffectArrangerUSA(
                static_cast< ::Effect::System::EffectArrangerDefinition *>(definition), usaInfo,
                this);
        case ::Effect::System::EFFECT_ELEMENT_OBJECT:
            return new EffectObjectUSA(
                static_cast< ::Effect::System::EffectObjectDefinition *>(definition), usaInfo,
                this);
        case ::Effect::System::EFFECT_ELEMENT_PARTICLE_3D:
            return new EffectParticle3DUSA(
                static_cast< ::Effect::System::EffectParticle3DDefinition *>(definition), usaInfo,
                this);
        case ::Effect::System::EFFECT_ELEMENT_RAY:
            return new EffectRayUSA(
                static_cast< ::Effect::System::EffectRayDefinition *>(definition), usaInfo, this);
        case ::Effect::System::EFFECT_ELEMENT_LOCUS:
            return new EffectLocusUSA(
                static_cast< ::Effect::System::EffectLocusDefinition *>(definition), usaInfo, this);
        case ::Effect::System::EFFECT_ELEMENT_GLOBAL_PARAM:
            return new EffectGlobalParamUSA(
                static_cast< ::Effect::System::EffectGlobalParamDefinition *>(definition), usaInfo,
                this);
        case ::Effect::System::EFFECT_ELEMENT_SHIMMER:
            return new EffectShimmerUSA(
                static_cast< ::Effect::System::EffectShimmerDefinition *>(definition), usaInfo,
                this);
        }
    }
    return ::Effect::RW3::EffectManagerRW3::CreateElement(definition, info);
}

void EffectManagerUSA::DrawOpaq() {
    Render(::Effect::System::RENDER_GROUP_OPAQ);
}

void EffectManagerUSA::DrawPunch() {
    Render(::Effect::System::RENDER_GROUP_PUNCH);
}

void EffectManagerUSA::DrawTrans() {
    Render(::Effect::System::RENDER_GROUP_TRANS);
}

void EffectManagerUSA::DrawAdd() {
    Render(::Effect::System::RENDER_GROUP_ADD);
}

void EffectManagerUSA::DrawSub() {
    Render(::Effect::System::RENDER_GROUP_SUB);
}

/* Renders RENDER_GROUP_GLARE inside a camera update of the effect system's camera, when the effect
 * system is the USA one and the camera update begins. */
void EffectManagerUSA::DrawGlare() {
    EffectSystemUSA *system =
        dynamic_cast<EffectSystemUSA *>(::Effect::System::EffectSystem::GetInstance());
    if (system != 0) {
        RwCamera *camera = system->GetCamera();
        if (RwCameraBeginUpdate(camera) != 0) {
            Render(::Effect::System::RENDER_GROUP_GLARE);
            RwCameraEndUpdate(camera);
        }
    }
}

void EffectManagerUSA::DrawShimmer() {
    Render(::Effect::System::RENDER_GROUP_SHIMMER);
}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
