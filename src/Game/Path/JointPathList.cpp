/* The search for a path with given flags among the paths that join one end of a path (USA (GUPE8P)
 * 0x8001C5D8-0x8001C6B0). The file name is inferred from the class. The function has a file of its
 * own: the PS2 release (SLUS-21261) links the files in another order and has it at 0x457660, in
 * front of TGiPause.cpp's functions, while the path files are at 0x2A4420-0x2AE224 and its only
 * caller is at 0x3ADA30. */
#include "Game/Path/PathCtrl.h"

using namespace SonicteamUSA::System;

JointPathData *JointPathList::SelectJoint(u32 mask, bool reversed) {
    /* Used when no path has a flag of mask: the last joint whose path is preferred, else the first
     * one. */
    JointPathData *fallback = 0;
    std::list<JointPathData>::iterator it;
    for (it = begin(); it != end(); it++) {
        /* The exclusive or is the original's (USA 0x8001C618; 0x47294 in the North American Xbox
         * release). */
        if (!(reversed ^ it->reversed)) {
            if (it->GetFlags() & mask) {
                return &*it;
            }
            if (it->GetFlags() & PATH_FLAG_PRIORITY) {
                fallback = &*it;
            } else if (!fallback) {
                fallback = &*it;
            }
        }
    }
    return fallback;
}
