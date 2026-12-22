/* StageSequence::PlayHard::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageSequencePlayHard.h"
#include "Game/Singleton.h"
#include "Game/StageManager.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/Render.h"
#include "Game/UnkManager_80117514.h"
#include "Game/TMessageDisp.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

static s32 lbl_8055F600[23] = {
    5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27,
};

namespace StageSequence {
namespace PlayHard {

struct Phase::Impl {
    Impl();
    ~Impl();
    bool UnkSlot1();
    void UpdatePlaying();
    void UpdateStaffroll();
    void UpdateSave();
    void UnkSlot2();

    /* 0x00 */ s32 m_state; /* name inferred; 0=playing, 1=staffroll, 2=save, 3=done */
    /* 0x04 */ boost::shared_ptr<TMessageDisp> m_saveMessage; /* name inferred */
    /* 0x0C */ SaveCycle::CycleTask *m_saveTask;              /* name inferred */
    /* 0x10 */ boost::shared_ptr<StageBase::Base> m_stage;    /* name inferred */
};
CHECK_SIZEOF(StageSequence::PlayHard::Phase::Impl, 0x18);

Phase::Impl::Impl() : m_saveTask(0) {
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    switch (lbl_80584720.field_0x20) {
    case 0: {
        save->field_0x0.field_0x30.field_0x6C = 0;
        save->field_0x0.field_0x30.field_0x70 = 0;
        UnkObject_800BB74C *resetSave = UnkObject_800BB74C::Instance();
        resetSave->field_0x0.field_0x30.field_0x70 = 3;
        break;
    }
    case 1:
        if (static_cast<u32>(save->field_0x0.field_0x30.field_0x6C) >= 23) {
            save->field_0x0.field_0x30.field_0x6C = 0;
            save->field_0x0.field_0x30.field_0x70 = 0;
        }
        break;
    }

    lbl_8057D6A0.field_0xCC.field_0x59 = 1;
    fn_800CBBFC(lbl_8057D6A0.field_0x148.field_0x0, 1, 3);
    m_stage = boost::shared_ptr<StageBase::Base>(
        new StageManager(UnkObject_800B74B4::Instance()
                             ->GetRecord(lbl_8055F600[save->field_0x0.field_0x30.field_0x6C])
                             ->field_0x0,
                         false));
    m_state = 0;
}

/* Matching workaround: #pragma auto_inline on/reset around Impl::~Impl() keeps
 * boost::checked_delete<Impl> out of line under -inline noauto (without it,
 * scoped_ptr<Impl>::~scoped_ptr expands checked_delete<Impl> inline). Revisit if a cleaner
 * inline trigger is found. */
#pragma auto_inline on
Phase::Impl::~Impl() {}
#pragma auto_inline reset

bool Phase::Impl::UnkSlot1() {
    switch (m_state) {
    case 0:
        UpdatePlaying();
        break;
    case 1:
        UpdateStaffroll();
        break;
    case 2:
        UpdateSave();
        break;
    case 3:
        return false;
    }
    return true;
}

void Phase::Impl::UpdatePlaying() {
    switch (m_stage->UnkSlot1()) {
    case 1:
        break;
    case 2:
        m_state = 3;
        break;
    case 3:
    case 4:
    case 5:
    case 6: {
        UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
        if (static_cast<u32>(save->field_0x0.field_0x30.field_0x6C) < 23) {
            m_stage.reset();
            fn_800CBBFC(lbl_8057D6A0.field_0x148.field_0x0, 1, 3);
            m_stage = boost::shared_ptr<StageBase::Base>(new StageManager(
                UnkObject_800B74B4::Instance()
                    ->GetRecord(lbl_8055F600[save->field_0x0.field_0x30.field_0x6C])
                    ->field_0x0,
                false));
        } else {
            m_stage.reset();
            m_stage = boost::shared_ptr<StageBase::Base>(new StageStaffroll(4, 1));
            m_state = 1;
            save->field_0x0.field_0x30.field_0x6C = 0;
        }
        break;
    }
    }
}

void Phase::Impl::UpdateStaffroll() {
    if (m_stage->UnkSlot1() == 8) {
        m_saveMessage = boost::shared_ptr<TMessageDisp>(new TMessageDisp("Save", true));
        fn_802E597C(Sonicteam::System::Singleton<
                        UnkManager_80117514,
                        Sonicteam::System::CreateStatic<UnkManager_80117514> >::Instance(),
                    m_saveMessage);
        m_saveTask =
            new SaveCycle::CycleTask(UnkLayerManager_80046178::Instance()->GetLevel(16), 2);
        m_state = 2;
    }
}

void Phase::Impl::UpdateSave() {
    if (m_saveTask != 0) {
        if (fn_802B8DF0(m_saveTask)) {
            m_saveTask->m_flags |= 1;
            m_saveTask = 0;
            fn_802E5958(Sonicteam::System::Singleton<
                        UnkManager_80117514,
                        Sonicteam::System::CreateStatic<UnkManager_80117514> >::Instance());
            m_state = 3;
        }
    } else if (fn_802E5810(Sonicteam::System::Singleton<
                           UnkManager_80117514,
                           Sonicteam::System::CreateStatic<UnkManager_80117514> >::Instance())) {
        m_state = 3;
    }
}

void Phase::Impl::UnkSlot2() {
    m_stage->UnkSlot2();
}

Phase::Phase() : m_impl(new Impl()) {}

Phase::~Phase() {}

bool Phase::UnkSlot1() {
    return m_impl->UnkSlot1();
}

void Phase::UnkSlot2() {
    m_impl->UnkSlot2();
}

} // namespace PlayHard
} // namespace StageSequence
