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
#include "Game/UnkEffectFileData.h"
#include "rw/rwcore.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* With launch information from the USA resource loader, creates the USA element class for the
 * definition's field_0x20 tag (2-8 and 10). Tag 9 and other launch information go to the RW3
 * manager. Unchecked: definition must be non-null and its dynamic type must match its tag; each
 * new expression returns 0 when allocation fails. */
::Effect::System::EffectElement *
EffectManagerUSA::CreateElement(::Effect::System::UnkEffectElementData *definition,
                                ::Effect::System::EffectLaunchInfo *info) {
    EffectLaunchInfoUSA *usaInfo = dynamic_cast<EffectLaunchInfoUSA *>(info);
    if (usaInfo != 0) {
        switch (definition->field_0x20) {
        case 2:
            return new EffectParticleUSA(
                static_cast< ::Effect::System::UnkEffectElementData2 *>(definition), usaInfo, this);
        case 3:
            return new EffectArrangerUSA(
                static_cast< ::Effect::System::UnkEffectElementData3 *>(definition), usaInfo, this);
        case 4:
            return new EffectObjectUSA(
                static_cast< ::Effect::System::UnkEffectElementData4 *>(definition), usaInfo, this);
        case 5:
            return new EffectParticle3DUSA(
                static_cast< ::Effect::System::UnkEffectElementData5 *>(definition), usaInfo, this);
        case 6:
            return new EffectRayUSA(
                static_cast< ::Effect::System::UnkEffectElementData6 *>(definition), usaInfo, this);
        case 7:
            return new EffectLocusUSA(
                static_cast< ::Effect::System::UnkEffectElementData7 *>(definition), usaInfo, this);
        case 8:
            return new EffectGlobalParamUSA(
                static_cast< ::Effect::System::UnkEffectElementData8 *>(definition), usaInfo, this);
        case 10:
            return new EffectShimmerUSA(
                static_cast< ::Effect::System::UnkEffectElementData10 *>(definition), usaInfo,
                this);
        }
    }
    return ::Effect::RW3::EffectManagerRW3::CreateElement(definition, info);
}

void EffectManagerUSA::DrawOpaq() {
    Render(0);
}

void EffectManagerUSA::DrawPunch() {
    Render(1);
}

void EffectManagerUSA::DrawTrans() {
    Render(2);
}

void EffectManagerUSA::DrawAdd() {
    Render(3);
}

void EffectManagerUSA::DrawSub() {
    Render(4);
}

/* Renders group 5 inside a camera update of the effect system's camera, when the effect system
 * is the USA one and the camera update begins. */
void EffectManagerUSA::DrawGlare() {
    EffectSystemUSA *system =
        dynamic_cast<EffectSystemUSA *>(::Effect::System::EffectSystem::GetInstance());
    if (system != 0) {
        RwCamera *camera = system->GetCamera();
        if (RwCameraBeginUpdate(camera) != 0) {
            Render(5);
            RwCameraEndUpdate(camera);
        }
    }
}

void EffectManagerUSA::DrawShimmer() {
    Render(6);
}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
