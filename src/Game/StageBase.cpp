/* StageBase::Base (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageManager.h"

namespace StageBase {

Base::Base(int kind) : m_kind(kind) {}

Base::~Base() {}

int Base::UnkSlot1() {
    return 0;
}

void Base::UnkSlot2() {}

} // namespace StageBase
