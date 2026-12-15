/* StageAction::GoalAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first).
 *
 * NonMatching residual: 5 of 6 paired functions (GoalAction::GoalAction, GoalAction::~GoalAction,
 * GoalAction::fn_8017458C, fn_802051F8, GoalAction::fn_802050A0) match byte-for-byte;
 * GoalAction::fn_80204D00 matches 228/232 exact words (98.28%) with a single r0 <-> r3 register
 * swap on the four-instruction rank update at USA 0x80204EC8..0x80204ED8. */
#include "Game/ActStageController.h"
#include "Game/EffectManagerPJS.h"
#include "Game/Mission.h"
#include "Game/PlayerManage.h"
#include "Game/SecretKey.h"
#include "Game/Singleton.h"
#include "Game/StageAction.h"
#include "Game/TGameInfomation.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkEffectRW3Parameters.h"
#include "Game/UnkGameTime_801E45A4.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkManager_8006F754.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80078C88.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/UnkManager_80117578.h"
#include "Game/UnkManager_801D3140.h"
#include "Game/UnkMessageData_80049E1C.h"
#include "Game/TBlockManage.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80204874.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

extern "C" {
void fn_8017743C(UnkStageManager_80177D14 *manager);
void fn_8017786C(void);
}

static inline TPjsEventActionManager *GetEventActionManager(UnkObject_801723E0 *obj) {
    return obj->field_0x0 != 0 ? obj->field_0x0 : 0;
}

static inline const UnkRecord_80176C3C *GetStageRecord(UnkObject_800B74B4 *object, int index) {
    (void)object;
    return &lbl_804C4A18[index];
}

static inline bool IsEarlierTime(const UnkGameTime_801E45A4 &a, const UnkGameTime_801E45A4 &b) {
    if (a.m_minutes < b.m_minutes) {
        return true;
    }
    if (a.m_minutes > b.m_minutes) {
        return false;
    }
    if (a.m_seconds < b.m_seconds) {
        return true;
    }
    if (a.m_seconds > b.m_seconds) {
        return false;
    }
    if (a.m_centiseconds < b.m_centiseconds) {
        return true;
    }
    return false;
}

