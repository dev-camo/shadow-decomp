/* SonicteamUSA::System::Effect::EffectManagerUSA's out-of-line members with its vtable and RTTI
 * (class name from RTTI), and the volume-shadow manager it owns. The file name is inferred from the
 * volume-shadow manager and the link order: most files of this folder are linked in alphabetical
 * order, and this one stands behind EffectSystemUSA.cpp. The retail builds strip the volume-shadow
 * drawing (the manager's create, destroy and render functions and most of the volume-shadow
 * manager) and keep only the parameter accessors and the template copies the file emits; the RC1
 * prototype (disc ID GUPP8P) keeps these functions, and they are the source of the stripped
 * definitions here. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Effect/EffectManagerUSA.h"
#include "Game/Effect/EffectSystemUSA.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/System/Light.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/Effect/VolumeShadowManager.h"
#include "Game/Math/Vector3.h"
#include "Game/System/RpAtomicMCC.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Colours the clump grey before the RW3 manager's handling: 0x100 / overlapMax in each colour
 * channel with alpha 0x80 when overlapMax is above 1, white with alpha 0x80 otherwise. overlapMax
 * is above 1 when it is divided. */
void EffectManagerUSA::DrawVolumeShadow(RpClump *clump, bool add, int overlapMax,
                                        const RwRGBA &color) {
    if (overlapMax > 1) {
        RwRGBA grey = {0, 0, 0, 0x80};
        unsigned char level = 0x100 / overlapMax;
        grey.red = level;
        grey.green = level;
        grey.blue = level;
        SetClumpRenderColor(clump, &grey);
    } else {
        RwRGBA white = {0xFF, 0xFF, 0xFF, 0x80};
        SetClumpRenderColor(clump, &white);
    }
    ::Effect::RW3::EffectManagerRW3::DrawVolumeShadow(clump, add, overlapMax, color);
}

/* Matching workaround: stands in for a class whose code the linker removed. Two copies of inline
 * functions show that a class was defined here:
 * - The copy of Vector3's default constructor (USA (GUPE8P) 0x80028BA0) stands between the list
 *   pool's Instance and DrawVolumeShadow, and no other function of the file uses it. The compiler
 *   puts such a copy behind the first function that uses it, and it generates a file's last
 *   function first, so a function defined here constructed an array of vectors (the constructor of
 *   a single vector is expanded).
 * - The copy of ~EffectManagerUSA is the last function (0x80028C3C). The compiler writes the table
 *   of the file's last class with virtual functions, then the functions, then the other tables with
 *   the copies they need, so such a class was defined behind EffectManagerUSA.
 * The name is from the E3 2005 prototype (G9SJ8P). Its .rodata for this file has the names of three
 * classes that no code there uses, GeneralVolumeShadowCube (0x80407700), GeneralVolumeShadowSphere2
 * (0x804079F8) and GeneralVolumeShadowSphere (0x80407A34), in the order that the compiler gives
 * them when they are defined behind EffectManagerUSA and the cube is the last. No known build has
 * their code, and which of them had the vectors is not known. Made up are the array, its size (a
 * cube's corners; other sizes do the same), the virtual function's name and the empty bodies. The
 * class has no base here, although the names suggest GeneralVolumeShadowBase: the game's image does
 * not depend on it. Revisit if a build that keeps the code turns up. */
class GeneralVolumeShadowCube {
  public:
    GeneralVolumeShadowCube();
    virtual void Render();

    Vector3 m_corners[8];
};

GeneralVolumeShadowCube::GeneralVolumeShadowCube() {}

void GeneralVolumeShadowCube::Render() {}

VolumeShadowManager::VolumeShadowManager(EffectManagerUSA *manager) : m_manager(manager) {
    m_model = new ResourceOneFile("common/VolumeShadowModel.one", false);
    m_modelKey = ResourceManager::Instance()->Register(m_model);
    m_parameters.m_enable = true;
}

VolumeShadowManager::~VolumeShadowManager() {
    m_shadows.Clear();
    if (m_model) {
        ResourceManager::Instance()->Remove(m_modelKey);
    }
}

void VolumeShadowManager::SetParam(const VolumeShadowParam &parameters) {
    m_parameters = parameters;
}

VolumeShadowParam VolumeShadowManager::GetParam() {
    return m_parameters;
}

void VolumeShadowManager::Render() {
    typedef SharedList<GeneralVolumeShadow>::Iterator Iterator;

    if (!m_parameters.m_enable) {
        return;
    }
    EffectSystemUSA *system =
        dynamic_cast<EffectSystemUSA *>(::Effect::System::EffectSystem::GetInstance());
    if (!system) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (!camera) {
        return;
    }

    RwRGBA color;
    if (m_parameters.m_overlapMax > 1) {
        unsigned char level = 0x100 / m_parameters.m_overlapMax;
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
        if (shadow) {
            if (shadow->m_finished) {
                Iterator finished = it++;
                m_shadows.Erase(finished);
                continue;
            }
            shadow->SetColor(color);
        }
        it++;
    }

    RpWorld *world = CLIGHT::Instance()->m_world;
    if (world) {
        RpWorldAddCamera(world, Camera::CameraScreenManager::Instance()->m_camera);
        world->flags |= rpWORLDNORMALS | rpWORLDLIGHT;
        CLIGHT::Instance()->ChangeWorld(world);
    }

    m_manager->BeginVolumeShadows();
    if (RwCameraBeginUpdate(camera)) {
        for (it = m_shadows.Begin(); it != m_shadows.End(); it++) {
            GeneralVolumeShadowBase *shadow = dynamic_cast<GeneralVolumeShadowBase *>((*it).get());
            if (shadow) {
                shadow->Render();
            }
        }
        RwCameraEndUpdate(camera);
    }

    m_manager->SwitchVolumeShadowPass();
    if (RwCameraBeginUpdate(camera)) {
        for (it = m_shadows.Begin(); it != m_shadows.End(); it++) {
            GeneralVolumeShadowBase *shadow = dynamic_cast<GeneralVolumeShadowBase *>((*it).get());
            if (shadow) {
                shadow->Render();
            }
        }
        RwCameraEndUpdate(camera);
    }

    if (world) {
        RpWorldRemoveCamera(world, Camera::CameraScreenManager::Instance()->m_camera);
    }
    m_manager->EndVolumeShadows(m_parameters.m_add, m_parameters.m_overlapMax,
                                m_parameters.m_color);
}

void EffectManagerUSA::CreateVolumeShadows() {
    m_volumeShadows = new VolumeShadowManager(this);
}

void EffectManagerUSA::DestroyVolumeShadows() {
    if (m_volumeShadows) {
        delete m_volumeShadows;
        m_volumeShadows = 0;
    }
}

void EffectManagerUSA::RenderVolumeShadows() {
    if (m_volumeShadows) {
        m_volumeShadows->Render();
    }
}

void EffectManagerUSA::SetVolumeShadowParam(const VolumeShadowParam &parameters) {
    if (m_volumeShadows) {
        m_volumeShadows->SetParam(parameters);
    }
}

VolumeShadowParam EffectManagerUSA::GetVolumeShadowParam() {
    if (m_volumeShadows) {
        return m_volumeShadows->GetParam();
    }
    VolumeShadowParam defaults;
    return defaults;
}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
