/* VehicleArrow (class name from RTTI): an arrow of the in-game display, with its implementation
 * class VehicleArrowImpl (name from the RTTI name of its draw callback's binder). File name
 * inferred from the class. Method, member, static and local names are inferred. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/VehicleArrow.h"
#include "Game/CSD/csdmProject.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/Render.h"
#include "Game/Task.h"
#include "Game/TCsdSystem.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkScreen_80272E94.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "rw/rwcore.h"

using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;

/* The defaults of each arrow's distances. The startup code stores them (USA (GUPE8P) 0x8033BA5C),
 * so they are constructor-initialised values. */
static const float s_nearDistance = UnkStartupFloat_800E2570(20.0f).value;
static const float s_farDistance = UnkStartupFloat_800E2570(200.0f).value;
static const float s_scaleDistance = UnkStartupFloat_800E2570(60.0f).value;

/* The project that every arrow copies; fn_8033A938 loads it and fn_8033A8F0 deletes it. */
static CProject *s_project;

/* The arrow itself: a copy of the CSD project VHArrow, drawn through a draw layer. */
class VehicleArrowImpl {
  public:
    VehicleArrowImpl();
    ~VehicleArrowImpl();

    /* For screen 0. Projects the position with entry 0 of fn_8000F654's table. Returns false when
     * its z is below the near plane or above the far plane of UnkSingleton_8000DCC0's camera, below
     * the near distance or above the far distance, or when its x or y is outside screen 0's first
     * rectangle (fn_80272E94). Otherwise it gives the scene the projected point as its translation
     * and the scale distance divided by z as both scales, and returns true. */
    bool PlaceScene(RCPtr<CScene> scene);
    /* As above for another screen, with the projection entry lbl_805F0170 and the screen's
     * rectangle; the translation is taken from the rectangle's corner. */
    bool PlaceScene(RCPtr<CScene> scene, int screen);
    /* The draw layer's callback. Does nothing unless lbl_8057D6A0's byte at 0x148 is set, the
     * arrow is visible and there is a project with the scene "VHArrow". It places the scene for
     * the current screen and returns without drawing when that fails; otherwise it updates the
     * project by the frame's time, unless lbl_805EE1DC pauses the game, and draws it. */
    void OnDraw(RednerDrawArgs &args);

    /* 0x00 */ boost::shared_ptr<Render> m_layer;
    /* 0x08 */ CProject *m_project;
    /* 0x0C */ bool m_visible;
    /* 0x10 */ float m_scaleDistance;
    /* 0x14 */ float m_nearDistance; /* the arrow is not drawn below this depth */
    /* 0x18 */ float m_farDistance;  /* nor above this one */
    /* 0x1C */ Fn8040Vector3 m_position;
};
CHECK_SIZEOF(VehicleArrowImpl, 0x28);

VehicleArrowImpl::VehicleArrowImpl() {
    m_project = 0;
    m_visible = false;
    m_scaleDistance = s_scaleDistance;
    m_nearDistance = s_nearDistance;
    m_farDistance = s_farDistance;
    m_layer = fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(12));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&VehicleArrowImpl::OnDraw, this, _1));

    if (s_project != 0) {
        m_project = new CProject(*s_project);

        if (m_project != 0) {
            m_project->fn_8036D598(0);
        }
    }
}

/* Matching workaround: auto_inline around this destructor. The original keeps checked_delete<T>
 * out of line and emits this destructor at its definition; with the stock GC/2.7 compiler and
 * -inline noauto that needs auto_inline here. A tooling constraint, not a claim about the original
 * source; revisit if a destructor called from checked_delete turns out to be inlined in the
 * original. */
#pragma auto_inline on
VehicleArrowImpl::~VehicleArrowImpl() {
    if (m_project != 0) {
        delete m_project;
    }
    m_project = 0;
}
#pragma auto_inline reset

bool VehicleArrowImpl::PlaceScene(RCPtr<CScene> scene) {
    UnkSingleton_8000DCC0 *singleton = UnkSingleton_8000DCC0::Instance();
    Fn8040Vector3 projected(fn_8000F654(m_position, 0));

    if (projected.z < singleton->field_0x0->nearPlane) {
        return false;
    }
    if (projected.z > singleton->field_0x0->farPlane) {
        return false;
    }
    if (projected.z < m_nearDistance) {
        return false;
    }
    if (projected.z > m_farDistance) {
        return false;
    }

    UnkRect_80272E94 *rect = fn_80272E94(0);

    if (projected.x > fn_80063018(rect) || projected.x < fn_8000F850(rect) ||
        projected.y > fn_80063008(rect) || projected.y < fn_8000F858(rect)) {
        return false;
    }

    scene->SetTranslation(projected.x, projected.y);
    float scale = m_scaleDistance / projected.z;
    scene->SetScale(scale, scale);
    return true;
}

bool VehicleArrowImpl::PlaceScene(RCPtr<CScene> scene, int screen) {
    UnkSingleton_8000DCC0 *singleton = UnkSingleton_8000DCC0::Instance();
    Fn8040Vector3 projected(fn_8000F654(m_position, lbl_805F0170));

    if (projected.z < singleton->field_0x0->nearPlane) {
        return false;
    }
    if (projected.z > singleton->field_0x0->farPlane) {
        return false;
    }
    if (projected.z < m_nearDistance) {
        return false;
    }
    if (projected.z > m_farDistance) {
        return false;
    }

    UnkRect_80272E94 *rect = fn_80272E94(screen);

    if (projected.x > fn_80063018(rect) || projected.x < fn_8000F850(rect) ||
        projected.y > fn_80063008(rect) || projected.y < fn_8000F858(rect)) {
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
    if (lbl_8057D6A0.field_0x148.field_0x0[0] && m_visible && m_project != 0) {
        RCPtr<CScene> scene = m_project->GetScene("VHArrow");

        if (scene.Get() != 0) {
            int screen = UnkSingleton_8000DCC0::Instance()->fn_800623A0();

            if (screen == 0) {
                if (!PlaceScene(scene)) {
                    return;
                }
            } else {
                if (!PlaceScene(scene, screen)) {
                    return;
                }
            }

            if (!lbl_805EE1DC) {
                m_project->Update(args.dt);
            }
            m_project->Draw();
        }
    }
}

VehicleArrow::VehicleArrow() : m_impl(new VehicleArrowImpl) {}

/* Matching workaround: auto_inline around this destructor, as for the implementation's: the
 * shared_ptr counter's dispose deletes the arrow through checked_deleter and
 * checked_delete<VehicleArrow>, which the original keeps out of line. */
#pragma auto_inline on
VehicleArrow::~VehicleArrow() {}
#pragma auto_inline reset

void VehicleArrow::SetVisible(bool visible) {
    m_impl->m_visible = visible;
}

void VehicleArrow::SetPosition(const Fn8040Vector3 &position) {
    m_impl->m_position = position;
}

extern "C" boost::shared_ptr<VehicleArrow> fn_8033A9B8(void) {
    if (s_project != 0) {
        boost::shared_ptr<VehicleArrow> arrow(new VehicleArrow);

        return arrow;
    }

    boost::shared_ptr<VehicleArrow> none;

    return none;
}

extern "C" void fn_8033A938(void) {
    if (s_project == 0) {
        s_project = new CProject;
        s_project->LoadFile(TCsdSystem::Instance()->fn_800423B8("CsdFiles/VHArrow", 0));
    }
}

extern "C" void fn_8033A8F0(void) {
    if (s_project != 0) {
        delete s_project;
        s_project = 0;
    }
}
