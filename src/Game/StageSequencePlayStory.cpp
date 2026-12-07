/* StageSequence::PlayStory::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageSequencePlayStory.h"
#include "Game/Singleton.h"
#include "Game/StageManager.h"
#include "Game/StageMovie.h"
#include "Game/StageSequencePlayHard.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkLayer_8004DFB0.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkManager_801D3140.h"
#include "Game/UnkMessageData_80049E1C.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"
#include "boost/shared_ptr.hpp"
#include "Game/StageRouteDisplay.h"
#include "boost/weak_ptr.hpp"
#include <cstdio>
#include <dolphin/types.h>
#include "layout_check.h"

static inline s32 GetStageId(UnkObject_800B74B4 * /* object */, s32 index) {
    return lbl_804C4A18[index].field_0x0;
}

static inline const UnkRecord_80176C3C *GetStageRecord(UnkObject_800B74B4 * /* object */,
                                                       s32 index) {
    return &lbl_804C4A18[index];
}

/* Matching workaround: non-inline class-template member emits the 16-bit popcount in the
 * class-template instantiation pass between __dt__sp_counted_base_impl and
 * dispose__sp_counted_base_impl (USA 0x802D2384) without inlining under -inline noauto. Revisit
 * if UnkFlags_800BBDD8 is recovered as a class template (such as a 16-bit bitset template). */
template <int N> struct UnkFlags_802D2384 {
    static u32 Count(const UnkFlags_800BBDD8 *flags);
};

template <int N> u32 UnkFlags_802D2384<N>::Count(const UnkFlags_800BBDD8 *flags) {
    u16 bits = flags->field_0x0;
    u32 mask = 1;
    u32 count = 0;
    for (int i = 0; i < N; i++) {
        if ((bits & mask) != 0) {
            count++;
        }
        mask <<= 1;
    }
    return count;
}

namespace StageSequence {
namespace PlayStory {

struct Phase::Impl {
    Impl();
    ~Impl();
    bool UnkSlot1();
    void QueueTransitionEvents();
    bool UpdatePreEvents();
    bool UpdateRouteDisplay();
    bool UpdatePlaying();
    void UnkSlot2();
    bool AdvanceStage(int status);
    bool UpdatePostEvents();
    bool StartSave();
    void UpdateStaffroll();
    bool UpdateSave();
    int SelectStaffroll(int *outFirstTime);

