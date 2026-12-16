/* AdvReal::AdvBase (class name from RTTI), the base class of the advertise-mode phases. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/AdvBase.h"

namespace AdvReal {

AdvBase::AdvBase() {}

AdvBase::~AdvBase() {}

bool AdvBase::UnkSlot1() {
    return true;
}

bool AdvBase::UnkSlot2() {
    return true;
}

} // namespace AdvReal
