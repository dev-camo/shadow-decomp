/* folderPause (class name from RTTI): the part of the pause screen with the mission icons, the
 * mission board and the pause text. File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/GameInfo/folderPause.h"
#include "Game/GameState/GameState.h"
#include "Game/System/MessageDisp.h"
#include "Game/System/CsdSystem.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Stage/StageManager.h"
#include "Game/Stage/StageSequenceManager.h"
#include "Game/Common/PauseManager.h"
#include "Game/Advertise/PalSel.h"

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;

/* Where Draw puts the text of the selected mission and how high its font is (names inferred). */
struct MessageLayout {
    /* 0x0 */ float x;
    /* 0x4 */ float y;
    /* 0x8 */ float fontHeight;
};

static MessageLayout s_messageLayout = {0.63f, 0.25f, 0.036f};

/* The factor for the text's y coordinate in the 50 Hz mode (name inferred). The PS2 releases ask
 * for the mode, too, but draw the text at the same place (SLUS-21261, 0x458F54). */
#ifdef PLATFORM_PS2
static const float s_scale50Hz = 1.0f;
#else
static const float s_scale50Hz = 1.24f;
#endif

/* Copies the pause manager's status, takes the scenes from the project, puts each of the nine
 * scenes at the end of its motion and starts closed. */
folderPause::folderPause(CProject *project) {
    m_status = TPauseManager::Instance()->m_status;
    CreateScenes(project);
    m_mission.Stop();
    m_iconHero.Stop();
    m_iconNormal.Stop();
    m_iconDark.Stop();
    m_missionBoard.Stop();
    m_changeMission.Stop();
    m_pause.Stop();
    m_pauseText.Stop();
    m_srText.Stop();
    m_state = STATE_CLOSED;
}

folderPause::~folderPause() {}

/* Creates the "Root/Pause" scenes and, when that gives a scene list, takes the nine scenes from it,
 * "SRText" among them whatever m_hasStoryRoute becomes. That becomes true only when the stage
 * sequence mode is MODE_STORY and the stage is not one of the last story
 * (StageInfo::FLAG_LAST_STORY); in that mode the record is read without a check that the lookup
 * found it. Then the record is looked up again and, when it is found, for each of the three
 * missions that the stage does not have (missionId -1) the "dark", "normal" or "hero" node of the
 * mission's icon scene is looked up and its pattern set to 0 when the scene has the node. */
void folderPause::CreateScenes(CProject *project) {
    m_scenes = project->CreateScenes("Root/Pause", 0);

    if (m_scenes != RCPtr<CSceneList>(0)) {
        m_mission.SetScene(m_scenes->GetScene("Mission"));
        m_iconHero.SetScene(m_scenes->GetScene("MIconHero"));
        m_iconNormal.SetScene(m_scenes->GetScene("MIconNormal"));
        m_iconDark.SetScene(m_scenes->GetScene("MIconDark"));
        m_missionBoard.SetScene(m_scenes->GetScene("Mission_Board"));
        m_changeMission.SetScene(m_scenes->GetScene("ChangeMission"));
        m_pause.SetScene(m_scenes->GetScene("Pause"));
        m_pauseText.SetScene(m_scenes->GetScene("PauseText"));
        m_srText.SetScene(m_scenes->GetScene("SRText"));
    }

    if (g_gameState.sequence.mode != StageSequence::MODE_STORY ||
        (StageInfoTable::Instance()->FindRecord(-1)->flags & StageInfo::FLAG_LAST_STORY)) {
        m_hasStoryRoute = false;
    } else {
        m_hasStoryRoute = true;
    }

    const StageInfo *record = StageInfoTable::Instance()->FindRecord(-1);

    if (record) {
        for (int i = 0; i < Mission::Type::Count; i++) {
            if (record->missions[i].missionId == -1) {
                RCPtr<CNode> node;

                switch (i) {
                case Mission::Type::Dark:
                    node = m_iconDark.GetScene()->GetNode("dark");
                    break;
                case Mission::Type::Normal:
                    node = m_iconNormal.GetScene()->GetNode("normal");
                    break;
                case Mission::Type::Hero:
                    node = m_iconHero.GetScene()->GetNode("hero");
                    break;
                }

                if (node != g_nullNode) {
                    node->SetPattern(0);
                }
            }
        }
    }
}

/* Queues the opening motions of the eight scenes, places the "resume", "restart" and "quit" nodes
 * of the pause text at the positions of its "nresume", "nrestart" and "nquit" nodes and shows
 * "restart" when the pause manager's m_canRestart is set; otherwise places "resume" and "quit" at
 * "nresume2" and "nquit2" and hides "restart". With m_hasStoryRoute set it also queues the "SRText"
 * scene's opening motion. Then it shows the two selections. */
