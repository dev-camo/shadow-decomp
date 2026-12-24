/* The file name and boundary are inferred. In the Xbox builds a float set to 1/60 lies
 * between the name pointers for "TOneFileAsync" and "TPerfomance". The latter is followed
 * by the same position and size as below. In all three GameCube releases the frame time
 * starts at the next eight-byte boundary after the task manager's busy flag. */
#include "Game/TPerfomance.h"
#include "Game/DebugDisp.h"
#include "Game/UnkScreen_80272E94.h"

float g_unclampedFrameTime;

UnkTiming_80573B78 lbl_80573B78[2];

/* The release builds initialize these display settings but never read them.
 * Their names are inferred from their types and initial values. */
static UnkPoint_80272EDC<int> s_position = UnkPoint_80272EDC<int>(0x16E, 0);
static UnkSize_80272EDC<int> s_size = UnkSize_80272EDC<int>(0x10C, 0x30);
static UnkDebugColor_802E0E84 s_colors[2] = {
    UnkDebugColor_802E0E84(0xFF, 0xFF, 0x00),
    UnkDebugColor_802E0E84(0xFF, 0x00, 0xFF),
};