namespace StageAction {

GoalAction::GoalAction() {
    fn_800A8D48(fn_80074194());
    fn_800A8CF4(fn_80074194());
    fn_80203970(&lbl_8057D6A0.field_0xA8, true);
    UnkManager_80074470 *mgr = fn_80074470();
    mgr->field_0x14 = 1;
    fn_801D522C(UnkSoundManagerSingleton_80053164::Instance());
    fn_802050A0();
    m_savedField0xD1 = lbl_8057D6A0.field_0xCC.field_0x5;
    lbl_8057D6A0.field_0xCC.field_0x5 = 0;
    lbl_8057D6A0.field_0xA8.field_0xD = 1;
    fn_801D3928();
}

GoalAction::~GoalAction() {
    fn_800A8DFC(fn_80074194());
    lbl_8057D6A0.field_0xCC.field_0x5 = m_savedField0xD1;
    fn_8003A840()->FreeAll();
    UnkManager_8003A840 *mgr = fn_8003A840();
    mgr->field_0x1810 = 1;
    lbl_8057D6A0.field_0xA8.field_0xD = 0;
    fn_801FAAA4(fn_80109D64());
    fn_801D4C5C(UnkSoundManagerSingleton_80053164::Instance());
}

void GoalAction::fn_8017458C() {
    switch (m_state) {
    case 0:
        if (fn_80044E10() == 1) {
            m_timer -= lbl_8057D6A0.field_0xC.field_0x0;
            if (m_timer > 0) {
                return;
            }
            fn_802051F8(1.0f);
            const UnkRecord_80176C3C *record = fn_80176C3C(fn_800B74B4(), -1);
            fn_800A8D9C(fn_80074194());
            Sonicteam::System::Singleton<
                Effect::PJS::EffectManagerPJS,
                Sonicteam::System::CreateStatic<Effect::PJS::EffectManagerPJS> >::Instance()
                ->Clear();
            Effect::RW3::UnkEffectRW3Param1 param =
                Sonicteam::System::Singleton<
                    Effect::PJS::EffectManagerPJS,
                    Sonicteam::System::CreateStatic<Effect::PJS::EffectManagerPJS> >::Instance()
                    ->fn_8042E034();
            param.field_0x0 = 0;
            Sonicteam::System::Singleton<
                Effect::PJS::EffectManagerPJS,
                Sonicteam::System::CreateStatic<Effect::PJS::EffectManagerPJS> >::Instance()
                ->fn_8042E098(param);
            fn_801FAAB4(fn_80109D64());
            m_state = 1;
            int missionEvent = fn_800746E0(fn_8006F754(), m_missionType);
            int bossEvent = fn_800747E0(fn_8006F754());
            fn_8017743C(fn_80177D14());
            fn_80074CA8(fn_8006F754());
            UnkManager_80078C88Singleton::Instance()->UnloadAll();
            int eventId;
            if (lbl_8057D6A0.field_0xCC.field_0x59 != 0 ||
                lbl_8057D6A0.field_0xA8.field_0x0 == 0x2BC) {
                eventId = 0x3D4;
            } else if ((fn_80176C3C(fn_800B74B4(), -1)->field_0x8 & 0x8) != 0) {
                eventId = 0x39E;
            } else if ((record->field_0x8 & 0x1) != 0) {
                eventId = fn_8025D2C4(
                    Sonicteam::System::Singleton<
                        UnkManager_801D3140,
                        Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance(),
                    bossEvent);
            } else {
                switch (m_missionType) {
                case 0:
                case 2:
                    eventId = fn_8025D2C4(
                        Sonicteam::System::Singleton<
                            UnkManager_801D3140,
                            Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance(),
                        missionEvent);
                    break;
                case 1:
                    eventId = fn_8025D2C4(
                        Sonicteam::System::Singleton<
                            UnkManager_801D3140,
                            Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance(),
                        0xE);
                    break;
                }
            }
            if (lbl_8057D6A0.field_0xCC.field_0x59 != 0) {
                m_voiceId = 0x24E;
            } else {
                UnkMessageEntry_80049BC0 *entry = 0;
                boost::shared_ptr<UnkMessageData_80049E1C> msgData = fn_80177C80();
                if (msgData.get() != 0) {
                    entry = fn_80049E1C(msgData.get(), record->field_0x1C[m_missionType][2], 1, 0);
                }
                if (entry != 0) {
                    m_voiceId = entry->field_0x10;
                } else {
                    m_voiceId = -1;
                }
            }
            fn_8017786C();
            UnkManager_80109D64 *msgMgr = fn_80109D64();
            msgMgr->field_0x2C = 0;
            fn_8017430C(fn_801723E0(), eventId);
            fn_801D4E78(UnkSoundManagerSingleton_80053164::Instance());
            lbl_8057D6A0.field_0x148 = 0;
            fn_800C0358();
        }
        break;
    case 1: {
        TPjsEventActionManager *ev = GetEventActionManager(fn_801723E0());
        if (ev != 0) {
            if (ev->field_0x28 == 5) {
                fn_80172F48(ev, true);
                m_state = 2;
                m_waitFrames = 0;
            }
        } else {
            m_state = 2;
            m_waitFrames = 0;
        }
        break;
    }
    case 2:
        m_waitFrames++;
        if (m_waitFrames > 2) {
            TBlockManage *obj = lbl_8051CE88[0];
            /* Evaluates both flags eagerly to match the original or. at USA 0x80205568. */
            if (!(obj->field_0x978 | (obj->field_0x40 != 0))) {
                TPjsEventActionManager *ev = GetEventActionManager(fn_801723E0());
                if (ev != 0) {
                    fn_80172F48(ev, false);
                }
                fn_80173834(0.0f, 1);
                m_state = 3;
                m_timer = 0xB4;
                lbl_8057D6A0.field_0x60.field_0x0 = 0;
            }
        }
        break;
    case 3:
        m_timer -= lbl_8057D6A0.field_0xC.field_0x0;
        if (m_timer < 0x5A && m_prevTimer >= 0x5A && m_voiceId >= 0) {
            fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), m_voiceId, -1, -1);
        }
        if (m_timer <= 0) {
            fn_801D524C(UnkSoundManagerSingleton_80053164::Instance(), "sng_jin_roundclear.adx");
            if (lbl_8057D6A0.field_0xCC.field_0x59 != 0) {
                m_state = 6;
                m_timer = 0;
            } else if ((fn_80176C3C(fn_800B74B4(), -1)->field_0x8 & 0x10) != 0) {
                m_state = 5;
                m_timer = 0;
            } else if (lbl_8057D6A0.field_0xA8.field_0xA == 0) {
                if (lbl_8057D6A0.field_0xA8.field_0x9 != 0) {
                    fn_80202688(
                        Sonicteam::System::Singleton<
                            UnkManager_80117578,
                            Sonicteam::System::CreateStatic<UnkManager_80117578> >::Instance(),
                        3);
                } else {
                    switch (m_missionType) {
                    case 0:
                        fn_80202688(
                            Sonicteam::System::Singleton<
                                UnkManager_80117578,
                                Sonicteam::System::CreateStatic<UnkManager_80117578> >::Instance(),
                            1);
                        break;
                    case 2:
                        fn_80202688(
                            Sonicteam::System::Singleton<
                                UnkManager_80117578,
                                Sonicteam::System::CreateStatic<UnkManager_80117578> >::Instance(),
                            0);
                        break;
                    case 1:
                        fn_80202688(
                            Sonicteam::System::Singleton<
                                UnkManager_80117578,
                                Sonicteam::System::CreateStatic<UnkManager_80117578> >::Instance(),
                            2);
                        break;
                    }
                }
                m_state = 4;
            }
        }
        break;
    case 5:
        m_timer += lbl_8057D6A0.field_0xC.field_0x0;
        if (m_timer > 0x12C) {
            static const RwRGBA s_black = {0, 0, 0, 0};
            fn_80204874(&s_black);
            fn_80173878(1.0f, 0, 1);
            if (fn_80044E10() == 1) {
                UnkEntry_801D3140 entry;
                if (fn_8025D41C(
                        Sonicteam::System::Singleton<
                            UnkManager_801D3140,
                            Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance(),
                        &entry, 1, false) &&
                    static_cast<s32>(entry.field_0x4) == lbl_8057D6A0.field_0xA8.field_0x0) {
                    m_state = 7;
                    m_timer = 0;
                } else {
                    m_state = 10;
                }
            }
        }
        break;
    case 4:
        if (fn_8020261C(Sonicteam::System::Singleton<
                        UnkManager_80117578,
                        Sonicteam::System::CreateStatic<UnkManager_80117578> >::Instance())) {
            static const RwRGBA s_black = {0, 0, 0, 0};
            fn_80204874(&s_black);
            fn_80173878(1.0f, 0, 1);
            UnkEntry_801D3140 entry;
            if (fn_8025D41C(Sonicteam::System::Singleton<
                                UnkManager_801D3140,
                                Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance(),
                            &entry, 1, false) &&
                static_cast<s32>(entry.field_0x4) == lbl_8057D6A0.field_0xA8.field_0x0) {
                m_state = 7;
                m_timer = 0;
            } else {
                m_state = 10;
            }
        }
        break;
    case 6:
        m_timer += lbl_8057D6A0.field_0xC.field_0x0;
        if (m_timer > 0x12C) {
            static const RwRGBA s_black = {0, 0, 0, 0};
            fn_80204874(&s_black);
            fn_80173878(1.0f, 0, 1);
            if (fn_80044E10() == 1) {
                m_state = 10;
            }
        }
        break;
    case 7:
        if (fn_80044E10() == 1) {
            if (m_timer == 0) {
                lbl_8057D6A0.field_0xCC.field_0x5 = 1;
                fn_801742E0(fn_801723E0());
                fn_80177FA4(Sonicteam::System::Singleton<
                            UnkManager_80117578,
                            Sonicteam::System::CreateStatic<UnkManager_80117578> >::Instance());
            } else if (m_timer > 3 && fn_801723E0()->field_0x0 == 0) {
                if (fn_8025DBC0(fn_80178678(), 1)) {
                    m_state = 8;
                    fn_8017792C(0);
                    fn_801FAAB4(fn_80109D64());
                } else {
                    m_state = 10;
                }
            }
            m_timer++;
        }
        break;
    case 8: {
        TPjsEventActionManager *ev = GetEventActionManager(fn_801723E0());
        if (ev != 0 && ev->field_0x28 == 5) {
            fn_80173834(0.0f, 1);
            m_state = 9;
        }
        break;
    }
    case 9:
        if (fn_801723E0()->field_0x0 == 0) {
            fn_80173878(1.0f, 0, 1);
            m_state = 10;
        }
        break;
    case 10:
        if (fn_80044E10() == 1) {
            if (lbl_8057D6A0.field_0xA8.field_0x9 != 0) {
                UnkManager_80074470 *mgr = fn_80074470();
                mgr->field_0x10 = 6;
            } else {
                switch (m_missionType) {
                case 0: {
                    UnkManager_80074470 *mgr = fn_80074470();
                    mgr->field_0x10 = 3;
                    break;
                }
                case 2: {
                    UnkManager_80074470 *mgr = fn_80074470();
                    mgr->field_0x10 = 5;
                    break;
                }
                case 1: {
                    UnkManager_80074470 *mgr = fn_80074470();
                    mgr->field_0x10 = 4;
                    break;
                }
                }
            }
            lbl_8057D6A0.field_0xCC.field_0x5 = 1;
            fn_801742E0(fn_801723E0());
            fn_80204D00();
            switch (lbl_8057D6A0.field_0x38) {
            case 6:
            case 7:
            case 8:
                switch (lbl_8057D6A0.field_0xA8.field_0x4) {
                case 0x23:
                case 0x24:
                case 0x25:
                case 0x26:
                case 0x27:
                case 0x28:
                case 0x29:
                case 0x2A:
                case 0x2B:
                case 0x2C:
                    if (lbl_8057D6A0.field_0xCC.field_0x0 == 1) {
                        fn_80074470()->fn_80175EEC(0x10, true);
                    } else {
                        fn_80074470()->fn_80175EEC(0xA, true);
                    }
                    break;
                case 0x1B:
                    if (lbl_8057D6A0.field_0xCC.field_0x59 != 0) {
                        fn_80074470()->fn_80175EEC(0x10, true);
                    } else {
                        fn_80074470()->fn_80175EEC(0xA, true);
                    }
                    break;
                default:
                    fn_80074470()->fn_80175EEC(0xA, true);
                    break;
                }
                break;
            default:
                fn_80074470()->fn_80175EEC(0x10, true);
                break;
            }
        }
        break;
    }
    m_prevTimer = m_timer;
}

} // namespace StageAction

