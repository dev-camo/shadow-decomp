/* Mission::MissionManagerTask and mission manager (UnkManager_8006D6A8) implementation.
 * Definitions are ordered to match the original translation unit (deferred inlining emits
 * last-defined first). */
#include "Game/MissionManagerTask.h"
#include "Game/MinMax.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkManager_8006F754.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/NpcManage.h"
#include <vector>

boost::shared_ptr<Mission::Mission> fn_8016B384(const UnkTable_8016C764 *table, int id, int index);

namespace Mission {

const char *MissionManagerTask::s_name = "MissionManagerTask";

MissionManagerTask::~MissionManagerTask() {
    UnkManager_8006D6A8::Instance()->fn_8016D89C();
}

void MissionManagerTask::Update(float dt) {
    UnkManager_8006D6A8::Instance()->fn_8016D974(dt);
}

} // namespace Mission

UnkManager_8006D6A8::UnkManager_8006D6A8()
    : field_0x0(0), field_0x4(-1), m_selected(MISSION_NORMAL) {}

UnkManager_8006D6A8::~UnkManager_8006D6A8() {}

void UnkManager_8006D6A8::fn_8016E108(Task *parent, int stageIndex) {
    field_0x4 = stageIndex;
    m_savedSelected = MISSION_NORMAL;
    m_selected = MISSION_NORMAL;
    fn_8016DE3C(m_selected);

    if (lbl_8057D6A0.field_0xCC.field_0x59 != 0) {
        field_0x8[MISSION_NORMAL] = fn_8016B384(
            &field_0x30, UnkObject_800B74B4::Instance()->GetRecord(stageIndex)->field_0x40,
            MISSION_NORMAL);
    } else {
        for (int i = 0; i < 3; i++) {
            s32 id = UnkObject_800B74B4::Instance()->GetMission(field_0x4, i);
            field_0x8[i] = fn_8016B384(&field_0x30, id, i);
        }
    }

    field_0x28 = 0;
    field_0x2C = -1.0f;
    field_0x29 = 0;

    int activeCount = 0;
    int timerCount = 0;
    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0) {
            activeCount++;
            if ((u8)field_0x8[i]->fn_8016AA90() != 0) {
                float duration = field_0x8[i]->fn_8016B228();
                field_0x2C = Max(field_0x2C, duration);
                timerCount++;
            }
        }
    }

    if (timerCount > 0) {
        field_0x28 = 1;
        if (timerCount == activeCount) {
            field_0x29 = 1;
        }
    }

    fn_80336FE4(&lbl_8057D6A0.field_0x88);
    if (field_0x28 != 0) {
        field_0x2C -= 0.001f;
        fn_80336FC0(&lbl_8057D6A0.field_0x88, field_0x2C);
        if (field_0x29 != 0) {
            lbl_8057D6A0.field_0x148.field_0x0[2] = 1;
        } else {
            lbl_8057D6A0.field_0x148.field_0x0[2] = 0;
        }
    } else {
        fn_80336FD0(&lbl_8057D6A0.field_0x88);
        lbl_8057D6A0.field_0x148.field_0x0[2] = 0;
    }

    fn_8016E070();
    field_0x0 = new Mission::MissionManagerTask(parent);
}

void UnkManager_8006D6A8::fn_8016E070() {
    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0) {
            switch (field_0x8[i]->GetField0x4()) {
            case 0x1C:
                field_0x8[i]->SetField0x14(1);
                field_0x8[i].get()->field_0x15 = 1;
                m_savedSelected = static_cast<UnkMissionType>(i);
                m_selected = static_cast<UnkMissionType>(i);
                fn_8016DE3C(m_selected);
                break;
            }
        }
    }
}

void UnkManager_8006D6A8::fn_8016DFF8() {
    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0) {
            field_0x8[i].get()->fn_8016B170();
        }
    }
    if (field_0x28 != 0) {
        fn_80336FB4(&lbl_8057D6A0.field_0x88);
    }
    m_savedSelected = m_selected;
}

void UnkManager_8006D6A8::fn_8016DF7C() {
    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0) {
            field_0x8[i].get()->fn_8016B110();
        }
    }
    if (field_0x28 != 0) {
        fn_80336F98(&lbl_8057D6A0.field_0x88);
    }
    fn_8016DE3C(m_savedSelected);
}

void UnkManager_8006D6A8::fn_8016DEF4() {
    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0) {
            field_0x8[i].get()->fn_8016B0AC();
        }
    }
    if (field_0x28 != 0) {
        fn_80336FC0(&lbl_8057D6A0.field_0x88, field_0x2C);
    }
    fn_8016DE3C(MISSION_NORMAL);
    fn_8016E070();
}

void UnkManager_8006D6A8::fn_8016DE3C(UnkMissionType type) {
    m_selected = type;
    fn_800749FC(UnkManager_8006F754::Instance(), m_selected);
    if (field_0x28 != 0 && field_0x29 == 0) {
        if (field_0x8[type].get() != 0) {
            if ((u8)field_0x8[type].get()->fn_8016AA90() != 0) {
                lbl_8057D6A0.field_0x148.field_0x0[2] = 1;
            } else {
                lbl_8057D6A0.field_0x148.field_0x0[2] = 0;
            }
        } else {
            lbl_8057D6A0.field_0x148.field_0x0[2] = 0;
        }
    }
}

u8 UnkManager_8006D6A8::fn_8016DDC4(UnkMissionType type) {
    if (lbl_8057D6A0.field_0xA8.field_0x9 != 0) {
        return 0;
    }
    if (type == MISSION_NORMAL) {
        return 1;
    }
    if (field_0x8[type].get() != 0) {
        return field_0x8[type]->GetField0x14();
    }
    return 0;
}

bool UnkManager_8006D6A8::fn_8016DA34() {
    std::vector<boost::shared_ptr<Mission::Mission> > goalMissions;
    goalMissions.clear();
    goalMissions.reserve(3);

    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0 &&
            (field_0x8[i].get()->fn_8016AF38() == 5 || field_0x8[i].get()->fn_8016AF38() == 1)) {
            goalMissions.push_back(field_0x8[i]);
        }
    }

    for (std::vector<boost::shared_ptr<Mission::Mission> >::iterator it = goalMissions.begin();
         it != goalMissions.end(); ++it) {
        if (it->get()->fn_8016AF38() == 5 && !(*it)->Field0xCEquals(2)) {
            it->get()->fn_8016B2A4();
            return true;
        }
    }

    for (std::vector<boost::shared_ptr<Mission::Mission> >::iterator it = goalMissions.begin();
         it != goalMissions.end(); ++it) {
        if (it->get()->fn_8016AF38() == 1) {
            it->get()->fn_8016B2A4();
            return true;
        }
    }

    return false;
}

void UnkManager_8006D6A8::fn_8016D9D8() {
    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0 && field_0x8[i].get()->field_0xC != 2) {
            return;
        }
    }
    UnkManager_80074470::Instance()->fn_80175EEC(15, false);
}

void UnkManager_8006D6A8::fn_8016D974(float dt) {
    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0) {
            field_0x8[i].get()->fn_8016B1D0(dt);
        }
    }
}

void UnkManager_8006D6A8::fn_8016D89C() {
    field_0x4 = -1;
    for (int i = 0; i < 3; i++) {
        field_0x8[i].reset();
    }
    fn_80336FD0(&lbl_8057D6A0.field_0x88);
    field_0x0 = 0;
}