void folderPause::Open() {
    m_mission.AddMotion("MissionOpen", TPjsSceneTour::REPEAT_ONCE);
    m_iconHero.AddMotion("HeroOpen", TPjsSceneTour::REPEAT_ONCE);
    m_iconNormal.AddMotion("NormalOpen", TPjsSceneTour::REPEAT_ONCE);
    m_iconDark.AddMotion("DarkOpen", TPjsSceneTour::REPEAT_ONCE);
    m_missionBoard.AddMotion("MBoardOpen", TPjsSceneTour::REPEAT_ONCE);
    m_changeMission.AddMotion("CMissionOpen", TPjsSceneTour::REPEAT_ONCE);
    m_pause.AddMotion("PauseOpen", TPjsSceneTour::REPEAT_ONCE);
    m_pauseText.AddMotion("TextOpen", TPjsSceneTour::REPEAT_ONCE);

    {
        RCPtr<CNode> resume = m_pauseText.GetScene()->GetNode("resume");
        RCPtr<CNode> restart = m_pauseText.GetScene()->GetNode("restart");
        RCPtr<CNode> quit = m_pauseText.GetScene()->GetNode("quit");

        if (TPauseManager::Instance()->m_canRestart) {
            RCPtr<CNode> resumePlace = m_pauseText.GetScene()->GetNode("nresume");
            RCPtr<CNode> restartPlace = m_pauseText.GetScene()->GetNode("nrestart");
            RCPtr<CNode> quitPlace = m_pauseText.GetScene()->GetNode("nquit");

            resume->SetTranslation(resumePlace->GetTranslation());
            restart->SetTranslation(restartPlace->GetTranslation());
            quit->SetTranslation(quitPlace->GetTranslation());
            restart->SetHidden(0);
        } else {
            RCPtr<CNode> resumePlace = m_pauseText.GetScene()->GetNode("nresume2");
            RCPtr<CNode> quitPlace = m_pauseText.GetScene()->GetNode("nquit2");

            resume->SetTranslation(resumePlace->GetTranslation());
            quit->SetTranslation(quitPlace->GetTranslation());
            restart->SetHidden(1);
        }
    }

    if (m_hasStoryRoute) {
        m_srText.AddMotion("SROpen", TPjsSceneTour::REPEAT_ONCE);
    }

    ShowSelectedEntry();
    ShowSelectedMission();
    m_state = STATE_OPENING;
}

/* Queues the pause text's "Resume", "Restart" or "Quit" motion for the pause manager's selected
 * entry and copies that selection. */
void folderPause::ShowSelectedEntry() {
    switch (TPauseManager::Instance()->m_status.selections.entry) {
    case PAUSE_ENTRY_RESUME:
        m_pauseText.AddMotion("Resume", TPjsSceneTour::REPEAT_ONCE);
        break;
    case PAUSE_ENTRY_RESTART:
        m_pauseText.AddMotion("Restart", TPjsSceneTour::REPEAT_ONCE);
        break;
    case PAUSE_ENTRY_QUIT:
        m_pauseText.AddMotion("Quit", TPjsSceneTour::REPEAT_ONCE);
        break;
    }

    m_status.selections.entry = TPauseManager::Instance()->m_status.selections.entry;
}

/* For the pause manager's selected mission, dark, normal or hero, queues the "arrowLend", "arrowM"
 * or "arrowRend" motion of the "ChangeMission" scene and the select motion of the mission's icon
 * with the stationary motions of the other two, then copies that selection. */
void folderPause::ShowSelectedMission() {
    switch (TPauseManager::Instance()->m_status.selections.mission) {
    case Mission::Type::Dark:
        m_changeMission.AddMotion("arrowLend", TPjsSceneTour::REPEAT_ONCE);
        break;
    case Mission::Type::Normal:
        m_changeMission.AddMotion("arrowM", TPjsSceneTour::REPEAT_ONCE);
        break;
    case Mission::Type::Hero:
        m_changeMission.AddMotion("arrowRend", TPjsSceneTour::REPEAT_ONCE);
        break;
    }

    switch (TPauseManager::Instance()->m_status.selections.mission) {
    case Mission::Type::Dark:
        m_iconDark.AddMotion("DarkSelect", TPjsSceneTour::REPEAT_ONCE);
        m_iconNormal.AddMotion("NormalStationary", TPjsSceneTour::REPEAT_ONCE);
        m_iconHero.AddMotion("HeroStationary", TPjsSceneTour::REPEAT_ONCE);
        break;
    case Mission::Type::Normal:
        m_iconDark.AddMotion("DarkStationary", TPjsSceneTour::REPEAT_ONCE);
        m_iconNormal.AddMotion("NormalSelect", TPjsSceneTour::REPEAT_ONCE);
        m_iconHero.AddMotion("HeroStationary", TPjsSceneTour::REPEAT_ONCE);
        break;
    case Mission::Type::Hero:
        m_iconDark.AddMotion("DarkStationary", TPjsSceneTour::REPEAT_ONCE);
        m_iconNormal.AddMotion("NormalStationary", TPjsSceneTour::REPEAT_ONCE);
        m_iconHero.AddMotion("HeroSelect", TPjsSceneTour::REPEAT_ONCE);
        break;
    }

    m_status.selections.mission = TPauseManager::Instance()->m_status.selections.mission;
}

