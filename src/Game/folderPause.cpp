/* folderPause (class name from RTTI): the part of the pause screen with the mission icons, the
 * mission board and the pause text. File name inferred from the class. Method names are
 * placeholders. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/folderPause.h"
#include "Game/GameState.h"
#include "Game/TMessageDisp.h"
#include "Game/TCsdSystem.h"
#include "Game/StageInfoTable.h"
#include "Game/StageManager.h"
#include "Game/StageSequenceManager.h"
#include "Game/TPauseManager.h"
#include "Game/PalSel.h"

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;

/* Message position and font height. */
static float lbl_805224C8[3] = {0.63f, 0.25f, 0.036f};

/* Copies the pause manager's status, takes the scenes from the project, puts each of the nine
 * scenes at the end of its motion and starts in state 0. */
folderPause::folderPause(CProject *project) {
    m_status = TPauseManager::Instance()->m_status;
    fn_800BA734(project);
    m_mission.Stop();
    m_iconHero.Stop();
    m_iconNormal.Stop();
    m_iconDark.Stop();
    m_missionBoard.Stop();
    m_changeMission.Stop();
    m_pause.Stop();
    m_pauseText.Stop();
    m_srText.Stop();
    m_state = 0;
}

folderPause::~folderPause() {}

/* Creates the "Root/Pause" scenes and, when that gives a scene list, takes the nine scenes from it,
 * "SRText" among them whatever field_0x4 becomes. field_0x4 becomes true only when the stage
 * sequence mode is MODE_STORY and the stage is not one of the last story
 * (StageInfo::FLAG_LAST_STORY); in that mode the record is read without a check that the lookup
 * found it. Then the record is looked up again and, when it is found, for each of the three
 * missions that the stage does not have (missionId -1) the "dark", "normal" or "hero" node of the
 * mission's icon scene is looked up and its pattern set to 0 when the scene has the node. */
