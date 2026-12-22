/* GiHPGaugeEnemy (class name from RTTI): an enemy HP gauge of the in-game display, with its
 * implementation class GiHPGaugeEnemyImpl (name from the RTTI name of its draw callback's binder).
 * File name inferred from the class. Method, member, static and local names are inferred.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/GiHPGaugeEnemy.h"
#include "Game/CSD/csdmProject.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/Render.h"
#include "Game/UnkManager_80009548.h"
#include "Game/TCsdSystem.h"
#include "Game/UnkScreen_80272E94.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "rw/rwcore.h"

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;

/* The project that every gauge copies; fn_800BECF8 loads it and fn_800BECB0 deletes it. */
static CProject *s_project;

/* The gauge itself: a copy of the CSD project HPBar, drawn through a draw layer. */
class GiHPGaugeEnemyImpl {
  public:
    GiHPGaugeEnemyImpl();
    ~GiHPGaugeEnemyImpl();

    /* Stores fn_8000F654's projection of the position in m_screenPosition. Returns false when its z
     * is below the near plane or above the far plane of UnkSingleton_8000DCC0's camera, below the
     * near distance or above the far distance, or when its x or y is outside the first rectangle of
     * the screen's record (fn_80272E94). Otherwise it sets both scales to the scale distance
     * divided by z, multiplies them by the first rectangle's width and height and divides them by
     * the second rectangle's (fn_80272E7C), gives the scene the translation of the point from the
     * first rectangle's corner and the two scales, and returns true. */
    bool PlaceScene(RCPtr<CScene> scene, int screen);
    /* Does nothing unless the scene has the nodes "outline", "outlinel" and "outliner". Otherwise
     * the factor is a quarter of the width, or 1 when the width is negative: it becomes the x
     * scale of "outline", and each of the three nodes gets its x translation from the project
     * times the factor. */
    void UpdateOutline(RCPtr<CScene> scene);
    /* The draw layer's callback. Does nothing unless lbl_8057D6A0's byte at 0x148 is set, the
     * gauge is enabled and there is a project. When the project has the scene "HPBar", it places
     * the scene for the current screen and returns without drawing when PlaceScene returns false;
     * otherwise it updates the outline, sets the scene's frame to 20 times 1 less the value and
     * calls the project's fn_8036DAD4. Then it draws the project. */
    void OnDraw(RednerDrawArgs &args);

    /* Matching workaround: the members below, except SetPosition, are inline functions that
     * GiHPGaugeEnemy's methods expand; their names and their form as members are inferred. In six
     * of those methods the original calls scoped_ptr's operator-> out of line (the copy at
     * 0x800BF000 in the USA release, called at 0x800BEFE4, 0x800BF01C, 0x800BF04C, 0x800BF0C8,
     * 0x800BF100 and 0x800BF130). This compiler leaves the calls in the arguments of an inline call
     * that is a whole statement or a returned value unexpanded, so such an operator-> call marks a
     * statement headed by an inline call; with the store written in GiHPGaugeEnemy::SetWidth,
     * operator-> is expanded and the method is 3 words against the original's 12. Revisit when the
     * original source of the class is found. */
    void SetWidth(float width) {
        m_width = width;
    }
    void SetFarDistance(float distance) {
        m_farDistance = distance;
    }
    void SetScaleDistance(float distance) {
        m_scaleDistance = distance;
    }
    /* The original calls an out-of-line copy of this member (0x800BF08C) from
     * GiHPGaugeEnemy::SetPosition (0x800BF068; the call is at 0x800BF078). This compiler does not expand an inline function
     * whose body calls another inline function, here the vector's assignment. */
    void SetPosition(const Fn8040Vector3 &position) {
        m_position = position;
    }
    float SetValue(float value) {
        float previous = m_value;

        m_value = value;
        return previous;
    }
    bool SetEnabled(bool enabled) {
        bool previous = m_enabled;

        m_enabled = enabled;
        return previous;
    }
    bool IsEnabled() const {
        return m_enabled;
    }

