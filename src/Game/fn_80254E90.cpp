/* Game/fn_80254E90.cpp (named after its first function; the original file name is unknown): the
 * four callbacks of the "Sky" stage's record (UnkObject_800B74B4::s_records). It is a file of its
 * own, like Game/fn_8031E960.cpp: in the PS2 release (SLUS-21261) RailSwitch's file stands between
 * the plane's functions (from 0x515D80) and these (0x518620 to 0x5186A0), and the callbacks call
 * Game/EscapePlane.cpp's fn_80255000 and fn_8025502C, which the compiler would expand within one
 * file. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/fn_80254E90.h"
#include "Game/EscapePlane.h"

namespace EscapePlane {

bool OnStageInitialize() {
    fn_80255074();
    return true;
}

bool OnStageResume() {
    fn_80255000();
    return true;
}

bool OnStageStartOver() {
    fn_80254FB4();
    return true;
}

bool OnStageFinish() {
    fn_8025502C();
    return true;
}

} // namespace EscapePlane
