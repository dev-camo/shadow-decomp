/* AdvReal::AdvBase (class name from RTTI), the base class of the advertise-mode phases. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Advertise/AdvBase.h"

namespace AdvReal {

AdvBase::AdvBase() {}

AdvBase::~AdvBase() {}

bool AdvBase::Update() {
    return true;
}

bool AdvBase::Draw() {
    return true;
}

} // namespace AdvReal
