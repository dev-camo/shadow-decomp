/* StageBase::Base (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/StageManager.h"

namespace StageBase {

Base::Base(Kind::Id kind) : m_kind(kind) {}

Base::~Base() {}

EndMode::Id Base::Update() {
    return EndMode::None;
}

void Base::RequestExit() {}

} // namespace StageBase
