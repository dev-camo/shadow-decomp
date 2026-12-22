/* StageAction::ContinueAction (file name inferred from the namespace/class name). Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/EffectManagerPJS.h"
#include "Game/Gadget.h"
#include "Game/PlayerManage.h"
#include "Game/Singleton.h"
#include "Game/StageAction.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/TStageInitalizeTask.h"
#include "Game/Task.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkEffectRW3Parameters.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkManager_8006F754.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkOwnerManager_800C9B84.h"
#include "Game/UnkRenderManager_800289B0.h"
#include "Game/UnkSwitchCounter_801660A0.h"
#include "Game/fn_801A1FA0.h"
#include "Game/NpcManage.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

extern "C" {
void fn_80178B80(UnkManager_80079808 *manager);
}

namespace StageAction {

ContinueAction::ContinueAction() : m_state(0), m_timer(0) {
    UnkManager_80074470 *mgr = UnkManager_80074470::Instance();
    mgr->field_0x14 = 1;
    fn_80173878(1.0f, 0, 1);
    fn_80203970(&lbl_8057D6A0.field_0xA8, true);
    lbl_8057D6A0.field_0xC.field_0x10 = 0.0f;
}

ContinueAction::~ContinueAction() {
    UnkManager_80074470 *mgr = UnkManager_80074470::Instance();
    mgr->field_0x14 = 0;
    lbl_8057D6A0.field_0xC.field_0x10 = 1.0f;
}

void ContinueAction::fn_8017458C() {
    switch (m_state) {
    case 0:
        if (fn_80044E10() == 1) {
            fn_801FABE4(UnkManager_80109D64::Instance());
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
            fn_800CB758(UnkOwnerManager_800C9B84::Instance());
            fn_80074C10(UnkManager_8006F754::Instance());
            SwitchCounterSingleton::Instance()->fn_80165D4C();
            m_timer = 2;
            m_state = 1;
        }
        break;
    case 1:
        if (m_timer-- < 0) {
            if (fn_80178B5C(UnkManager_80079808::Instance(), 0)->field_0x20.field_0x0 == 0) {
                fn_800CB654(UnkOwnerManager_800C9B84::Instance());
                UnkManager_80074470::Instance()->fn_80175EEC(11, true);
            } else {
                fn_80178B80(UnkManager_80079808::Instance());
#if defined(VERSION_GUPE8P)
                UnkManager_8006D6A8::Instance()->fn_8016DF7C();
#endif
                fn_80074B58(UnkManager_8006F754::Instance());
                fn_80176E84(true);
                for (int i = 0; i < 2; ++i) {
                    boost::weak_ptr<CharInfo> wp = fn_800A8B74(UnkManager_80074194::Instance(), i);
                    boost::shared_ptr<CharInfo> sp = wp.lock();
                    if (sp) {
                        fn_800B7EF8(boost::weak_ptr<CharInfo>(sp));
                    }
                }
                m_timer = 2;
                m_state = 2;
            }
        }
        break;
    case 2:
        if (m_timer-- < 0) {
            fn_800CB654(UnkOwnerManager_800C9B84::Instance());
            new TStageInitalizeTask(UnkTaskManager_8001C4F8::Instance()->GetLayer(3), 2);
            UnkManager_80074470::Instance()->fn_80175EEC(2, true);
            Sonicteam::System::Singleton<Unk801A2AF4,
                                         Sonicteam::System::CreateStatic<Unk801A2AF4> >::Instance()
                ->fn_801A24EC();
#if !defined(VERSION_GUPE8P)
            UnkManager_8006D6A8::Instance()->fn_8016DF7C();
#endif
            UnkRenderManagerSingleton_800289B0::Instance()->ClearSlots();
            const UnkRecord_80176C3C *record =
                UnkObject_800B74B4::Instance()->FindRecord(lbl_8057D6A0.field_0xA8.field_0x0);
            if (record != 0 && record->field_0x10 != 0) {
                record->field_0x10();
            }
            lbl_8057D6A0.field_0xC.field_0x24 = 1.0f;
            lbl_8057D6A0.field_0xC.field_0x18 = 1.0f;
        }
        break;
    }
}

bool ContinueAction::fn_8013D37C() {
    if (m_state == 2) {
        return true;
    }
    return false;
}

} // namespace StageAction