extern "C" void fn_802051F8(float value) {
    UnkManager_80044254 *mgr = UnkManagerSingleton_80044254::Instance();
    mgr->m_duration = value;
    mgr->m_rate = 1.0f / value;
}

namespace StageAction {

void GoalAction::fn_802050A0() {
    static const RwRGBA s_white = {255, 255, 255, 255};
    fn_80204874(&s_white);
    fn_802051F8(3.0f);
    fn_80173878(1.0f, 0, 1);
    m_state = 0;
    m_timer = 0x3C;
    m_missionType = 1;
    if (lbl_8057D6A0.field_0xA8.field_0x9 == 0) {
        for (int i = 0; i < 3; ++i) {
            boost::shared_ptr<Mission::Mission> mission = fn_800740E4(fn_8006D6A8(), i).lock();
            if (mission && mission->Field0xCEquals(1)) {
                m_missionType = i;
            }
        }
    } else {
        switch (fn_800BB74C()->field_0x0.field_0x30.field_0x68) {
        case 3:
            m_missionType = 0;
            break;
        case 4:
            m_missionType = 1;
            break;
        case 5:
            m_missionType = 2;
            break;
        }
    }
    lbl_8057D6A0.field_0xA8.field_0x1C = m_missionType;
}

void GoalAction::fn_80204D00() {
    UnkObject_800BB74C *save = fn_800BB74C();
    if (save == 0) {
        return;
    }
    UnkObject_801E5614 *data = &save->field_0x0.field_0x30;
    if (lbl_8057D6A0.field_0xCC.field_0x0 == 1) {
        if ((fn_80176C3C(fn_800B74B4(), -1)->field_0x8 & 0x10) != 0) {
            lbl_8057D6A0.field_0xCC.field_0x5C =
                fn_80178B5C(fn_80079808(), 0)->field_0x20.field_0x0;
        } else {
            data->field_0x4[data->field_0x0] = lbl_8057D6A0.field_0xA8.field_0x4;
            data->field_0x0++;
            data->field_0x4[data->field_0x0] =
                fn_80176C3C(fn_800B74B4(), -1)->field_0x1C[m_missionType][0];
            if (lbl_8057D6A0.field_0xA8.field_0x9 == 0) {
                data->field_0x68 = fn_80074470()->field_0x10;
            }
            for (int i = 0; i < 0x14; ++i) {
                if (lbl_8057D6A0.field_0xCC.field_0x8[i] != 0) {
                    data->field_0x74.fn_801E5828(i);
                } else {
                    data->field_0x74.fn_801E5810(i);
                }
            }
            data->field_0x64 = fn_80178B5C(fn_80079808(), 0)->field_0x20.field_0x0;
        }
    }
    if (lbl_8057D6A0.field_0xCC.field_0x59 != 0) {
        data->field_0x6C++;
        data->field_0x70 = fn_80178B5C(fn_80079808(), 0)->field_0x20.field_0x0;
    } else {
        int slot = (lbl_8057D6A0.field_0xA8.field_0x9 != 0) ? 1 : m_missionType;
        UnkRecord_801E5684 *stageRec =
            &save->field_0x0.field_0x30.field_0x78[lbl_8057D6A0.field_0xA8.field_0x4];
        stageRec->field_0x4[slot].field_0x0 = 1;
        stageRec->field_0x0++;

        if (stageRec->field_0x4[slot].field_0x4 > lbl_8057D6A0.field_0xA8.field_0x14) {
            stageRec->field_0x4[slot].field_0x4 = lbl_8057D6A0.field_0xA8.field_0x14;
        }
        if (stageRec->field_0x4[slot].field_0x14 < lbl_8057D6A0.field_0xA8.field_0x10) {
            stageRec->field_0x4[slot].field_0x14 = lbl_8057D6A0.field_0xA8.field_0x10;
        }
        UnkGameTime_801E45A4 clearTime(lbl_8057D6A0.field_0x88.field_0xC);
        if (IsEarlierTime(clearTime, stageRec->field_0x4[slot].field_0x8)) {
            stageRec->field_0x4[slot].field_0x8 = clearTime;
        }
        fn_8011BDA4();
        if (save->field_0x0.field_0x30.field_0x1699 == 0) {
            u8 allA = 1;
            s32 aCount = 0;
            for (int stageIdx = 5; stageIdx <= 0x2B; ++stageIdx) {
                if (stageIdx == 0x1B) {
                    continue;
                }
                const UnkRecord_80176C3C *rec = GetStageRecord(fn_800B74B4(), stageIdx);
                if ((rec->field_0x8 & 1) != 0) {
                    if (save->field_0x0.field_0x30.field_0x78[stageIdx].field_0x4[1].field_0x4 ==
                        0) {
                        aCount++;
                    } else {
                        allA = 0;
                    }
                } else {
                    for (int j = 0; j < 3; ++j) {
                        if (rec->field_0x1C[j][1] != -1) {
                            if (save->field_0x0.field_0x30.field_0x78[stageIdx]
                                    .field_0x4[j]
                                    .field_0x4 == 0) {
                                aCount++;
                            } else {
                                allA = 0;
                            }
                        }
                    }
                }
            }
            save->field_0x0.field_0x30.field_0x169C = aCount;
            save->field_0x0.field_0x30.field_0x1699 = allA;
        }
    }
    save->field_0x0.field_0x18.field_0x10 = lbl_8057D6A0.field_0x88.field_0x4;
}

} // namespace StageAction
