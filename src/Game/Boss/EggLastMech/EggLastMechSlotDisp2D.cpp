/* EggLastMech::EggLastMechSlotDisp2D (EggLastMechSlotDisp2D.h), the 2D display of the boss's
 * slot machine, and its implementation class Impl, which draws a copy of the CSD project
 * CsdFiles/EggBoss through a draw layer. File name inferred from the class name in RTTI. Method,
 * member, static and local names are inferred. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The draw callback is a boost::function built with boost::bind(&Impl::OnDraw, this, _1);
 * its manager, invoker and copy functions come from the boost headers. */
#include "Game/Boss/EggLastMech/EggLastMechSlotDisp2D.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/System/Render.h"
#include "Game/System/CsdSystem.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;

/* The nodes of the scene "DisplayLg" that ShowResult gives a pattern. */
static const char *s_iconNodeNames[] = {"icon1", "icon2", "icon3"};

/* The scenes of the three icons, attached to the node "Null_display_sml" of "DisplaySml". */
static const char *s_iconSceneNames[] = {"1", "2", "3"};

/* The pattern of the icon nodes for each mark that ShowResult takes. */
static const int s_iconPatterns[] = {0, 4, 3, 2, 1};

/* The project that every display copies; LoadProject loads it and UnloadProject deletes it. */
static CProject *s_project;

/* Loads the shared project (called by LoadProject). The new project is used without a test of the
 * allocation. */
static void LoadProjectImpl() {
    s_project = new CProject;
    s_project->LoadFile(TCsdSystem::Instance()->GetProjectFileName("CsdFiles/EggBoss", false));
}

namespace EggLastMech {

class EggLastMechSlotDisp2D::Impl {
  public:
    /* Requires a live RenderLevelManager::Instance() and a layer from CreateRender for the draw
     * callback. Without the shared project it leaves m_project null; with a copy, it uses the
     * scenes "DisplayLg", "DisplaySml", "1", "2" and "3" without checking that the project has
     * them. A missing node "Null_display_sml" is passed on as a null anchor, which
     * CScene::SetParent accepts. */
    Impl();
    ~Impl();

    /* The draw layer's callback. Does nothing when there is no project or m_hidden is set;
     * otherwise it runs UpdateSmallDisplay and updates the project by args.dt, then draws it. */
    void OnDraw(RednerDrawArgs &args);
    /* Steps m_state when "DisplaySml" exists: a request from RequestOpen plays the scene
     * forwards (STATE_OPENING); that state becomes STATE_OPEN once the scene has stopped, with
     * field_0x24 set to 2, and STATE_CLOSING becomes STATE_CLOSED once it has stopped, with the
     * scene back at frame 0. The step is not used. */
    void UpdateSmallDisplay(float step);
    /* When "DisplaySml" exists, plays it backwards and sets m_state to STATE_CLOSING. */
    void CloseSmallDisplay();
    /* When icon scene slot exists, sets its frame to 60 times value, less 50 when that is
     * above 50, and updates it by 0.001. slot must be SLOT_0, SLOT_1 or SLOT_2 (not checked). */
    void SetReelPosition(SlotId slot, float value);
    /* When "DisplayLg" exists, sets its motion for side from frame 0, resumes it and gives its
     * three icon nodes the pattern for mark (0 to 4, not checked); the nodes "icon1" to
     * "icon3" must exist. Then calls CloseSmallDisplay. */
    void ShowResult(SlotMark mark, SlotSide side);

    /* Matching workaround: EggLastMechSlotDisp2D::Open calls scoped_ptr's operator-> out of line
     * (USA (GUPE8P) 0x8032D9F4, the copy at 0x8032DA10), while Hide expands it. This compiler
     * leaves the calls in the arguments of an inline call that is a whole statement unexpanded, so
     * the out-of-line call marks a statement headed by an inline member; the member and its name
     * are inferred. Revisit when the original source of the class is found. */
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
    enum State { STATE_CLOSED, STATE_OPENING, STATE_OPEN, STATE_CLOSING };
    /* 0x28 */ State m_state;
    /* 0x2C */ bool m_hidden; /* set by Hide: stops drawing for good */
};
CHECK_SIZEOF_GC(EggLastMechSlotDisp2D::Impl, 0x30);
CHECK_SIZEOF_PS2(EggLastMechSlotDisp2D::Impl, 0x2C);

EggLastMechSlotDisp2D::Impl::Impl()
    : m_project(0), m_displayLg(0), m_displaySml(0), m_openRequested(false), field_0x24(0.0f),
      m_state(STATE_CLOSED), m_hidden(false) {
    for (int i = 0; i < 3; i++) {
        m_iconScenes[i].Reset(0);
    }

    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_SpriteFront));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&Impl::OnDraw, this, _1));

    if (s_project) {
        m_project = new CProject(*s_project);

        if (m_project) {
            m_project->CreateScenes(0);

            m_displayLg = m_project->GetScene("DisplayLg");
            m_displayLg->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            m_displayLg->Pause();

            m_displaySml = m_project->GetScene("DisplaySml");
            m_displaySml->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            m_displaySml->SetStartRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            m_displaySml->Pause();

            RCPtr<CNode> node = m_displaySml->GetNode("Null_display_sml");

            for (int i = 0; i < 3; i++) {
                m_iconScenes[i] = m_project->GetScene(s_iconSceneNames[i]);
                m_iconScenes[i]->SetParent(node);
                m_iconScenes[i]->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_LOOP);
                m_iconScenes[i]->Pause();
            }
        }
    }
}