    /* 0x00 */ boost::shared_ptr<Render> m_layer;
    /* 0x08 */ CProject *m_project; /* left unset when there is no project to copy */
    /* 0x0C */ bool m_enabled;
    /* 0x10 */ float m_value;
    /* 0x14 */ float m_scaleDistance;
    /* 0x18 */ float m_nearDistance; /* the gauge is not drawn below this depth */
    /* 0x1C */ float m_farDistance;
    /* 0x20 */ Fn8040Vector3 m_position;
    /* 0x2C */ Fn8040Vector3 m_screenPosition; /* fn_8000F654's projection of m_position */
    /* 0x38 */ float m_scaleX;
    /* 0x3C */ float m_scaleY;
    /* 0x40 */ float m_width;
    /* The x translations that the project gives the nodes "outline", "outlinel" and "outliner". */
    /* 0x44 */ float m_outlineX;
    /* 0x48 */ float m_outlineLeftX;
    /* 0x4C */ float m_outlineRightX;
};
CHECK_SIZEOF(GiHPGaugeEnemyImpl, 0x50);

GiHPGaugeEnemyImpl::GiHPGaugeEnemyImpl() {
    m_enabled = false;
    m_value = 1.0f;
    m_scaleDistance = 50.0f;
    m_nearDistance = 20.0f;
    m_farDistance = 200.0f;
    m_width = -1.0f;
    m_layer = fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(12));
    m_layer->m_drawCallback =
        RenderDrawCallback(boost::bind(&GiHPGaugeEnemyImpl::OnDraw, this, _1));

    if (s_project != 0) {
        m_project = new CProject(*s_project);

        if (m_project != 0) {
            m_project->fn_8036D598(0);

            RCPtr<CScene> scene = m_project->GetScene("HPBar");
            RCPtr<CNode> node;

            node = scene->fn_803666B4("outline");
            if (node.Get() != 0) {
                m_outlineX = node->GetTranslateX();
            }

            node = scene->fn_803666B4("outlinel");
            if (node.Get() != 0) {
                m_outlineLeftX = node->GetTranslateX();
            }

            node = scene->fn_803666B4("outliner");
            if (node.Get() != 0) {
                m_outlineRightX = node->GetTranslateX();
            }
        }
    }
}

/* Matching workaround: auto_inline around this destructor. The original keeps checked_delete<T>
 * out of line and emits this destructor at its definition; with the stock GC/2.7 compiler and
 * -inline noauto that needs auto_inline here. A tooling constraint, not a claim about the original
 * source; revisit if a destructor called from checked_delete turns out to be inlined in the
 * original. */
#pragma auto_inline on
GiHPGaugeEnemyImpl::~GiHPGaugeEnemyImpl() {
    if (m_project != 0) {
        delete m_project;
    }
}
#pragma auto_inline reset

bool GiHPGaugeEnemyImpl::PlaceScene(RCPtr<CScene> scene, int screen) {
    UnkSingleton_8000DCC0 *singleton = UnkSingleton_8000DCC0::Instance();

    m_screenPosition = fn_8000F654(m_position, lbl_805F0170);

    if (m_screenPosition.z < singleton->field_0x0->nearPlane) {
        return false;
    }
    if (m_screenPosition.z > singleton->field_0x0->farPlane) {
        return false;
    }
    if (m_screenPosition.z < m_nearDistance) {
        return false;
    }
    if (m_screenPosition.z > m_farDistance) {
        return false;
    }

    UnkRect_80272E94 *first = fn_80272E94(screen);

    if (m_screenPosition.x > fn_80063018(first) || m_screenPosition.x < fn_8000F850(first) ||
        m_screenPosition.y > fn_80063008(first) || m_screenPosition.y < fn_8000F858(first)) {
        return false;
    }

    m_scaleX = m_scaleY = m_scaleDistance / m_screenPosition.z;

    UnkRect_80272E94 *second = fn_80272E7C(screen);

    m_scaleX = m_scaleX * first->size.w / second->size.w;
    m_scaleY = m_scaleY * first->size.h / second->size.h;
    scene->SetTranslation(m_screenPosition.x - first->pos.x, m_screenPosition.y - first->pos.y);
    scene->SetScale(m_scaleX, m_scaleY);
    return true;
}

