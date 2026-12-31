/* StageSequence::StageSequenceBase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/StageSequenceBase.h"

namespace StageSequence {

StageSequenceBase::StageSequenceBase() {}

StageSequenceBase::~StageSequenceBase() {}

bool StageSequenceBase::Update() {
    return false;
}

void StageSequenceBase::RequestExit() {}

} // namespace StageSequence