    /* 0x00 */ s32 m_state;                                          /* name inferred; 0..6 */
    /* 0x04 */ boost::shared_ptr<StageBase::Base> m_stage;           /* name inferred */
    /* 0x0C */ s32 m_nextStageId;                                    /* name inferred */
    /* 0x10 */ s32 m_prevStageId;                                    /* name inferred */
    /* 0x14 */ UnkSaveTask_802E3DBC *m_saveTask;                     /* name inferred */
    /* 0x18 */ boost::shared_ptr<UnkMessageData_80049E1C> m_saveMsg; /* name inferred */
    /* 0x20 */ bool m_skipNextFlag;                                  /* name inferred */
};
CHECK_SIZEOF(StageSequence::PlayStory::Phase::Impl, 0x24);

Phase::Impl::Impl() : m_state(0), m_saveTask(0), m_skipNextFlag(false) {
    UnkObject_800BB74C *save = fn_800BB74C();
    switch (lbl_80584720.field_0x04) {
    case 0: {
        m_nextStageId = 100;
        save->field_0x0.field_0x30.field_0x0 = 0;
        save->field_0x0.field_0x30.field_0x4[0] = 5;
        m_prevStageId = -1;
        UnkObject_800BB74C *resetSave = fn_800BB74C();
        resetSave->field_0x0.field_0x30.field_0x64 = 5;
        for (int i = 0; i < 0x14; i++) {
            lbl_8057D6A0.field_0xCC.field_0x8[i] = 0;
        }
        break;
    }
    case 1: {
        UnkObject_801E5614 *story = &save->field_0x0.field_0x30;
        m_nextStageId = GetStageId(fn_800B74B4(), story->field_0x4[story->field_0x0]);
        m_prevStageId = GetStageId(fn_800B74B4(), story->field_0x4[story->field_0x0 - 1]);
        for (int i = 0; i < 0x14; i++) {
            lbl_8057D6A0.field_0xCC.field_0x8[i] = story->field_0x74.fn_800BBDD8(i);
        }
        break;
    }
    case 2: {
        m_nextStageId = 700;
        m_prevStageId = -1;
        UnkObject_800BB74C *resetSave = fn_800BB74C();
        resetSave->field_0x0.field_0x30.field_0x64 = 5;
        for (int i = 0; i < 0x14; i++) {
            lbl_8057D6A0.field_0xCC.field_0x8[i] = 1;
        }
        break;
    }
    }
}

/* Matching workaround: #pragma auto_inline on/reset around Impl::~Impl() keeps
 * boost::checked_delete<Impl> out of line under -inline noauto (without it,
 * scoped_ptr<Impl>::~scoped_ptr expands checked_delete<Impl> inline). Revisit if a cleaner
 * inline trigger is found. */
#pragma auto_inline on
Phase::Impl::~Impl() {
    fn_802E5958(Sonicteam::System::Singleton<
                UnkManager_80117514,
                Sonicteam::System::CreateStatic<UnkManager_80117514> >::Instance());
}
#pragma auto_inline reset

bool Phase::Impl::UnkSlot1() {
    switch (m_state) {
    case 0:
        QueueTransitionEvents();
        m_state = 1;
        return true;
    case 1:
        return UpdatePreEvents();
    case 2:
        return UpdateRouteDisplay();
    case 3:
        return UpdatePlaying();
    case 4:
        return UpdatePostEvents();
    case 5:
        UpdateStaffroll();
        return true;
    case 6:
        return UpdateSave();
    default:
        return false;
    }
}

void Phase::Impl::QueueTransitionEvents() {
    fn_8025D38C(
        Sonicteam::System::Singleton<
            UnkManager_801D3140, Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance(),
        0);
    fn_8025D504(
        Sonicteam::System::Singleton<
            UnkManager_801D3140, Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance(),
        fn_80176C04(fn_800B74B4(), m_prevStageId), fn_80176C04(fn_800B74B4(), m_nextStageId));
}

bool Phase::Impl::UpdatePreEvents() {
    if (m_stage.get() == 0) {
        UnkEntry_801D3140 entry;
        if (fn_8025D41C(Sonicteam::System::Singleton<
                            UnkManager_801D3140,
                            Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance(),
                        &entry, 0, false) &&
            static_cast<s32>(entry.field_0x4) != m_nextStageId) {
            if (static_cast<s32>(entry.field_0x4) > 0) {
                m_stage = boost::shared_ptr<StageBase::Base>(
                    new StageManager(static_cast<s32>(entry.field_0x4), true));
            } else {
                char path[0x20];
                std::sprintf(path, "E%04d.sfd", entry.field_0x0);
                m_stage = boost::shared_ptr<StageBase::Base>(new StageMovie(path));
                fn_8025D41C(Sonicteam::System::Singleton<
                                UnkManager_801D3140,
                                Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance(),
                            &entry, 0, true);
            }
        } else {
            m_stage = boost::shared_ptr<StageBase::Base>(new StageRouteDisplay(m_nextStageId));
            m_state = 2;
        }
    } else {
        switch (m_stage->UnkSlot1()) {
        case 1:
            break;
        case 9:
            return false;
        default:
            m_stage.reset();
            break;
        }
    }
    return true;
}

bool Phase::Impl::UpdateRouteDisplay() {
    if (m_stage.get() == 0) {
        fn_800CBBFC(&lbl_8057D6A0.field_0x148, 1, 3);
        m_stage = boost::shared_ptr<StageBase::Base>(new StageManager(m_nextStageId, false));
        m_state = 3;
    } else if (m_stage->UnkSlot1() != 1) {
        m_stage.reset();
    }
    return true;
}

bool Phase::Impl::UpdatePlaying() {
    int status = m_stage->UnkSlot1();
    switch (status) {
    case 1:
        return true;
    case 2:
    case 7:
        break;
    case 3:
    case 4:
    case 5:
    case 6:
        m_state = 4;
        return AdvanceStage(status);
    case 9:
        return false;
    }
    return false;
}

void Phase::Impl::UnkSlot2() {
    m_stage->UnkSlot2();
}

bool Phase::Impl::AdvanceStage(int status) {
    UnkObject_800BB74C *save = fn_800BB74C();
    dynamic_cast<StageManager *>(m_stage.get());
    s32 curIdx = lbl_8057D6A0.field_0xA8.field_0x4;
    const UnkRecord_80176C3C *rec = GetStageRecord(fn_800B74B4(), curIdx);
    if ((rec->field_0x8 & 1) != 0) {
        status = 6;
    }
    s32 nextIdx;
    switch (status) {
    case 3:
        nextIdx = rec->field_0x1C[0][0];
        break;
    case 4:
        nextIdx = rec->field_0x1C[1][0];
        break;
    case 5:
        nextIdx = rec->field_0x1C[2][0];
        break;
    case 6:
        if (lbl_80584720.field_0x04 != 2) {
            int sub;
            switch (save->field_0x0.field_0x30.field_0x68) {
            case 3:
                sub = 0;
                break;
            case 4:
                sub = 1;
                break;
            case 5:
                sub = 2;
                break;
            default:
                sub = 1;
                break;
            }
            nextIdx = rec->field_0x1C[sub][0];
        } else {
            nextIdx = rec->field_0x1C[2][0];
        }
        break;
    }
    m_stage.reset();
    m_prevStageId = m_nextStageId;
    if (nextIdx == -2) {
        m_nextStageId = -1;
    } else {
        m_nextStageId = GetStageId(fn_800B74B4(), nextIdx);
    }
    return true;
}

bool Phase::Impl::UpdatePostEvents() {
    if (m_stage.get() == 0) {
        if (m_skipNextFlag) {
            fn_8025D38C(Sonicteam::System::Singleton<
                            UnkManager_801D3140,
                            Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance(),
                        1);
        }
        UnkEntry_801D3140 entry;
        if (fn_8025D41C(Sonicteam::System::Singleton<
                            UnkManager_801D3140,
                            Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance(),
                        &entry, 1, false)) {
            fn_8025D38C(Sonicteam::System::Singleton<
                            UnkManager_801D3140,
                            Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance(),
                        0);
            if (static_cast<s32>(entry.field_0x4) > 0) {
                m_stage = boost::shared_ptr<StageBase::Base>(
                    new StageManager(static_cast<s32>(entry.field_0x4), true));
            } else {
                char path[0x20];
                std::sprintf(path, "E%04d.sfd", entry.field_0x0);
                m_stage = boost::shared_ptr<StageBase::Base>(new StageMovie(path));
                fn_8025D41C(Sonicteam::System::Singleton<
                                UnkManager_801D3140,
                                Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance(),
                            &entry, 0, true);
                if (static_cast<s32>(entry.field_0x0) == 0x2009) {
                    m_skipNextFlag = true;
                }
            }
        } else {
            m_stage.reset();
            if (m_nextStageId < 0) {
                int firstTime;
                int kind = SelectStaffroll(&firstTime);
                m_stage = boost::shared_ptr<StageBase::Base>(new StageStaffroll(kind, firstTime));
                m_state = 5;
            } else {
                m_state = 0;
            }
        }
    } else {
        switch (m_stage->UnkSlot1()) {
        case 1:
            break;
        case 9:
            return false;
        default:
            m_stage.reset();
            break;
        }
    }
    return true;
}

bool Phase::Impl::StartSave() {
    bool started = false;
    UnkObject_800BB74C *save = fn_800BB74C();
    if (save != 0) {
        if (lbl_80584720.field_0x04 != 2) {
            int routeId = fn_801E5040(fn_800BB74C());
            if (routeId < 0) {
                routeId = 0;
            }
            save->field_0x0.field_0x30.field_0x16A0.fn_801E5798(routeId);
            save->field_0x0.field_0x30.field_0x0 = 0;
            s8 routeStages[8];
            fn_801E515C(fn_800BB74C(), routeStages, routeId);
            save->field_0x0.field_0x30.field_0x16E0.fn_801E5828(routeStages[6]);
        } else {
            save->field_0x0.field_0x30.field_0x16E0.fn_801E5828(10);
        }
        if (UnkFlags_802D2384<16>::Count(&save->field_0x0.field_0x30.field_0x16E0) >= 10) {
            save->field_0x0.field_0x30.field_0x1698 = 1;
        }
        started = true;
        m_saveMsg =
            boost::shared_ptr<UnkMessageData_80049E1C>(new UnkMessageData_80049E1C("Save", true));
        fn_802E597C(Sonicteam::System::Singleton<
                        UnkManager_80117514,
                        Sonicteam::System::CreateStatic<UnkManager_80117514> >::Instance(),
                    boost::weak_ptr<UnkMessageData_80049E1C>(m_saveMsg));
        m_saveTask = new UnkSaveTask_802E3DBC(fn_80046178()->m_levels[16], 2);
    }
    return started;
}

void Phase::Impl::UpdateStaffroll() {
    if (m_stage->UnkSlot1() == 8) {
        StartSave();
        m_state = 6;
    }
}

bool Phase::Impl::UpdateSave() {
    if (m_saveTask != 0) {
        if (fn_802B8DF0(m_saveTask)) {
            m_saveTask->m_flags |= 1;
            m_saveTask = 0;
        }
    } else if (fn_802E5810(Sonicteam::System::Singleton<
                           UnkManager_80117514,
                           Sonicteam::System::CreateStatic<UnkManager_80117514> >::Instance())) {
        return false;
    }
    return true;
}

int Phase::Impl::SelectStaffroll(int *outFirstTime) {
    if (lbl_80584720.field_0x04 != 2) {
        UnkObject_800BB74C *save = fn_800BB74C();
        int routeId = fn_801E5040(save);
        s8 routeStages[8];
        fn_801E515C(save, routeStages, routeId);
        s32 ending = routeStages[6];
        *outFirstTime =
            (save->field_0x0.field_0x30.field_0x16E0.fn_801E5828(ending).field_0x0 == 0);
        switch (ending) {
        case 0:
        case 1:
        case 2:
        case 3:
            return 0;
        case 4:
        case 5:
            return 3;
        case 6:
        case 7:
            return 2;
        case 8:
        case 9:
            return 1;
        default:
            return 0;
        }
    }
    return 4;
}

Phase::Phase() : m_impl(new Impl()) {}

Phase::~Phase() {}

bool Phase::UnkSlot1() {
    return m_impl->UnkSlot1();
}

void Phase::UnkSlot2() {
    m_impl->UnkSlot2();
}

} // namespace PlayStory
} // namespace StageSequence
