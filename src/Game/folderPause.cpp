/* folderPause (class name from RTTI): the part of the pause screen with the mission icons, the
 * mission board and the pause text. File name inferred from the class. Method names are
 * placeholders. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/folderPause.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/TMessageDisp.h"
#include "Game/TCsdSystem.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/TPauseManager.h"
#include "Game/fn_80305BE8.h"

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;

/* The two float arguments of fn_80049BC0 and the value for TMessageDisp::field_0x64
 * (meanings unknown). */
static float lbl_805224C8[3] = {0.63f, 0.25f, 0.036f};

/* Copies the pause manager's status, takes the scenes from the project, puts each of the nine
 * scenes at the end of its motion and starts in state 0. */
folderPause::folderPause(CProject *project) {
    m_status = TPauseManager::Instance()->m_status;
    fn_800BA734(project);
    m_mission.fn_8003D9B0();
    m_iconHero.fn_8003D9B0();
    m_iconNormal.fn_8003D9B0();
    m_iconDark.fn_8003D9B0();
    m_missionBoard.fn_8003D9B0();
    m_changeMission.fn_8003D9B0();
    m_pause.fn_8003D9B0();
    m_pauseText.fn_8003D9B0();
    m_srText.fn_8003D9B0();
    m_state = 0;
}

folderPause::~folderPause() {}

/* Creates the "Root/Pause" scenes and, when that gives a scene list, takes the nine scenes from
 * it, "SRText" among them whatever field_0x4 becomes. field_0x4 becomes true only when
 * lbl_8057D6A0.field_0xCC.field_0x0 is 1 and bit 0x10 of the current record's field_0x8 is clear; when the
 * word is 1 the record is read without a check that the lookup found it. Then the record is looked
 * up again and, when it is found, for each of its three entries whose second word is -1 the
 * "dark", "normal" or "hero" node of that entry's icon scene is looked up and its pattern set to 0
 * when the scene has the node. */
