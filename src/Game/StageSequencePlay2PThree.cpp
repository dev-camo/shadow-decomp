/* StageSequence::Play2PThree::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageSequencePlay2PThree.h"
#include "Game/StageManager.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_8040_random.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace StageSequence {
namespace Play2PThree {

struct Phase::Impl {
    Impl();
    ~Impl();
    bool UnkSlot1();
    void UnkSlot2();
    void StartSet();

    /* 0x00 */ boost::shared_ptr<StageBase::Base> m_stage; /* name inferred */
    /* 0x08 */ s32 m_round;                                /* name inferred */
    /* 0x0C */ s32 m_stageOrder[3];                        /* name inferred */
    /* 0x18 */ bool m_isFirstSet;                          /* name inferred */
};
CHECK_SIZEOF(StageSequence::Play2PThree::Phase::Impl, 0x1C);

Phase::Impl::Impl() {
    m_isFirstSet = true;
    StartSet();
}

/* Matching workaround: #pragma auto_inline on/reset around Impl::~Impl() keeps
 * boost::checked_delete<Impl> out of line under -inline noauto (without it,
 * scoped_ptr<Impl>::~scoped_ptr expands checked_delete<Impl> inline). Revisit if a cleaner
 * inline trigger is found. */
#pragma auto_inline on
Phase::Impl::~Impl() {}
#pragma auto_inline reset

bool Phase::Impl::UnkSlot1() {
    switch (m_stage->UnkSlot1()) {
    case 2:
        return false;
    case 6:
        StartSet();
        return true;
    case 3:
    case 4:
    case 5:
        if (m_round < 3) {
            m_stage.reset();
            m_stage = boost::shared_ptr<StageBase::Base>(
                new StageManager(lbl_80584720.field_0x10[m_stageOrder[m_round]], false));
            fn_800CBBFC(&lbl_8057D6A0.field_0x148.field_0x0, 1, 3);
            m_round++;
        } else {
            StartSet();
        }
        return true;
    case 1:
        return true;
    default:
        return false;
    }
}

void Phase::Impl::UnkSlot2() {
    m_stage->UnkSlot2();
}

/* Shuffles the three 2P stages into m_stageOrder (excluding the previous set's last stage from
 * slot 0 when !m_isFirstSet) and starts round 0. Preserves the original unchecked upper edge:
 * fn_8040EE90() can round to 1.0f, in which case pick equals the eligible count and the scan
 * exits with chosen == 3, writing past available[3] (and reading past field_0x10[3] for i == 0). */
void Phase::Impl::StartSet() {
    bool available[3];
    for (int i = 0; i < 3; ++i) {
        available[i] = true;
    }

    for (int i = 0; i < 3; ++i) {
        int pick;
        int chosen;
        int count;
        if (i == 0 && !m_isFirstSet) {
            pick = static_cast<int>(2.0f * fn_8040EE90());
            chosen = 0;
            count = 0;
            for (; chosen < 3; ++chosen) {
                if (available[chosen] &&
                    chosen != m_stageOrder[lbl_8057D6A0.field_0xCC.field_0x64 - 1]) {
                    if (count == pick) {
                        break;
                    }
                    ++count;
                }
            }
        } else {
            pick = static_cast<int>(static_cast<float>(3 - i) * fn_8040EE90());
            chosen = 0;
            count = 0;
            for (; chosen < 3; ++chosen) {
                if (available[chosen]) {
                    if (count == pick) {
                        break;
                    }
                    ++count;
                }
            }
        }
        m_stageOrder[i] = chosen;
        available[chosen] = false;
    }

    m_stage.reset();
    m_stage = boost::shared_ptr<StageBase::Base>(
        new StageManager(lbl_80584720.field_0x10[m_stageOrder[0]], false));
    fn_800CBBFC(&lbl_8057D6A0.field_0x148.field_0x0, 1, 3);
    m_round = 1;
    lbl_8057D6A0.field_0xCC.field_0x60 = 3;
    lbl_8057D6A0.field_0xCC.field_0x64 = 0;
    lbl_8057D6A0.field_0xCC.field_0x6C = 0;
    lbl_8057D6A0.field_0xCC.field_0x68 = 0;
    lbl_8057D6A0.field_0x144 = -2;
    m_isFirstSet = false;
}

Phase::Phase() : m_impl(new Impl()) {}

Phase::~Phase() {}

bool Phase::UnkSlot1() {
    return m_impl->UnkSlot1();
}

void Phase::UnkSlot2() {
    m_impl->UnkSlot2();
}

} // namespace Play2PThree
} // namespace StageSequence