/* While closed, it opens when the pause manager shows a pad's menu. Opening and closing last until
 * the "Mission" scene has nothing queued and its motion is over. While open, it follows the two
 * selections: when the selected mission has changed it queues "arrowL" (a lower type) or "arrowR"
 * (a higher one) and shows the mission, when the selected entry has changed it shows the entry, and
 * when the pause manager has left the menu it queues the closing motions. Every call then calls
 * Update(false) on the nine scene tours and returns whether any of those calls returned true. */
bool folderPause::Update() {
    switch (m_state) {
    case STATE_CLOSED:
        if (TPauseManager::Instance()->m_status.state == PAUSE_STATE_MENU_PAD_1 ||
            TPauseManager::Instance()->m_status.state == PAUSE_STATE_MENU_PAD_2) {
            m_status.state = TPauseManager::Instance()->m_status.state;
            Open();
        }
        break;
    case STATE_OPENING:
        if (m_mission.IsFinished()) {
            m_state = STATE_OPEN;
        }
        break;
    case STATE_OPEN:
        if (m_status.selections.mission != TPauseManager::Instance()->m_status.selections.mission) {
            if (TPauseManager::Instance()->m_status.selections.mission <
                m_status.selections.mission) {
                m_changeMission.AddMotion("arrowL", TPjsSceneTour::REPEAT_ONCE);
            } else if (TPauseManager::Instance()->m_status.selections.mission >
                       m_status.selections.mission) {
                m_changeMission.AddMotion("arrowR", TPjsSceneTour::REPEAT_ONCE);
            }
            ShowSelectedMission();
        }

        if (m_status.selections.entry != TPauseManager::Instance()->m_status.selections.entry) {
            ShowSelectedEntry();
        }

        if (TPauseManager::Instance()->m_status.state != PAUSE_STATE_MENU_PAD_1 &&
            TPauseManager::Instance()->m_status.state != PAUSE_STATE_MENU_PAD_2) {
            m_mission.AddMotion("MissionClose", TPjsSceneTour::REPEAT_ONCE);
            m_iconHero.AddMotion("HeroClose", TPjsSceneTour::REPEAT_ONCE);
            m_iconNormal.AddMotion("NormalClose", TPjsSceneTour::REPEAT_ONCE);
            m_iconDark.AddMotion("DarkClose", TPjsSceneTour::REPEAT_ONCE);
            m_missionBoard.AddMotion("MBoardClose", TPjsSceneTour::REPEAT_ONCE);
            m_changeMission.AddMotion("CMissionClose", TPjsSceneTour::REPEAT_ONCE);
            m_pause.AddMotion("PauseClose", TPjsSceneTour::REPEAT_ONCE);
            m_pauseText.AddMotion("TextClose", TPjsSceneTour::REPEAT_ONCE);

            if (m_hasStoryRoute) {
                m_srText.AddMotion("SRClose", TPjsSceneTour::REPEAT_ONCE);
            }

            m_state = STATE_CLOSING;
        }
        break;
    case STATE_CLOSING:
        if (m_mission.IsFinished()) {
            m_status.state = TPauseManager::Instance()->m_status.state;
            m_state = STATE_CLOSED;
        }
        break;
    }

    int count = m_mission.Update(false);

    count += m_iconHero.Update(false);
    count += m_iconNormal.Update(false);
    count += m_iconDark.Update(false);
    count += m_missionBoard.Update(false);
    count += m_changeMission.Update(false);
    count += m_pause.Update(false);
    count += m_pauseText.Update(false);
    count += m_srText.Update(false);
    return count != 0;
}

/* Only while open, with g_gameState.sequence.isHardMode clear. It looks the current record up and
 * reads the id of the selected mission, without checking that the lookup found a record or that the
 * selection is 0, 1 or 2. When the stage has that mission it looks the record up again, also
 * unchecked, and draws the mission's text: the message objectiveMessage, when it is positive, with
 * the selected mission as the branch. In the 50 Hz mode s_scale50Hz moves it. */
void folderPause::Draw() {
    switch (m_state) {
    case STATE_OPEN:
        if (!g_gameState.sequence.isHardMode) {
            const StageInfo *record = StageInfoTable::Instance()->FindRecord(-1);

            if (record->missions[TPauseManager::Instance()->m_status.selections.mission]
                    .missionId != -1) {
                int number = StageInfoTable::Instance()->FindRecord(-1)->objectiveMessage;

                if (number > 0) {
                    boost::shared_ptr<TMessageDisp> data = GetStageMessageDisp();

                    if (data.get()) {
                        data->m_fontHeight = s_messageLayout.fontHeight;

                        if (IsPal50Hz()) {
                            data->DrawMessage(
                                number, TPauseManager::Instance()->m_status.selections.mission, 0,
                                s_messageLayout.x, s_scale50Hz * s_messageLayout.y, 0, 0);
                        } else {
                            data->DrawMessage(
                                number, TPauseManager::Instance()->m_status.selections.mission, 0,
                                s_messageLayout.x, s_messageLayout.y, 0, 0);
                        }
                    }
                }
            }
        }
        break;
    }
}
