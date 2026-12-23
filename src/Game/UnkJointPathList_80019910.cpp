/* The search for a path with given flags among the paths that join one end of a path (USA (GUPE8P)
 * 0x8001C5D8-0x8001C6B0). The file name is a placeholder after the class. The function has a file
 * of its own: the PS2 release (SLUS-21261) links the files in another order and has it at 0x457660,
 * in front of TGiPause.cpp's functions, while the path files are at 0x2A4420-0x2AE224 and its only
 * caller is at 0x3ADA30. */
#include "Game/PathCtrl.h"

using namespace SonicteamUSA::System;

JointPathData *UnkJointPathList_80019910::fn_8001C5D8(u32 mask, bool flag) {
    /* Used when no path has a flag of mask: the last joint whose path has flag 4, else the first
     * joint of the side. */
    JointPathData *fallback = 0;
    for (std::list<JointPathData>::iterator it = begin(); it != end(); it++) {
        /* The exclusive or is the original's (USA 0x8001C618; 0x47294 in the North American Xbox
         * release). */
        if (!(flag ^ it->field_0x15)) {
            if (it->fn_80019320() & mask) {
                return &*it;
            }
            if (it->fn_80019320() & 4) {
                fallback = &*it;
            } else if (fallback == 0) {
                fallback = &*it;
            }
        }
    }
    return fallback;
}
