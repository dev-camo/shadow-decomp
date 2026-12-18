/* StageSequence::Play2POnce::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageSequencePlay2POnce.h"
#include "Game/StageManager.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace StageSequence {
namespace Play2POnce {

struct Phase::Impl {
    Impl();
    ~Impl();
    bool UnkSlot1();
    void UnkSlot2();

    /* 0x0 */ boost::shared_ptr<StageBase::Base> m_stage; /* name inferred */
};
CHECK_SIZEOF(StageSequence::Play2POnce::Phase::Impl, 0x8);

Phase::Impl::Impl() {
    m_stage = boost::shared_ptr<StageBase::Base>(new StageManager(lbl_80584720.field_0x0C, false));
    fn_800CBBFC(&lbl_8057D6A0.field_0x148.field_0x0, 1, 3);
    lbl_8057D6A0.field_0xCC.field_0x60 = 1;
    lbl_8057D6A0.field_0xCC.field_0x64 = 0;
    lbl_8057D6A0.field_0xCC.field_0x6C = 0;
    lbl_8057D6A0.field_0xCC.field_0x68 = 0;
    lbl_8057D6A0.field_0x144 = -2;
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
    case 3:
    case 4:
    case 5:
    case 6:
        m_stage.reset();
        m_stage =
            boost::shared_ptr<StageBase::Base>(new StageManager(lbl_80584720.field_0x0C, false));
        lbl_8057D6A0.field_0xCC.field_0x60 = 1;
        lbl_8057D6A0.field_0xCC.field_0x64 = 0;
        lbl_8057D6A0.field_0xCC.field_0x6C = 0;
        lbl_8057D6A0.field_0xCC.field_0x68 = 0;
        lbl_8057D6A0.field_0x144 = -2;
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

Phase::Phase() : m_impl(new Impl()) {}

Phase::~Phase() {}

bool Phase::UnkSlot1() {
    return m_impl->UnkSlot1();
}

void Phase::UnkSlot2() {
    m_impl->UnkSlot2();
}

} // namespace Play2POnce
} // namespace StageSequence
