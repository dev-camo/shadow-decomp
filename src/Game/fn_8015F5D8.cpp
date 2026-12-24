/* Debug cross helper and item-command sender between GadgetCrash3D and GadgetModelInfo
 * (placeholder file name). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetCharInfo.h"
/* Nothing here uses LightColli.h. The file's .sbss is the instance pointer of its manager class
 * (USA (GUPE8P) 0x805EF208), so the original file includes the class (see Game/Singleton.h). */
#include "Game/LightColli.h"
#include "Game/PlayerCommands.h"
#include "Game/UnkWorldProbe_80021FE4.h"

using Sonicteam::System::Geometry::Line;

int fn_8015F6EC(boost::shared_ptr<CharInfo> target, int arg0, int arg1, int arg2) {
    target->fn_801DC980(new Player::GetItemCommand(arg0, arg1, arg2, 4));
    return 1;
}

void fn_8015F5D8(const Vector3 *center, float halfLength) {
    Vector3 start;
    Vector3 end;

    start = end = *center;
    start.x -= halfLength;
    end.x += halfLength;
    fn_802E0B58(Line(start, end), lbl_805F06D8);

    start = end = *center;
    start.y -= halfLength;
    end.y += halfLength;
    fn_802E0B58(Line(start, end), lbl_805F06D8);

    start = end = *center;
    start.z -= halfLength;
    end.z += halfLength;
    fn_802E0B58(Line(start, end), lbl_805F06D8);
}
