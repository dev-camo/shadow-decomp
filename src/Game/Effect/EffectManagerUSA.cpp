/* SonicteamUSA::System::Effect::EffectManagerUSA::CreateElement and the manager's seven render
 * passes (class name from RTTI). The file name is inferred from the class and the link order: most
 * files of this folder are linked in alphabetical order, and this one stands between
 * EffectArrangerUSA.cpp and EffectObjectUSA.cpp. The manager's vtable and RTTI sit with its other
 * out-of-line members, in EffectVolumeShadowUSA.cpp. EffectShimmerUSA's destructor, vtable and RTTI
 * are here: all members of that class are inline, and this is the first linked file that constructs
 * one. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Effect/EffectManagerUSA.h"
#include "Game/Effect/EffectArrangerUSA.h"
#include "Game/Effect/EffectGlobalParamUSA.h"
#include "Game/Effect/EffectLaunchInfoUSA.h"
#include "Game/Effect/EffectLocusUSA.h"
#include "Game/Effect/EffectObjectUSA.h"
#include "Game/Effect/EffectParticleUSA.h"
#include "Game/Effect/EffectRayUSA.h"
#include "Game/Effect/EffectShimmerUSA.h"
#include "Game/Effect/EffectSystemUSA.h"
#include "Game/Effect/EffectFileData.h"
#include "rw/rwcore.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* With launch information from the USA resource loader, creates the USA element class for the
 * definition's type tag (EFFECT_ELEMENT_PARTICLE through EFFECT_ELEMENT_GLOBAL_PARAM and
 * EFFECT_ELEMENT_SHIMMER). EFFECT_ELEMENT_LENS_FLARE and other launch information go to the RW3
 * manager. Unchecked: definition must be non-null and its dynamic type must match its tag; each new
 * expression returns 0 when allocation fails. */
::Effect::System::EffectElement *
EffectManagerUSA::CreateElement(::Effect::System::EffectElementDefinition *definition,
                                ::Effect::System::EffectLaunchInfo *info) {
    EffectLaunchInfoUSA *usaInfo = dynamic_cast<EffectLaunchInfoUSA *>(info);
    if (usaInfo) {
        switch (definition->type) {
        case ::Effect::System::EFFECT_ELEMENT_PARTICLE:
            return new EffectParticleUSA(definition, usaInfo, this);
        case ::Effect::System::EFFECT_ELEMENT_ARRANGER:
            return new EffectArrangerUSA(definition, usaInfo, this);
        case ::Effect::System::EFFECT_ELEMENT_OBJECT:
            return new EffectObjectUSA(definition, usaInfo, this);
        case ::Effect::System::EFFECT_ELEMENT_PARTICLE_3D:
            return new EffectParticle3DUSA(definition, usaInfo, this);
        case ::Effect::System::EFFECT_ELEMENT_RAY:
            return new EffectRayUSA(definition, usaInfo, this);
        case ::Effect::System::EFFECT_ELEMENT_LOCUS:
            return new EffectLocusUSA(definition, usaInfo, this);
        case ::Effect::System::EFFECT_ELEMENT_GLOBAL_PARAM:
            return new EffectGlobalParamUSA(definition, usaInfo, this);
        case ::Effect::System::EFFECT_ELEMENT_SHIMMER:
            return new EffectShimmerUSA(definition, usaInfo, this);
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
    if (system) {
        RwCamera *camera = system->GetCamera();
        if (RwCameraBeginUpdate(camera)) {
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
