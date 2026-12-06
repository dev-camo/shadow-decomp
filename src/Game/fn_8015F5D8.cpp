/* Debug cross helper and item-command sender between GadgetCrash3D and GadgetModelInfo
 * (placeholder file name). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetCharInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/UnkWorldProbe_80021FE4.h"

int fn_8015F6EC(boost::shared_ptr<CharInfo> target, int arg0, int arg1, int arg2) {
    target->fn_801DC980(new Player::GetItemCommand(arg0, arg1, arg2, 4));
    return 1;
}

void fn_8015F5D8(const Fn8040Vector3 *center, float halfLength) {
    Fn8040Vector3 start;
    Fn8040Vector3 end;

    start = end = *center;
    start.x -= halfLength;
    end.x += halfLength;
    fn_802E0B58(UnkSegment_80020A20(start, end), lbl_805F06D8);

    start = end = *center;
    start.y -= halfLength;
    end.y += halfLength;
    fn_802E0B58(UnkSegment_80020A20(start, end), lbl_805F06D8);

    start = end = *center;
    start.z -= halfLength;
    end.z += halfLength;
    fn_802E0B58(UnkSegment_80020A20(start, end), lbl_805F06D8);
}
