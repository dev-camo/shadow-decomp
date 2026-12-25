/* Game/fn_8031E960.cpp (named after its first function; the original file name is unknown): the
 * four callbacks of the "Highway" stage's record (UnkObject_800B74B4::s_records). It is a file of
 * its own: in the PS2 release (SLUS-21261) BKTankController's file stands between these functions
 * (0x623E60 to 0x623EE0) and the tank's (from 0x625880), and the callbacks call Game/BKTank.cpp's
 * fn_8031EBA0 and fn_8031EBA4, which the compiler would expand within one file. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/fn_8031E960.h"
#include "Game/BKTank.h"

namespace BKTank {

bool OnStageInitialize() {
    fn_8031EBEC();
    return true;
}

bool OnStageResume() {
    fn_8031EBA0();
    return true;
}

bool OnStageStartOver() {
    fn_8031EB54();
    return true;
}

bool OnStageFinish() {
    fn_8031EBA4();
    return true;
}

} // namespace BKTank
