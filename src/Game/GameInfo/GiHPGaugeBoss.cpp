/* TGiHPGaugeBoss (class name from RTTI): the task that shows a boss's gauge in the in-game display,
 * with its implementation class TGiHPGaugeBossImpl (name from the RTTI name of its draw callback's
 * binder). File name inferred from the class, without its T (see VehicleCar.cpp). Method and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/GameInfo/GiHPGaugeBoss.h"
#include "Game/CSD/csdmProject.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Render.h"
#include "Game/System/CsdSystem.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>

using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;

/* The gauge's settings, which SetEnabled and SetValue change. */
static bool s_enabled;
static float s_value;

/* The gauge itself: the CSD project BossGauge, drawn through a draw layer. */
class TGiHPGaugeBossImpl {
  public:
    TGiHPGaugeBossImpl();
    ~TGiHPGaugeBossImpl();

    /* While the gauge is enabled and the project has the scene "Scene_0000": sets the scene's frame
     * from the value and updates the project by the default step. dt is not read; the North
     * American Xbox release passes it all the same (0x285230). */
    void Update(float dt);
    /* The draw layer's callback: draws the project while g_gameState.displayFlags.isShown[0] is set
     * and the gauge is enabled. */
    void OnDraw(RednerDrawArgs &args) const;

    /* 0x0 */ boost::shared_ptr<Render> m_layer;
    /* 0x8 */ CProject *m_project;
};
CHECK_SIZEOF(TGiHPGaugeBossImpl, 0xC);

TGiHPGaugeBossImpl::TGiHPGaugeBossImpl() {
    s_enabled = false;
    s_value = 1.0f;
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite));
    m_layer->m_drawCallback =
        RenderDrawCallback(boost::bind(&TGiHPGaugeBossImpl::OnDraw, this, _1));
    m_project = new CProject;
    m_project->LoadFile(TCsdSystem::Instance()->GetProjectFileName("CsdFiles/BossGauge", false));
    m_project->CreateScenes(0);
}

TGiHPGaugeBossImpl::~TGiHPGaugeBossImpl() {
    if (m_project) {
        delete m_project;
    }
}

void TGiHPGaugeBossImpl::Update(float) {
    if (!m_project) {
        return;
    }
    if (!s_enabled) {
        return;
    }

    RCPtr<CScene> scene = m_project->GetScene("Scene_0000");

    if (scene) {
        float frame = scene->GetMotionEnd() - 1.0f;

        frame *= 1.0f - s_value;
        scene->SetFrame(frame);
        m_project->Update();
    }
}

void TGiHPGaugeBossImpl::OnDraw(RednerDrawArgs &args) const {
    if (!g_gameState.displayFlags.isShown[0]) {
        return;
    }
    if (!s_enabled) {
        return;
    }

    m_project->Draw();
}

TGiHPGaugeBoss::TGiHPGaugeBoss(Task *parent) : Task(parent), m_impl(new TGiHPGaugeBossImpl) {
    m_name = "TGiHPGaugeBoss";
    SetUpdateWhilePaused();
}

TGiHPGaugeBoss::~TGiHPGaugeBoss() {}

void TGiHPGaugeBoss::Update(float dt) {
    m_impl->Update(dt);
}

bool TGiHPGaugeBoss::SetEnabled(bool enabled) {
    bool previous = s_enabled;

    s_enabled = enabled;
    return previous;
}

float TGiHPGaugeBoss::SetValue(float value) {
    float previous = s_value;

    s_value = value;
    return previous;
}
