/* SonicteamUSA::System::Effect::EffectManagerUSA's out-of-line members with its vtable and RTTI
 * (class name from RTTI), and the volume-shadow manager it owns. File name inferred from the class.
 * The retail builds strip the volume-shadow drawing (the manager's create, destroy and render
 * functions and most of the volume-shadow manager) and keep only the parameter accessors and the
 * template copies the file emits; the RC1 prototype (disc ID GUPP8P) keeps the whole file, and
 * its functions are the source of the stripped definitions here. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first).
 *
 * Not matching: two compiler-made copies are placed differently. The out-of-line copy of
 * Vector3's default constructor (USA (GUPE8P) 0x80028BA0, between the list pool's Instance
 * and fn_80437C14) is not produced: no function of this file calls it, in the RC1 build either. The
 * copy of the inline ~EffectManagerUSA that the vtable needs comes first in .text here and last in
 * the original (0x80028C3C): the compiler creates it when it emits the vtable at the end of the
 * file, which here happens before the deferred functions are generated and in the original after
 * them (the RC1 build's RTTI order, EffectSystemUSA's and GeneralVolumeShadowBase's records before
 * EffectManagerUSA's, shows the same); what delayed it in the original is not known. Every other
 * function matches. */
#include "Game/EffectManagerUSA.h"
#include "Game/EffectSystemUSA.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkRenderManager_800289B0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/UnkVolumeShadowManager_80028AE8.h"
#include "Game/fn_80037A80.h"
#include "Game/fn_8042A444.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Colours the clump grey before the RW3 manager's handling: 0x100 / count in each colour channel
 * with alpha 0x80 when count is above 1, white with alpha 0x80 otherwise. count is above 1 when
 * it is divided. */
void EffectManagerUSA::fn_80437C14(RpClump *clump, unsigned char flag, int count,
                                   const RwRGBA &color) {
    if (count > 1) {
        RwRGBA grey = {0, 0, 0, 0x80};
        unsigned char level = 0x100 / count;
        grey.red = level;
        grey.green = level;
        grey.blue = level;
        fn_80037B84(clump, &grey);
    } else {
        RwRGBA white = {0xFF, 0xFF, 0xFF, 0x80};
        fn_80037B84(clump, &white);
    }
    ::Effect::RW3::EffectManagerRW3::fn_80437C14(clump, flag, count, color);
}

UnkVolumeShadowManager_80028AE8::UnkVolumeShadowManager_80028AE8(EffectManagerUSA *manager)
    : m_manager(manager) {
    m_model = new ResourceOneFile("common/VolumeShadowModel.one", false);
    m_modelKey = UnkResourceManager_800122D4::Instance()->Register(m_model);
    m_parameters.field_0x0 = 1;
}

UnkVolumeShadowManager_80028AE8::~UnkVolumeShadowManager_80028AE8() {
    m_shadows.Clear();
    if (m_model != 0) {
        UnkResourceManager_800122D4::Instance()->Remove(m_modelKey);
    }
}

void UnkVolumeShadowManager_80028AE8::fn_80028B0C(const UnkRecord_8002893C &parameters) {
    m_parameters = parameters;
}

UnkRecord_8002893C UnkVolumeShadowManager_80028AE8::fn_80028AE8() {
    return m_parameters;
}

void UnkVolumeShadowManager_80028AE8::Render() {
    typedef UnkPtrList_80028B30<GeneralVolumeShadow>::Iterator Iterator;

    if (!m_parameters.field_0x0) {
        return;
    }
    EffectSystemUSA *system = dynamic_cast<EffectSystemUSA *>(fn_8042A5D0());
    if (system == 0) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (camera == 0) {
        return;
    }

    RwRGBA color;
    if (m_parameters.field_0x4 > 1) {
        unsigned char level = 0x100 / m_parameters.field_0x4;
        color.red = level;
        color.green = level;
        color.blue = level;
    } else {
        color.red = color.green = color.blue = 0xFF;
    }
    color.alpha = 0x80;

    Iterator it = m_shadows.Begin();
    while (it != m_shadows.End()) {
        GeneralVolumeShadowBase *shadow = dynamic_cast<GeneralVolumeShadowBase *>((*it).get());
        if (shadow != 0) {
            if (shadow->m_finished) {
                m_shadows.Erase(it++);
                continue;
            }
            shadow->SetColor(color);
        }
        it++;
    }

    RpWorld *world = UnkRenderManagerSingleton_800289B0::Instance()->m_world;
    if (world != 0) {
        RpWorldAddCamera(world, UnkSingleton_8000DCC0::Instance()->field_0x0);
        world->flags |= rpWORLDNORMALS | rpWORLDLIGHT;
        UnkRenderManagerSingleton_800289B0::Instance()->SetWorld(world);
    }

    m_manager->BeginVolumeShadows();
    if (RwCameraBeginUpdate(camera) != 0) {
        for (it = m_shadows.Begin(); it != m_shadows.End(); it++) {
            GeneralVolumeShadowBase *shadow = dynamic_cast<GeneralVolumeShadowBase *>((*it).get());
            if (shadow != 0) {
                shadow->Render();
            }
        }
        RwCameraEndUpdate(camera);
    }

    m_manager->SwitchVolumeShadowPass();
    if (RwCameraBeginUpdate(camera) != 0) {
        for (it = m_shadows.Begin(); it != m_shadows.End(); it++) {
            GeneralVolumeShadowBase *shadow = dynamic_cast<GeneralVolumeShadowBase *>((*it).get());
            if (shadow != 0) {
                shadow->Render();
            }
        }
        RwCameraEndUpdate(camera);
    }

    if (world != 0) {
        RpWorldRemoveCamera(world, UnkSingleton_8000DCC0::Instance()->field_0x0);
    }
    m_manager->EndVolumeShadows(m_parameters.field_0x1, m_parameters.field_0x4,
                                m_parameters.field_0x8);
}

void EffectManagerUSA::CreateVolumeShadows() {
    m_volumeShadows = new UnkVolumeShadowManager_80028AE8(this);
}

void EffectManagerUSA::DestroyVolumeShadows() {
    if (m_volumeShadows != 0) {
        delete m_volumeShadows;
        m_volumeShadows = 0;
    }
}

void EffectManagerUSA::RenderVolumeShadows() {
    if (m_volumeShadows != 0) {
        m_volumeShadows->Render();
    }
}

void EffectManagerUSA::fn_80028984(const UnkRecord_8002893C &parameters) {
    if (m_volumeShadows != 0) {
        m_volumeShadows->fn_80028B0C(parameters);
    }
}

UnkRecord_8002893C EffectManagerUSA::fn_800288D8() {
    if (m_volumeShadows != 0) {
        return m_volumeShadows->fn_80028AE8();
    }
    UnkRecord_8002893C defaults;
    return defaults;
}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