void folderPause::fn_800BA734(CProject *project) {
    m_scenes = project->fn_8036D2FC("Root/Pause", 0);

    if (m_scenes != RCPtr<CSceneList>(0)) {
        m_mission.fn_800BAC10(m_scenes->fn_8036F470("Mission"));
        m_iconHero.fn_800BAC10(m_scenes->fn_8036F470("MIconHero"));
        m_iconNormal.fn_800BAC10(m_scenes->fn_8036F470("MIconNormal"));
        m_iconDark.fn_800BAC10(m_scenes->fn_8036F470("MIconDark"));
        m_missionBoard.fn_800BAC10(m_scenes->fn_8036F470("Mission_Board"));
        m_changeMission.fn_800BAC10(m_scenes->fn_8036F470("ChangeMission"));
        m_pause.fn_800BAC10(m_scenes->fn_8036F470("Pause"));
        m_pauseText.fn_800BAC10(m_scenes->fn_8036F470("PauseText"));
        m_srText.fn_800BAC10(m_scenes->fn_8036F470("SRText"));
    }

    if (lbl_8057D6A0.field_0xCC.field_0x0 != 1 ||
        (UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x8 & 0x10)) {
        field_0x4 = false;
    } else {
        field_0x4 = true;
    }

    const UnkRecord_80176C3C *record = UnkObject_800B74B4::Instance()->FindRecord(-1);

    if (record != 0) {
        for (int i = 0; i < 3; i++) {
            if (record->field_0x1C[i][1] == -1) {
                RCPtr<CNode> node;

                switch (i) {
                case 0:
                    node = m_iconDark.fn_8003CBEC()->fn_803666B4("dark");
                    break;
                case 1:
                    node = m_iconNormal.fn_8003CBEC()->fn_803666B4("normal");
                    break;
                case 2:
                    node = m_iconHero.fn_8003CBEC()->fn_803666B4("hero");
                    break;
                }

                if (node.Get() != lbl_805EE11C.Get()) {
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
    m_mission.fn_8003DA58("MissionOpen", 1);
    m_iconHero.fn_8003DA58("HeroOpen", 1);
    m_iconNormal.fn_8003DA58("NormalOpen", 1);
    m_iconDark.fn_8003DA58("DarkOpen", 1);
    m_missionBoard.fn_8003DA58("MBoardOpen", 1);
    m_changeMission.fn_8003DA58("CMissionOpen", 1);
    m_pause.fn_8003DA58("PauseOpen", 1);
    m_pauseText.fn_8003DA58("TextOpen", 1);

    {
        RCPtr<CNode> resume = m_pauseText.fn_8003CBEC()->fn_803666B4("resume");
        RCPtr<CNode> restart = m_pauseText.fn_8003CBEC()->fn_803666B4("restart");
        RCPtr<CNode> quit = m_pauseText.fn_8003CBEC()->fn_803666B4("quit");

        if (TPauseManager::Instance()->field_0x3D) {
            RCPtr<CNode> resumePlace = m_pauseText.fn_8003CBEC()->fn_803666B4("nresume");
            RCPtr<CNode> restartPlace = m_pauseText.fn_8003CBEC()->fn_803666B4("nrestart");
            RCPtr<CNode> quitPlace = m_pauseText.fn_8003CBEC()->fn_803666B4("nquit");

            resume->SetTranslation(resumePlace->GetTranslation());
            restart->SetTranslation(restartPlace->GetTranslation());
            quit->SetTranslation(quitPlace->GetTranslation());
            restart->SetHidden(0);
        } else {
            RCPtr<CNode> resumePlace = m_pauseText.fn_8003CBEC()->fn_803666B4("nresume2");
            RCPtr<CNode> quitPlace = m_pauseText.fn_8003CBEC()->fn_803666B4("nquit2");

            resume->SetTranslation(resumePlace->GetTranslation());
            quit->SetTranslation(quitPlace->GetTranslation());
            restart->SetHidden(1);
        }
    }

    if (field_0x4) {
        m_srText.fn_8003DA58("SROpen", 1);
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
        m_pauseText.fn_8003DA58("Resume", 1);
        break;
    case 1:
        m_pauseText.fn_8003DA58("Restart", 1);
        break;
    case 2:
        m_pauseText.fn_8003DA58("Quit", 1);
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
        m_changeMission.fn_8003DA58("arrowLend", 1);
        break;
    case 1:
        m_changeMission.fn_8003DA58("arrowM", 1);
        break;
    case 2:
        m_changeMission.fn_8003DA58("arrowRend", 1);
        break;
    }

    switch (TPauseManager::Instance()->m_status.selections.field_0x0[0]) {
    case 0:
        m_iconDark.fn_8003DA58("DarkSelect", 1);
        m_iconNormal.fn_8003DA58("NormalStationary", 1);
        m_iconHero.fn_8003DA58("HeroStationary", 1);
        break;
    case 1:
        m_iconDark.fn_8003DA58("DarkStationary", 1);
        m_iconNormal.fn_8003DA58("NormalSelect", 1);
        m_iconHero.fn_8003DA58("HeroStationary", 1);
        break;
    case 2:
        m_iconDark.fn_8003DA58("DarkStationary", 1);
        m_iconNormal.fn_8003DA58("NormalStationary", 1);
        m_iconHero.fn_8003DA58("HeroSelect", 1);
        break;
    }

    m_status.selections.field_0x0[0] = TPauseManager::Instance()->m_status.selections.field_0x0[0];
}

/* State 0 opens (fn_800BA1A8) when the pause manager shows a pad's menu. States 1 and 3 wait until
 * the "Mission" scene has nothing queued and its motion is over, then go to state 2 and state 0.
 * State 2 follows the two selection words: a changed first word queues "arrowL" when it went
 * down or "arrowR" when it went up and calls fn_800B9FAC, a changed second word calls
 * fn_800BA110; when the pause manager has left the menu it queues the closing motions and goes to
 * state 3. Every call then calls fn_8003D914(false) on the nine scene wrappers and returns whether
 * any of those calls returned true. */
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
        if (m_mission.fn_8003DBB0()) {
            m_state = 2;
        }
        break;
    case 2: {
        s32 last = m_status.selections.field_0x0[0];

        if (last != TPauseManager::Instance()->m_status.selections.field_0x0[0]) {
            if (TPauseManager::Instance()->m_status.selections.field_0x0[0] < last) {
                m_changeMission.fn_8003DA58("arrowL", 1);
            } else if (TPauseManager::Instance()->m_status.selections.field_0x0[0] > last) {
                m_changeMission.fn_8003DA58("arrowR", 1);
            }
            fn_800B9FAC();
        }

        if (m_status.selections.field_0x0[1] !=
            TPauseManager::Instance()->m_status.selections.field_0x0[1]) {
            fn_800BA110();
        }

        if (TPauseManager::Instance()->m_status.state != PAUSE_STATE_MENU_PAD_1 &&
            TPauseManager::Instance()->m_status.state != PAUSE_STATE_MENU_PAD_2) {
            m_mission.fn_8003DA58("MissionClose", 1);
            m_iconHero.fn_8003DA58("HeroClose", 1);
            m_iconNormal.fn_8003DA58("NormalClose", 1);
            m_iconDark.fn_8003DA58("DarkClose", 1);
            m_missionBoard.fn_8003DA58("MBoardClose", 1);
            m_changeMission.fn_8003DA58("CMissionClose", 1);
            m_pause.fn_8003DA58("PauseClose", 1);
            m_pauseText.fn_8003DA58("TextClose", 1);

            if (field_0x4) {
                m_srText.fn_8003DA58("SRClose", 1);
            }

            m_state = 3;
        }
        break;
    }
    case 3:
        if (m_mission.fn_8003DBB0()) {
            m_status.state = TPauseManager::Instance()->m_status.state;
            m_state = 0;
        }
        break;
    }

    int count = m_mission.fn_8003D914(false);

    count += m_iconHero.fn_8003D914(false);
    count += m_iconNormal.fn_8003D914(false);
    count += m_iconDark.fn_8003D914(false);
    count += m_missionBoard.fn_8003D914(false);
    count += m_changeMission.fn_8003D914(false);
    count += m_pause.fn_8003D914(false);
    count += m_pauseText.fn_8003D914(false);
    count += m_srText.fn_8003D914(false);
    return count != 0;
}

/* Only in state 2, with lbl_8057D6A0's byte at 0x125 clear. It looks the current record up and
 * reads the second word of the record's entry for the first selection word, without checking that
 * the lookup found a record or that the selection word is 0, 1 or 2. When that word is not -1 it
 * looks the record up again, also unchecked, and when the record's field_0x44 is above 0 it takes
 * the message data and, when there is one, stores lbl_805224C8[2] in its field_0x64 and calls
 * fn_80049BC0 with the record's field_0x44, the first selection word, lbl_805224C8[0] and
 * lbl_805224C8[1], the last multiplied by 1.24 when fn_80305BE8 returns non-zero. */
void folderPause::fn_800B9B2C() {
    switch (m_state) {
    case 2:
        if (!lbl_8057D6A0.field_0xCC.field_0x59) {
            const UnkRecord_80176C3C *record = UnkObject_800B74B4::Instance()->FindRecord(-1);

            if (record->field_0x1C[TPauseManager::Instance()->m_status.selections.field_0x0[0]]
                                  [1] != -1) {
                int number = UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x44;

                if (number > 0) {
                    boost::shared_ptr<TMessageDisp> data = fn_80177C80();

                    if (data.get() != 0) {
                        data->field_0x64 = lbl_805224C8[2];

                        if (fn_80305BE8()) {
                            fn_80049BC0(data.get(), number,
                                        TPauseManager::Instance()->m_status.selections.field_0x0[0],
                                        0, 0, lbl_805224C8[0], 1.24f * lbl_805224C8[1], 0);
                        } else {
                            fn_80049BC0(data.get(), number,
                                        TPauseManager::Instance()->m_status.selections.field_0x0[0],
                                        0, 0, lbl_805224C8[0], lbl_805224C8[1], 0);
                        }
                    }
                }
            }
        }
        break;
    }
}
