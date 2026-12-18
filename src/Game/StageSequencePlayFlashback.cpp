/* StageSequence::PlayFlashback::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageSequencePlayFlashback.h"
#include "Game/Singleton.h"
#include "Game/StageManager.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_801D3140.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_803560C8.h"
#include "boost/shared_ptr.hpp"
#include "Game/StageMovie.h"
#include <dolphin/types.h>
#include <cstdio>
#include "layout_check.h"

static inline const UnkRecord_80176C3C &GetStageRecord(UnkObject_800B74B4 * /* object */,
                                                       s32 index) {
    return lbl_804C4A18[index];
}

namespace StageSequence {
namespace PlayFlashback {

struct Phase::Impl {
    Impl();
    ~Impl();
    bool UnkSlot1();
    void UnkSlot2();
    bool BuildQueue();

    /* 0x00 */ boost::shared_ptr<StageBase::Base> m_stage; /* name inferred */
    /* 0x08 */ u8 field_0x08[0x8C - 0x08];
    /* 0x8C */ bool m_isCancelling; /* name inferred */
};
CHECK_SIZEOF(StageSequence::PlayFlashback::Phase::Impl, 0x90);

Phase::Impl::Impl() : m_isCancelling(false) {
    lbl_8057D6A0.field_0xCC.field_0x5A = 1;
    BuildQueue();
}

/* Matching workaround: #pragma auto_inline on/reset around Impl::~Impl() keeps
 * boost::checked_delete<Impl> out of line under -inline noauto (without it,
 * scoped_ptr<Impl>::~scoped_ptr expands checked_delete<Impl> inline). Revisit if a cleaner
 * inline trigger is found. */
#pragma auto_inline on
Phase::Impl::~Impl() {
    lbl_8057D6A0.field_0xCC.field_0x5A = 0;
}
#pragma auto_inline reset

bool Phase::Impl::UnkSlot1() {
    if (m_stage.get() != 0 && m_stage->UnkSlot1() == 1) {
        if (fn_80044E10() == 0 && !m_isCancelling && fn_80356260(2, 4)) {
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE004, 0, 0);
            m_stage->UnkSlot2();
            m_isCancelling = true;
        }
        return true;
    }

    if (!m_isCancelling) {
        m_stage.reset();
        FlashbackEntry *entry = lbl_80584720.m_flashbackQueue.Front();
        if (entry != 0) {
            if (entry->stageId == 0) {
                char filename[32];
                sprintf(filename, "E%04d.sfd", entry->eventId);
                m_stage = boost::shared_ptr<StageBase::Base>(new StageMovie(filename));
                lbl_80584720.m_flashbackQueue.Pop();
            } else {
                fn_800CBBFC(&lbl_8057D6A0.field_0x148.field_0x0, 0, 3);
                m_stage =
                    boost::shared_ptr<StageBase::Base>(new StageManager(entry->stageId, false));
            }
            return true;
        }
    }
    return false;
}

void Phase::Impl::UnkSlot2() {
    m_stage->UnkSlot2();
}

bool Phase::Impl::BuildQueue() {
    s32 branch = 0;
    s32 routePos = 1;
    s8 routeStages[8];
    s32 routeId = lbl_80584720.field_0x228;
    fn_801E515C(fn_800BB74C(), routeStages, routeId);
    lbl_80584720.m_flashbackQueue.Clear();

    s32 prevStage = -1;
    s32 curStage = 5;

    while (prevStage != -2) {
        fn_8025D6FC(Sonicteam::System::Singleton<
                    UnkManager_801D3140,
                    Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance());
        s32 savedBranch = fn_800BB74C()->field_0x0.field_0x30.field_0x68;
        fn_800BB74C()->field_0x0.field_0x30.field_0x68 = branch;
        fn_8025D504(Sonicteam::System::Singleton<
                        UnkManager_801D3140,
                        Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance(),
                    prevStage, curStage);
        fn_800BB74C()->field_0x0.field_0x30.field_0x68 = savedBranch;

        UnkEntry_801D3140 ev;
        while (fn_8025D41C(Sonicteam::System::Singleton<
                               UnkManager_801D3140,
                               Sonicteam::System::CreateStatic<UnkManager_801D3140> >::Instance(),
                           &ev, 2, true)) {
            FlashbackEntry item;
            item.eventId = ev.movie.eventId;
            item.stageId = ev.movie.stageId;
            lbl_80584720.m_flashbackQueue.Push(item);
        }

        prevStage = curStage;
        if (routePos >= 7) {
            break;
        }
        s32 nextStage = fn_801E5140(routePos, routeStages[routePos]);
        if (nextStage == -2) {
            break;
        }

        const UnkRecord_80176C3C &rec = GetStageRecord(fn_800B74B4(), curStage);
        bool matched = false;
        if (branch != 0) {
            switch (branch) {
            case 3:
                curStage = rec.field_0x1C[0][0];
                break;
            case 4:
                curStage = rec.field_0x1C[1][0];
                break;
            case 5:
                curStage = rec.field_0x1C[2][0];
                break;
            }
            branch = 0;
            routePos++;
        } else {
            if (nextStage == 39) {
                if (routeStages[6] == 4) {
                    branch = 3;
                } else if (routeStages[6] == 5) {
                    branch = 5;
                }
                curStage = nextStage;
                matched = true;
                routePos++;
            } else {
                for (int i = 0; i < 3; ++i) {
                    if (rec.field_0x1C[i][1] != -1 && rec.field_0x1C[i][0] == nextStage) {
                        curStage = nextStage;
                        matched = true;
                        routePos++;
                    }
                }
            }
            if (!matched) {
                curStage = rec.field_0x1C[0][0];
                const UnkRecord_80176C3C &bossRec = GetStageRecord(fn_800B74B4(), curStage);
                for (int i = 0; i < 3; ++i) {
                    if (bossRec.field_0x1C[i][0] == nextStage) {
                        switch (i) {
                        case 0:
                            branch = 3;
                            break;
                        case 1:
                            branch = 4;
                            break;
                        case 2:
                            branch = 5;
                            break;
                        }
                    }
                }
            }
        }
    }

    return true;
}

Phase::Phase() : m_impl(new Impl()) {}

Phase::~Phase() {}

bool Phase::UnkSlot1() {
    return m_impl->UnkSlot1();
}

void Phase::UnkSlot2() {
    m_impl->UnkSlot2();
}

} // namespace PlayFlashback
} // namespace StageSequence
