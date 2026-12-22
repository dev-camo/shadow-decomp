/* EggLastMech::EggLastMechSlotDisp2D (Game/EggLastMech.h), the 2D display of the boss's slot
 * machine, and its implementation class Impl, which draws a copy of the CSD project
 * CsdFiles/EggBoss through a draw layer. File name inferred from the class name in RTTI. Method,
 * member, static and local names are inferred or placeholders. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first).
 *
 * The draw callback is a boost::function built with boost::bind(&Impl::fn_8032DB64, this, _1);
 * its manager, invoker and copy functions come from the boost headers. */
#include "Game/EggLastMech.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/EggLastMechTask.h"
#include "Game/GiCsdHelpers.h"
#include "Game/Render.h"
#include "Game/TCsdSystem.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;

/* The nodes of the scene "DisplayLg" that fn_8032DE1C gives a pattern. */
static const char *s_iconNodeNames[] = {"icon1", "icon2", "icon3"};

/* The scenes of the three icons, attached to the node "Null_display_sml" of "DisplaySml". */
static const char *s_iconSceneNames[] = {"1", "2", "3"};

/* The pattern of the icon nodes for each choice that fn_8032DE1C takes. */
static const int s_iconPatterns[] = {0, 4, 3, 2, 1};

/* The project that every display copies; fn_8032D9B8 loads it and fn_8032D970 deletes it. */
static CProject *s_project;

/* Loads the shared project (the load hook's work, through fn_8032D9B8). The new project is used
 * without a test of the allocation. */
static void fn_8032EA54() {
    s_project = new CProject;
    s_project->LoadFile(TCsdSystem::Instance()->fn_800423B8("CsdFiles/EggBoss", 0));
}

namespace EggLastMech {

class EggLastMechSlotDisp2D::Impl {
  public:
    /* Requires a live layer manager from UnkLayerManager_80046178::Instance and a layer from
     * fn_8004E24C for the draw callback. Without the shared project it leaves m_project null; with
     * a copy, it uses the scenes "DisplayLg", "DisplaySml", "1", "2" and "3" without checking that
     * the project has them. A missing node "Null_display_sml" is passed on as a null anchor, which
     * CScene::fn_803663C0 accepts. */
    Impl();
    ~Impl();

    /* The draw layer's callback. Does nothing when there is no project or field_0x2C is set;
     * otherwise it runs fn_8032DBC4 and updates the project by args.dt, then draws it. */
    void fn_8032DB64(RednerDrawArgs &args);
    /* Steps m_state when "DisplaySml" exists: a request from RequestOpen plays the scene
     * forwards (state 1); state 1 becomes 2 once the scene has stopped, with field_0x24 set to
     * 2, and state 3 becomes 0 once it has stopped, with the scene back at frame 0. The step is
     * not used. */
    void fn_8032DBC4(float step);
    /* When "DisplaySml" exists, plays it backwards and sets m_state to 3. */
    void fn_8032DCEC();
    /* When icon scene part exists, sets its frame to 60 times value, less 50 when that is
     * above 50, and updates it by 0.001. part must be 0, 1 or 2 (not checked). */
    void fn_8032DD74(int part, float value);
    /* When "DisplayLg" exists, sets its motion kind from frame 0, resumes it and gives its
     * three icon nodes the pattern for choice (0 to 4, not checked); the nodes "icon1" to
     * "icon3" must exist. Then calls fn_8032DCEC. */
    void fn_8032DE1C(int choice, int kind);

    /* Matching workaround: EggLastMechSlotDisp2D::fn_8032D9E8 calls scoped_ptr's operator-> out
     * of line (USA (GUPE8P) 0x8032D9F4, the copy at 0x8032DA10), while fn_8032D9D8 expands it.
     * This compiler leaves the calls in the arguments of an inline call that is a whole
     * statement unexpanded, so the out-of-line call marks a statement headed by an inline
     * member; the member and its name are inferred. Revisit when the original source of the
     * class is found. */
    void RequestOpen() {
        m_openRequested = true;
    }

