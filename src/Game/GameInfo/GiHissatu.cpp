/* TGiHissatu (class name from RTTI): the task that shows the hero and dark "Hissatu" displays of
 * the in-game display, two CSD projects held by TPjsCsd objects and drawn through a draw layer.
 * File name inferred from the class, without its T (see VehicleCar.cpp). Method and member names
 * are inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/GameInfo/GiHissatu.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Status/StageStatus.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

/* The project, the scene and the three motions of each display, and the command of the Y button
 * that opens it (name inferred). */
static const struct {
    const char *project;
    const char *scene;
    const char *openMotion;
    const char *shownMotion;
    const char *closeMotion;
    ActionButtons::CommandY command;
} s_displays[2] = {
    {"CsdFiles/Hissatu_Hero", "HissatuHero", "OpenHero", "Chaos_Control", "CloseHero",
     ActionButtons::COMMAND_Y_CHAOS_CONTROL},
    {"CsdFiles/Hissatu_Dark", "HissatuDark", "OpenDark", "Chaos_Blast", "CloseDark",
     ActionButtons::COMMAND_Y_CHAOS_BLAST},
};

TGiHissatu::TGiHissatu(Task *parent) : Task(parent) {
    m_name = "TGiHissatu";

    /* Matching workaround: the original leaves both flags unset. The first Update tests them before
     * assigning them (USA (GUPE8P) 0x800BDA98 or 0x800BDAEC). Start closed outside matching builds.
     * Revisit if an earlier writer is found. */
#ifndef SHADOW_MATCHING
    for (int i = 0; i < 2; i++) {
        m_displays[i].open = false;
    }
#endif

    LoadProjects();
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&TGiHissatu::OnDraw, this, _1));
}

/* Matching workaround: the destructor's cleanup loop is in an inline function that the
 * destructor expands. Its name and its form as a member (and not a free function) are inferred;
 * the original has no out-of-line copy of it. The original loads zero into the loop's counter and
 * copies the counter's register into the display offset before the loop. That fits a counter
 * that is a compiler temporary, which the local of an expanded inline function is (other compiler
 * transformations can produce such a temporary too). With the loop written in the destructor the
 * counter is an ordinary local and the build loads zero twice (2 of the destructor's 41 words
 * differ). Revisit when the class's original source is found, or another source form gives the
 * copy. */
inline void TGiHissatu::ReleaseProjects() {
    for (int i = 0; i < 2; i++) {
        m_displays[i].csd.Unload();
    }
}

TGiHissatu::~TGiHissatu() {
    ReleaseProjects();
}

/* Does nothing when StageStatus::GetPlayer(0) returns null. Otherwise, for each display: when the Y
 * button's command is the display's and the display is not open, it becomes open and its opening
 * motion and then its shown motion are queued (the first to play once, the second to repeat). When
 * the command differs and the display is open, the next queued motion is started, the display stops
 * being open and its shown motion and then its closing motion are queued, both to play once. Each
 * display is then updated (TPjsCsd::Update). */
void TGiHissatu::Update(float dt) {
    int i;
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(0);

    if (playerStatus) {
        for (i = 0; i < 2; i++) {
            if (s_displays[i].command == playerStatus->m_buttons.GetCommandY() &&
                !m_displays[i].open) {
                m_displays[i].open = true;
                m_displays[i].csd.AddMotion(s_displays[i].openMotion, true);
                m_displays[i].csd.AddMotion(s_displays[i].shownMotion, false);
            } else if (s_displays[i].command != playerStatus->m_buttons.GetCommandY() &&
                       m_displays[i].open) {
                m_displays[i].csd.StartNextMotion();
                m_displays[i].open = false;
                m_displays[i].csd.AddMotion(s_displays[i].shownMotion, true);
                m_displays[i].csd.AddMotion(s_displays[i].closeMotion, true);
            }

            m_displays[i].csd.Update();
        }
    }
}

void TGiHissatu::LoadProjects() {
    TPjsCsd *csd;

    for (int i = 0; i < 2; i++) {
        csd = &m_displays[i].csd;
        csd->LoadFile(s_displays[i].project);
        csd->SetSceneName(s_displays[i].scene);
        csd->AddMotion(s_displays[i].closeMotion, true);
        csd->StartNextMotion();
    }
}

void TGiHissatu::OnDraw(RednerDrawArgs &args) {
    if (!g_gameState.displayFlags.isShown[0]) {
        return;
    }

    for (int i = 0; i < 2; i++) {
        m_displays[i].csd.Draw();
    }
}