void GiHPGaugeEnemyImpl::UpdateOutline(RCPtr<CScene> scene) {
    float width = m_width;

    if (width < 0.0f) {
        width = 4.0f;
    }

    RCPtr<CNode> outline = scene->fn_803666B4("outline");
    RCPtr<CNode> left = scene->fn_803666B4("outlinel");
    RCPtr<CNode> right = scene->fn_803666B4("outliner");

    if (outline.Get() == 0 || left.Get() == 0 || right.Get() == 0) {
        return;
    }

    float scale = width / 4.0f;

    outline->SetScaleX(scale);
    outline->SetTranslateX(m_outlineX * scale);
    left->SetTranslateX(m_outlineLeftX * scale);
    right->SetTranslateX(m_outlineRightX * scale);
}

void GiHPGaugeEnemyImpl::OnDraw(RednerDrawArgs &args) {
    if (lbl_8057D6A0.field_0x148.field_0x0[0] && m_enabled && m_project != 0) {
        RCPtr<CScene> scene = m_project->GetScene("HPBar");

        if (scene.Get() != 0) {
            int screen = UnkSingleton_8000DCC0::Instance()->fn_800623A0();

            if (!PlaceScene(scene, screen)) {
                return;
            }

            UpdateOutline(scene);
            float frame = 20.0f * (1.0f - m_value);

            scene->SetFrame(frame);
            m_project->fn_8036DAD4();
        }

        m_project->Draw();
    }
}

GiHPGaugeEnemy::GiHPGaugeEnemy() : m_impl(new GiHPGaugeEnemyImpl) {}

/* Matching workaround: auto_inline around this destructor, as for the implementation's: the
 * shared_ptr counter's dispose deletes the gauge through checked_deleter and
 * checked_delete<GiHPGaugeEnemy>, which the original keeps out of line. */
#pragma auto_inline on
GiHPGaugeEnemy::~GiHPGaugeEnemy() {}
#pragma auto_inline reset

bool GiHPGaugeEnemy::IsEnabled() const {
    return m_impl->IsEnabled();
}

bool GiHPGaugeEnemy::SetEnabled(bool enabled) {
    return m_impl->SetEnabled(enabled);
}

float GiHPGaugeEnemy::SetValue(float value) {
    return m_impl->SetValue(value);
}

void GiHPGaugeEnemy::SetPosition(const Fn8040Vector3 &position) {
    m_impl->SetPosition(position);
}

void GiHPGaugeEnemy::SetScaleDistance(float distance) {
    m_impl->SetScaleDistance(distance);
}

void GiHPGaugeEnemy::SetFarDistance(float distance) {
    m_impl->SetFarDistance(distance);
}

void GiHPGaugeEnemy::SetWidth(float width) {
    m_impl->SetWidth(width);
}

extern "C" boost::shared_ptr<GiHPGaugeEnemy> fn_800BED6C(void) {
    boost::shared_ptr<GiHPGaugeEnemy> gauge(new GiHPGaugeEnemy);

    return gauge;
}

extern "C" void fn_800BECF8(void) {
    s_project = new CProject;
    s_project->LoadFile(TCsdSystem::Instance()->fn_800423B8("CsdFiles/HPBar", 0));
}

extern "C" void fn_800BECB0(void) {
    if (s_project != 0) {
        delete s_project;
    }
    s_project = 0;
}
