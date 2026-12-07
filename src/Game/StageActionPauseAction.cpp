/* StageAction::PauseAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageAction.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkSoundManager_80053164.h"

namespace StageAction {

PauseAction::PauseAction() {
    fn_80203970(&lbl_8057D6A0.field_0xA8, true);
    fn_801D4FBC(fn_80053164(), 1);
}

PauseAction::~PauseAction() {
    fn_801D4EA0(fn_80053164());
}

void PauseAction::fn_8017458C() {}

} // namespace StageAction