void folderPause::fn_800BA734(CProject *project) {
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

    if (g_gameState.sequence.mode != StageSequence::Manager::MODE_STORY ||
        (StageInfoTable::Instance()->FindRecord(-1)->flags & StageInfo::FLAG_LAST_STORY)) {
        field_0x4 = false;
    } else {
        field_0x4 = true;
    }

    const StageInfo *record = StageInfoTable::Instance()->FindRecord(-1);

    if (record != 0) {
        for (int i = 0; i < 3; i++) {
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
 * "restart" when the pause manager's byte at 0x3D is set; otherwise places "resume" and "quit" at
 * "nresume2" and "nquit2" and hides "restart". With field_0x4 set it also queues the "SRText"
 * scene's opening motion. It ends with fn_800BA110 and fn_800B9FAC and state 1. */
void folderPause::fn_800BA1A8() {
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

        if (TPauseManager::Instance()->field_0x3D) {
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

    if (field_0x4) {
        m_srText.AddMotion("SROpen", TPjsSceneTour::REPEAT_ONCE);
    }

    fn_800BA110();
    fn_800B9FAC();
    m_state = 1;
}

/* Queues the pause text's "Resume", "Restart" or "Quit" motion for the values 0, 1 and 2 of the
 * pause manager's second selection word and copies that word. */
void folderPause::fn_800BA110() {
    switch (TPauseManager::Instance()->m_status.selections.field_0x0[1]) {
    case 0:
        m_pauseText.AddMotion("Resume", TPjsSceneTour::REPEAT_ONCE);
        break;
    case 1:
        m_pauseText.AddMotion("Restart", TPjsSceneTour::REPEAT_ONCE);
        break;
    case 2:
        m_pauseText.AddMotion("Quit", TPjsSceneTour::REPEAT_ONCE);
        break;
    }

    m_status.selections.field_0x0[1] = TPauseManager::Instance()->m_status.selections.field_0x0[1];
}

/* For the values 0, 1 and 2 of the pause manager's first selection word, queues the "arrowLend",
 * "arrowM" or "arrowRend" motion of the "ChangeMission" scene and the select motion of the dark,
 * normal or hero icon with the stationary motions of the other two, then copies that word. */
void folderPause::fn_800B9FAC() {
    switch (TPauseManager::Instance()->m_status.selections.field_0x0[0]) {
    case 0:
        m_changeMission.AddMotion("arrowLend", TPjsSceneTour::REPEAT_ONCE);
        break;
    case 1:
        m_changeMission.AddMotion("arrowM", TPjsSceneTour::REPEAT_ONCE);
        break;
    case 2:
        m_changeMission.AddMotion("arrowRend", TPjsSceneTour::REPEAT_ONCE);
        break;
    }

    switch (TPauseManager::Instance()->m_status.selections.field_0x0[0]) {
    case 0:
        m_iconDark.AddMotion("DarkSelect", TPjsSceneTour::REPEAT_ONCE);
        m_iconNormal.AddMotion("NormalStationary", TPjsSceneTour::REPEAT_ONCE);
        m_iconHero.AddMotion("HeroStationary", TPjsSceneTour::REPEAT_ONCE);
        break;
    case 1:
        m_iconDark.AddMotion("DarkStationary", TPjsSceneTour::REPEAT_ONCE);
        m_iconNormal.AddMotion("NormalSelect", TPjsSceneTour::REPEAT_ONCE);
        m_iconHero.AddMotion("HeroStationary", TPjsSceneTour::REPEAT_ONCE);
        break;
    case 2:
        m_iconDark.AddMotion("DarkStationary", TPjsSceneTour::REPEAT_ONCE);
        m_iconNormal.AddMotion("NormalStationary", TPjsSceneTour::REPEAT_ONCE);
        m_iconHero.AddMotion("HeroSelect", TPjsSceneTour::REPEAT_ONCE);
        break;
    }

    m_status.selections.field_0x0[0] = TPauseManager::Instance()->m_status.selections.field_0x0[0];
}

/* State 0 opens (fn_800BA1A8) when the pause manager shows a pad's menu. States 1 and 3 wait until
 * the "Mission" scene has nothing queued and its motion is over, then go to state 2 and state 0.
 * State 2 follows the two selection words: a changed first word queues "arrowL" when it went
 * down or "arrowR" when it went up and calls fn_800B9FAC, a changed second word calls
 * fn_800BA110; when the pause manager has left the menu it queues the closing motions and goes to
 * state 3. Every call then calls Update(false) on the nine scene tours and returns whether any of
 * those calls returned true. */
bool folderPause::fn_800B9D04() {
    switch (m_state) {
    case 0:
        if (TPauseManager::Instance()->m_status.state == PAUSE_STATE_MENU_PAD_1 ||
            TPauseManager::Instance()->m_status.state == PAUSE_STATE_MENU_PAD_2) {
            m_status.state = TPauseManager::Instance()->m_status.state;
            fn_800BA1A8();
        }
        break;
    case 1:
        if (m_mission.IsFinished()) {
            m_state = 2;
        }
        break;
    case 2: {
        s32 last = m_status.selections.field_0x0[0];

        if (last != TPauseManager::Instance()->m_status.selections.field_0x0[0]) {
            if (TPauseManager::Instance()->m_status.selections.field_0x0[0] < last) {
                m_changeMission.AddMotion("arrowL", TPjsSceneTour::REPEAT_ONCE);
            } else if (TPauseManager::Instance()->m_status.selections.field_0x0[0] > last) {
                m_changeMission.AddMotion("arrowR", TPjsSceneTour::REPEAT_ONCE);
            }
            fn_800B9FAC();
        }

        if (m_status.selections.field_0x0[1] !=
            TPauseManager::Instance()->m_status.selections.field_0x0[1]) {
            fn_800BA110();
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

            if (field_0x4) {
                m_srText.AddMotion("SRClose", TPjsSceneTour::REPEAT_ONCE);
            }

            m_state = 3;
        }
        break;
    }
    case 3:
        if (m_mission.IsFinished()) {
            m_status.state = TPauseManager::Instance()->m_status.state;
            m_state = 0;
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

/* Only in state 2, with g_gameState.sequence.isHardMode clear. It looks the current record up and
 * reads the id of the selected mission (the first selection word), without checking that the lookup
 * found a record or that the selection word is 0, 1 or 2. When the stage has that mission it looks
 * the record up again, also unchecked, and draws the mission's text: the message objectiveMessage,
 * when it is positive, with the first selection word as the branch. In PAL 50 Hz mode the y
 * coordinate scales by 1.24. */
void folderPause::fn_800B9B2C() {
    switch (m_state) {
    case 2:
        if (!g_gameState.sequence.isHardMode) {
            const StageInfo *record = StageInfoTable::Instance()->FindRecord(-1);

            if (record->missions[TPauseManager::Instance()->m_status.selections.field_0x0[0]]
                    .missionId != -1) {
                int number = StageInfoTable::Instance()->FindRecord(-1)->objectiveMessage;

                if (number > 0) {
                    boost::shared_ptr<TMessageDisp> data = GetStageMessageDisp();

                    if (data.get() != 0) {
                        data->m_fontHeight = lbl_805224C8[2];

                        if (IsPal50Hz()) {
                            data->DrawMessage(
                                number, TPauseManager::Instance()->m_status.selections.field_0x0[0],
                                0, lbl_805224C8[0], 1.24f * lbl_805224C8[1], 0, 0);
                        } else {
                            data->DrawMessage(
                                number, TPauseManager::Instance()->m_status.selections.field_0x0[0],
                                0, lbl_805224C8[0], lbl_805224C8[1], 0, 0);
                        }
                    }
                }
            }
        }
        break;
    }
}
