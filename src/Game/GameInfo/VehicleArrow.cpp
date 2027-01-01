/* VehicleArrow (class name from RTTI): an arrow of the in-game display, with its implementation
 * class VehicleArrowImpl (name from the RTTI name of its draw callback's binder). File name
 * inferred from the class. Method, member, static and local names are inferred. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/GameInfo/VehicleArrow.h"
#include "Game/CSD/csdmProject.h"
#include "Game/Camera/CameraUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Render.h"
#include "Game/System/Task.h"
#include "Game/System/CsdSystem.h"
#include "Game/Camera/CameraScreen.h"
#include "Game/Camera/CameraScreenManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "rw/rwcore.h"

using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;
using SonicteamUSA::System::Camera::CameraScreenManager;
using SonicteamUSA::System::Camera::GetScreenRectangle;
using SonicteamUSA::System::Camera::Transform3DTo2D;

namespace ScreenType = SonicteamUSA::System::Camera::ScreenType;

/* The defaults of each arrow's distances. */
static const float s_nearDistance = MetersToUnits(2.0f);
static const float s_farDistance = MetersToUnits(20.0f);
static const float s_scaleDistance = MetersToUnits(6.0f);

/* The project that every arrow copies; VehicleArrow::Initialize loads it and Finalize deletes
 * it. */
static CProject *s_project;

/* The arrow itself: a copy of the CSD project VHArrow, drawn through a draw layer. */
class VehicleArrowImpl {
  public:
    VehicleArrowImpl();
    ~VehicleArrowImpl();

    /* For the whole screen. Projects the position for user 0 (Transform3DTo2D). Returns false when
     * its z is below the near plane or above the far plane of CameraScreenManager's camera, below
     * the near distance or above the far distance, or when its x or y is outside the screen's
     * rectangle (GetScreenRectangle). Otherwise it gives the scene the projected point as its
     * translation and the scale distance divided by z as both scales, and returns true. */
    bool PlaceScene(RCPtr<CScene> scene);
    /* The same for one of two screens and the current user; the translation is taken from the
     * corner of the screen's rectangle. */
    bool PlaceScene(RCPtr<CScene> scene, int screenType);
    /* The draw layer's callback. Does nothing unless g_gameState.displayFlags.isShown[0] is set,
     * the arrow is visible and there is a project with the scene "VHArrow". It places the scene for
     * the current screen and returns without drawing when that fails; otherwise it updates the
     * project by the frame's time, unless the tasks are paused, and draws it. */
    void OnDraw(RednerDrawArgs &args);

    /* 0x00 */ boost::shared_ptr<Render> m_layer;
    /* 0x08 */ CProject *m_project;
    /* 0x0C */ bool m_visible;
    /* 0x10 */ float m_scaleDistance;
    /* 0x14 */ float m_nearDistance; /* the arrow is not drawn below this depth */
    /* 0x18 */ float m_farDistance;  /* nor above this one */
    /* 0x1C */ Vector3 m_position;
};
CHECK_SIZEOF_GC(VehicleArrowImpl, 0x28);
CHECK_SIZEOF_PS2(VehicleArrowImpl, 0x30);

VehicleArrowImpl::VehicleArrowImpl() {
    m_project = 0;
    m_visible = false;
    m_scaleDistance = s_scaleDistance;
    m_nearDistance = s_nearDistance;
    m_farDistance = s_farDistance;
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite3D));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&VehicleArrowImpl::OnDraw, this, _1));

    if (s_project) {
        m_project = new CProject(*s_project);

        if (m_project) {
            m_project->CreateScenes(0);
        }
    }
}

VehicleArrowImpl::~VehicleArrowImpl() {
    if (m_project) {
        delete m_project;
    }
    m_project = 0;
}

bool VehicleArrowImpl::PlaceScene(RCPtr<CScene> scene) {
    CameraScreenManager *screenManager = CameraScreenManager::Instance();
    Vector3 projected(Transform3DTo2D(m_position, 0));

    if (projected.z < screenManager->m_camera->nearPlane) {
        return false;
    }
    if (projected.z > screenManager->m_camera->farPlane) {
        return false;
    }
    if (projected.z < m_nearDistance) {
        return false;
    }
    if (projected.z > m_farDistance) {
        return false;
    }

    Rect<int> *rect = GetScreenRectangle(ScreenType::Full);

    if (projected.x > rect->GetRight() || projected.x < rect->GetX() ||
        projected.y > rect->GetBottom() || projected.y < rect->GetY()) {
        return false;
    }

    scene->SetTranslation(projected.x, projected.y);
    float scale = m_scaleDistance / projected.z;
    scene->SetScale(scale, scale);
    return true;
}

bool VehicleArrowImpl::PlaceScene(RCPtr<CScene> scene, int screenType) {
    CameraScreenManager *screenManager = CameraScreenManager::Instance();
    Vector3 projected(Transform3DTo2D(m_position, screenManager->GetCurrentUserID()));

    if (projected.z < screenManager->m_camera->nearPlane) {
        return false;
    }
    if (projected.z > screenManager->m_camera->farPlane) {
        return false;
    }
    if (projected.z < m_nearDistance) {
        return false;
    }
    if (projected.z > m_farDistance) {
        return false;
    }

    Rect<int> *rect = GetScreenRectangle(screenType);

    if (projected.x > rect->GetRight() || projected.x < rect->GetX() ||
        projected.y > rect->GetBottom() || projected.y < rect->GetY()) {
        return false;
    }

    projected.x -= rect->pos.x;
    projected.y -= rect->pos.y;
    scene->SetTranslation(projected.x, projected.y);
    float scale = m_scaleDistance / projected.z;
    scene->SetScale(scale, scale);
    return true;
}

void VehicleArrowImpl::OnDraw(RednerDrawArgs &args) {
    if (g_gameState.displayFlags.isShown[0] && m_visible && m_project) {
        RCPtr<CScene> scene = m_project->GetScene("VHArrow");

        if (scene) {
            int screenType = CameraScreenManager::Instance()->GetCurrentScreenType();

            if (screenType == ScreenType::Full) {
                if (!PlaceScene(scene)) {
                    return;
                }
            } else {
                if (!PlaceScene(scene, screenType)) {
                    return;
                }
            }

            if (!g_tasksPaused) {
                m_project->Update(args.dt);
            }
            m_project->Draw();
        }
    }
}

VehicleArrow::VehicleArrow() : m_impl(new VehicleArrowImpl) {}

VehicleArrow::~VehicleArrow() {}

void VehicleArrow::SetVisible(bool visible) {
    m_impl->m_visible = visible;
}

void VehicleArrow::SetPosition(const Vector3 &position) {
    m_impl->m_position = position;
}

boost::shared_ptr<VehicleArrow> VehicleArrow::Create() {
    if (s_project) {
        boost::shared_ptr<VehicleArrow> arrow(new VehicleArrow);

        return arrow;
    }

    boost::shared_ptr<VehicleArrow> none;

    return none;
}

void VehicleArrow::Initialize() {
    if (!s_project) {
        s_project = new CProject;
        s_project->LoadFile(TCsdSystem::Instance()->GetProjectFileName("CsdFiles/VHArrow", false));
    }
}

void VehicleArrow::Finalize() {
    if (s_project) {
        delete s_project;
        s_project = 0;
    }
}
