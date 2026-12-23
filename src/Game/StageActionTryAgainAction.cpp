/* StageAction::TryAgainAction (file name inferred from the namespace/class name). Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/GiGameOver.h"
#include "Game/PlayerManage.h"
#include "Game/Singleton.h"
#include "Game/StageAction.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_803560C8.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkManager_80109D64.h"

namespace StageAction {

TryAgainAction::TryAgainAction() : m_state(0) {
    UnkManager_80074470 *mgr = UnkManager_80074470::Instance();
    mgr->field_0x14 = 1;
    fn_80203970(&lbl_8057D6A0.field_0xA8, true);
    lbl_8057D6A0.field_0xC.field_0x10 = 0.0f;
    UnkManager_80109D64::Instance()->fn_801FAAB4();
    mgr = UnkManager_80074470::Instance();
    mgr->field_0x10 = 2;
    fn_800A8CF4(UnkManager_80074194::Instance());
}

TryAgainAction::~TryAgainAction() {
    lbl_8057D6A0.field_0xC.field_0x10 = 1.0f;
    UnkManager_80109D64::Instance()->fn_801FAAA4();
    UnkManager_80074470 *mgr = UnkManager_80074470::Instance();
    mgr->field_0x14 = 0;
    fn_802E3B3C();
}

void TryAgainAction::fn_8017458C() {
    if (lbl_8057D6A0.field_0xCC.field_0x59 != 0) {
        UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
        save->field_0x0.field_0x30.progress.field_0x6C = 0;
        UnkManager_80074470::Instance()->fn_80175EEC(10, true);
        UnkManager_80074470 *mgr = UnkManager_80074470::Instance();
        mgr->field_0x10 = 2;
        return;
    }

    const UnkRecord_80176C3C *record =
        UnkObject_800B74B4::Instance()->GetRecord(lbl_8057D6A0.field_0xA8.field_0x4);

    switch (m_state) {
    case 0:
        if (fn_802E3B64()) {
            m_selection = true;
            fn_802E3B0C(m_selection);
            m_state = 1;
        } else {
            m_state = 4;
        }
        break;
    case 1:
        if (!fn_802E3B20() &&
            fn_802E5810(Sonicteam::System::Singleton<
                        UnkManager_80117514,
                        Sonicteam::System::CreateStatic<UnkManager_80117514> >::Instance())) {
            bool up = false;
            bool down = false;
            bool confirm = false;
            if (fn_80356260(5, 4)) {
                up = true;
            } else if (fn_80356260(6, 4)) {
                down = true;
            } else if (fn_80356260(0, 4) || fn_80356260(1, 4)) {
                confirm = true;
            }
            if (record != 0 && (record->field_0x8 & 4) != 0) {
                if (fn_80356260(5, 5)) {
                    up = true;
                } else if (fn_80356260(6, 5)) {
                    down = true;
                } else if (fn_80356260(0, 5) || fn_80356260(1, 5)) {
                    confirm = true;
                }
            }
            if (!m_selection && up) {
                m_selection = true;
                fn_802E3B0C(m_selection);
                fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE002, 0, 0);
            } else if (m_selection && down) {
                m_selection = false;
                fn_802E3B0C(m_selection);
                fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE002, 0, 0);
            } else if (confirm) {
                fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE003, 0, 0);
                fn_802E3AEC();
                m_state = 2;
            }
        }
        break;
    case 2:
        if (!fn_802E3B20()) {
            if (record != 0 && (record->field_0x8 & 4) != 0) {
                UnkManager_80074470::Instance()->fn_80175EEC(16, true);
                if (m_selection) {
                    UnkManager_80074470 *mgr = UnkManager_80074470::Instance();
                    mgr->field_0x10 = 6;
                } else {
                    UnkManager_80074470 *mgr = UnkManager_80074470::Instance();
                    mgr->field_0x10 = 2;
                }
            } else if (m_selection) {
                UnkManager_80074470::Instance()->fn_80175EEC(7, true);
            } else {
                UnkManager_80074470::Instance()->fn_80175EEC(16, true);
            }
            m_state = 3;
        }
        break;
    case 4:
        UnkManager_80074470::Instance()->fn_80175EEC(16, true);
        break;
    }
}

} // namespace StageAction
