/* TGiHdGage (class name from RTTI): the task that shows the hero and dark gauges of the in-game
 * display, two CSD projects drawn through a draw layer. File name inferred from the class, without
 * its T (see VehicleCar.cpp). Method and member names are inferred. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/GameInfo/GiHdGage.h"
#include "Game/CSD/csdmProject.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/System/CsdSystem.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;

/* The project and the scene of each gauge (name inferred), by HeroDarkGauges::Kind. */
static const struct {
    const char *project;
    const char *scene;
} s_gaugeFiles[2] = {
    {"CsdFiles/HeroGauge", "Scene_0000"},
    {"CsdFiles/DarkGauge", "Scene_0000"},
};

TGiHdGage::TGiHdGage(Task *parent) : Task(parent) {
    m_name = "TGiHdGage";
    SetUpdateWhilePaused();

    /* Matching workaround: the original leaves the two values unset. Update reads each
     * previous value on its first visit with a scene (USA (GUPE8P) 0x800BD18C). Start at
     * zero outside matching builds. Revisit if an earlier writer is found. */
#ifndef SHADOW_MATCHING
    for (int i = 0; i < 2; i++) {
        m_gauges[i].value = 0;
    }
#endif

    LoadProjects();
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&TGiHdGage::OnDraw, this, _1));
}

/* Matching workaround: the destructor's cleanup loop is in an inline function that the
 * destructor expands. Its name and its form as a member (and not a free function) are inferred;
 * the original has no out-of-line copy of it. The original loads zero into the loop's counter and
 * copies the counter's register into the gauge offset before the loop. That fits a counter that
 * is a compiler temporary, which the local of an expanded inline function is (other compiler
 * transformations can produce such a temporary too). With the loop written in the destructor the
 * counter is an ordinary local and the build loads zero twice (2 of the destructor's 41 words
 * differ). Revisit when the class's original source is found, or another source form gives the
 * copy. */
inline void TGiHdGage::ReleaseProjects() {
    for (int i = 0; i < 2; i++) {
        delete m_gauges[i].project;
    }
}

TGiHdGage::~TGiHdGage() {
    ReleaseProjects();
}

/* For each gauge whose project has the scene: the shown value becomes the gauge's, or the mean of
 * the two (rounded towards zero) while the gauge's is above it, and is then capped at the gauge's
 * maximum. The scene's frame is set to the motion's end frame (truncated to an integer) times the
 * value, divided by the maximum as integers, and the project is updated by the default step. The
 * maximum must be nonzero. The conversion, sum, product and quotient must fit in a signed 32-bit
 * integer. */
void TGiHdGage::Update(float dt) {
    int i;
    HeroDarkGauges *gauges = &StageStatus::Instance()->m_gauges;

    for (i = 0; i < 2; i++) {
        RCPtr<CScene> scene = m_gauges[i].project->GetScene(s_gaugeFiles[i].scene);

        if (scene != g_nullScene) {
            int end = scene->GetMotionEnd();

            if (gauges->m_states[i].value > m_gauges[i].value) {
                m_gauges[i].value = (m_gauges[i].value + gauges->m_states[i].value) / 2;
            } else {
                m_gauges[i].value = gauges->m_states[i].value;
            }

            if (m_gauges[i].value > gauges->m_states[i].max) {
                m_gauges[i].value = gauges->m_states[i].max;
            }

            scene->SetFrame(end * m_gauges[i].value / gauges->m_states[i].max);
            m_gauges[i].project->Update();
        }
    }
}

void TGiHdGage::LoadProjects() {
    for (int i = 0; i < 2; i++) {
        m_gauges[i].project = new CProject;
        m_gauges[i].project->LoadFile(
            TCsdSystem::Instance()->GetProjectFileName(s_gaugeFiles[i].project, false));
        m_gauges[i].project->CreateScene(s_gaugeFiles[i].scene, 0, 0);
    }
}

void TGiHdGage::OnDraw(RednerDrawArgs &args) const {
    if (!g_gameState.displayFlags.isShown[0]) {
        return;
    }

    for (int i = 0; i < 2; i++) {
        m_gauges[i].project->Draw();
    }
}