    /* 0x00 */ CProject *m_project; /* the copy of s_project, null without one */
    /* 0x04 */ RCPtr<CScene> m_displayLg;
    /* 0x08 */ RCPtr<CScene> m_displaySml;
    /* 0x0C */ RCPtr<CScene> m_iconScenes[3];
    /* 0x18 */ boost::shared_ptr<Render> m_layer;
    /* 0x20 */ bool m_openRequested;
    /* 0x24 */ float field_0x24; /* set to 2 when the opening ends; not read in this file */
    /* 0x28 */ int m_state;      /* 0 closed, 1 opening, 2 open, 3 closing */
    /* 0x2C */ bool field_0x2C;  /* set by fn_8032D9D8: stops drawing for good */
};
CHECK_SIZEOF(EggLastMechSlotDisp2D::Impl, 0x30);

EggLastMechSlotDisp2D::Impl::Impl()
    : m_project(0), m_displayLg(0), m_displaySml(0), m_openRequested(false), field_0x24(0.0f),
      m_state(0), field_0x2C(false) {
    for (int i = 0; i < 3; i++) {
        m_iconScenes[i].Reset(0);
    }

    m_layer = fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(21));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&Impl::fn_8032DB64, this, _1));

    if (s_project != 0) {
        m_project = new CProject(*s_project);

        if (m_project != 0) {
            m_project->fn_8036D598(0);

            m_displayLg = m_project->GetScene("DisplayLg");
            m_displayLg->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            m_displayLg->Pause();

            m_displaySml = m_project->GetScene("DisplaySml");
            m_displaySml->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            m_displaySml->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            m_displaySml->Pause();

            RCPtr<CNode> node = m_displaySml->fn_803666B4("Null_display_sml");

            for (int i = 0; i < 3; i++) {
                m_iconScenes[i] = m_project->GetScene(s_iconSceneNames[i]);
                m_iconScenes[i]->fn_803663C0(node);
                m_iconScenes[i]->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_LOOP);
                m_iconScenes[i]->Pause();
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
EggLastMechSlotDisp2D::Impl::~Impl() {
    if (m_project != 0) {
        delete m_project;
        m_project = 0;
    }
}
#pragma auto_inline reset

void EggLastMechSlotDisp2D::Impl::fn_8032DE1C(int choice, int kind) {
    if (m_displayLg.Get() != 0) {
        m_displayLg->SetMotion(kind);
        m_displayLg->SetFrame(0.0f);
        m_displayLg->Resume();

        for (u32 i = 0; i < 3; i++) {
            RCPtr<CNode> node = m_displayLg->fn_803666B4(s_iconNodeNames[i]);

            node->SetPattern(s_iconPatterns[choice]);
        }
    }

    fn_8032DCEC();
}

void EggLastMechSlotDisp2D::Impl::fn_8032DD74(int part, float value) {
    if (m_iconScenes[part].Get() != 0) {
        float frame = 60.0f * value;

        if (frame > 50.0f) {
            frame -= 50.0f;
        }

        m_iconScenes[part]->SetFrame(frame);
        m_iconScenes[part]->fn_803669B8(0.001f);
    }
}

void EggLastMechSlotDisp2D::Impl::fn_8032DCEC() {
    if (m_displaySml.Get() != 0) {
        m_displaySml->SetSpeed(-1.0f);
        m_displaySml->Resume();
        m_state = 3;
    }
}

void EggLastMechSlotDisp2D::Impl::fn_8032DBC4(float step) {
    if (m_displaySml.Get() == 0) {
        return;
    }

    if (m_openRequested) {
        m_openRequested = false;
        m_displaySml->SetSpeed(1.0f);
        m_displaySml->Resume();
        m_state = 1;
    }

    switch (m_state) {
    case 0:
        break;
    case 1:
        if (IsScenePaused(m_displaySml.operator->())) {
            field_0x24 = 2.0f;
            m_state = 2;
        }
        break;
    case 2:
        break;
    case 3:
        if (IsScenePaused(m_displaySml.operator->())) {
            m_displaySml->SetFrame(0.0f);
            m_state = 0;
        }
        break;
    }
}

void EggLastMechSlotDisp2D::Impl::fn_8032DB64(RednerDrawArgs &args) {
    if (m_project != 0 && !field_0x2C) {
        fn_8032DBC4(args.dt);
        m_project->Update(args.dt);
        m_project->Draw();
    }
}

EggLastMechSlotDisp2D::EggLastMechSlotDisp2D() : m_impl(new Impl) {}

/* Matching workaround: auto_inline around this destructor, as for the implementation's: the
 * shared_ptr counter's dispose deletes the display through checked_deleter and checked_delete,
 * which the original keeps out of line. */
#pragma auto_inline on
EggLastMechSlotDisp2D::~EggLastMechSlotDisp2D() {}
#pragma auto_inline reset

void EggLastMechSlotDisp2D::fn_8032DA3C(int choice, int kind) {
    m_impl->fn_8032DE1C(choice, kind);
}

void EggLastMechSlotDisp2D::fn_8032DA18(int part, float value) {
    m_impl->fn_8032DD74(part, value);
}

void EggLastMechSlotDisp2D::fn_8032D9E8() {
    m_impl->RequestOpen();
}

void EggLastMechSlotDisp2D::fn_8032D9D8() {
    m_impl->field_0x2C = true;
}

} // namespace EggLastMech

extern "C" void fn_8032D9B8(void) {
    fn_8032EA54();
}

extern "C" void fn_8032D970(void) {
    if (s_project != 0) {
        delete s_project;
        s_project = 0;
    }
}

namespace EggLastMech {

boost::shared_ptr<EggLastMechSlotDisp2D> fn_8032D744() {
    boost::shared_ptr<EggLastMechSlotDisp2D> display =
        boost::shared_ptr<EggLastMechSlotDisp2D>(new EggLastMechSlotDisp2D);

    return display;
}

} // namespace EggLastMech