EggLastMechSlotDisp2D::Impl::~Impl() {
    if (m_project) {
        delete m_project;
        m_project = 0;
    }
}

void EggLastMechSlotDisp2D::Impl::ShowResult(SlotMark mark, SlotSide side) {
    if (m_displayLg) {
        m_displayLg->SetMotion(side);
        m_displayLg->SetFrame(0.0f);
        m_displayLg->Resume();

        for (u32 i = 0; i < 3; i++) {
            RCPtr<CNode> node = m_displayLg->GetNode(s_iconNodeNames[i]);

            node->SetPattern(s_iconPatterns[mark]);
        }
    }

    CloseSmallDisplay();
}

void EggLastMechSlotDisp2D::Impl::SetReelPosition(SlotId slot, float value) {
    if (m_iconScenes[slot]) {
        float frame = 60.0f * value;

        if (frame > 50.0f) {
            frame -= 50.0f;
        }

        m_iconScenes[slot]->SetFrame(frame);
        m_iconScenes[slot]->Update(0.001f);
    }
}

void EggLastMechSlotDisp2D::Impl::CloseSmallDisplay() {
    if (m_displaySml) {
        m_displaySml->SetSpeed(-1.0f);
        m_displaySml->Resume();
        m_state = STATE_CLOSING;
    }
}

void EggLastMechSlotDisp2D::Impl::UpdateSmallDisplay(float step) {
    if (!m_displaySml) {
        return;
    }

    if (m_openRequested) {
        m_openRequested = false;
        m_displaySml->SetSpeed(1.0f);
        m_displaySml->Resume();
        m_state = STATE_OPENING;
    }

    switch (m_state) {
    case STATE_CLOSED:
        break;
    case STATE_OPENING:
        if (m_displaySml->IsPaused()) {
            field_0x24 = 2.0f;
            m_state = STATE_OPEN;
        }
        break;
    case STATE_OPEN:
        break;
    case STATE_CLOSING:
        if (m_displaySml->IsPaused()) {
            m_displaySml->SetFrame(0.0f);
            m_state = STATE_CLOSED;
        }
        break;
    }
}

void EggLastMechSlotDisp2D::Impl::OnDraw(RednerDrawArgs &args) {
    if (!m_project) {
        return;
    }
    if (m_hidden) {
        return;
    }
    UpdateSmallDisplay(args.dt);
    m_project->Update(args.dt);
    m_project->Draw();
}

EggLastMechSlotDisp2D::EggLastMechSlotDisp2D() : m_impl(new Impl) {}

EggLastMechSlotDisp2D::~EggLastMechSlotDisp2D() {}

void EggLastMechSlotDisp2D::ShowResult(SlotMark mark, SlotSide side) {
    m_impl->ShowResult(mark, side);
}

void EggLastMechSlotDisp2D::SetReelPosition(SlotId slot, float value) {
    m_impl->SetReelPosition(slot, value);
}

void EggLastMechSlotDisp2D::Open() {
    m_impl->RequestOpen();
}

void EggLastMechSlotDisp2D::Hide() {
    m_impl->m_hidden = true;
}

void EggLastMechSlotDisp2D::LoadProject() {
    LoadProjectImpl();
}

void EggLastMechSlotDisp2D::UnloadProject() {
    if (s_project) {
        delete s_project;
        s_project = 0;
    }
}

boost::shared_ptr<EggLastMechSlotDisp2D> EggLastMechSlotDisp2D::Create() {
    boost::shared_ptr<EggLastMechSlotDisp2D> display =
        boost::shared_ptr<EggLastMechSlotDisp2D>(new EggLastMechSlotDisp2D);

    return display;
}

} // namespace EggLastMech
