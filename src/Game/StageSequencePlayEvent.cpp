/* StageSequence::PlayEvent::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageSequencePlayEvent.h"
#include "Game/StageManager.h"
#include "Game/StageSequenceManager.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace StageSequence {
namespace PlayEvent {

struct Phase::Impl {
    Impl();
    ~Impl();
    bool UnkSlot1();
    void UnkSlot2();

    /* 0x0 */ boost::shared_ptr<StageBase::Base> m_stage; /* name inferred */
};
CHECK_SIZEOF(StageSequence::PlayEvent::Phase::Impl, 0x8);

Phase::Impl::Impl()
    : m_stage(
          boost::shared_ptr<StageBase::Base>(new StageManager(lbl_80584720.field_0x08, false))) {}

Phase::Impl::~Impl() {}

bool Phase::Impl::UnkSlot1() {
    if (m_stage->UnkSlot1() == 1) {
        return true;
    } else {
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

} // namespace PlayEvent
} // namespace StageSequence
