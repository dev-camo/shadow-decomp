/* A class that the game creates at start-up and never uses (USA (GUPE8P) 0x8001C4F8-0x8001C5D8).
 * The file name is a placeholder after the class. */
/* Matching workaround: nothing in this file uses the first header. The file's .sbss has the
 * instance pointer of the probe hits' pool (USA 0x805EE034) behind those of the task manager
 * (0x805EE030) and of this file's class (0x805EE02C); the compiler lays them out in the reverse of
 * the order in which the headers bring them. Revisit if the removed function below is found. */
#include "Game/UnkProbeHitPool.h"
#include "Game/PathCtrl.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "Game/UnkObject_8001C5C8.h"
#include "boost/bind.hpp"

using namespace SonicteamUSA::System;

UnkObject_8001C5C8::UnkObject_8001C5C8() : field_0x4(0), field_0x8(0) {}

/* Matching workaround: stands in for a function that the linker removed. This file has the first
 * copies of the task manager's accessor and of boost::function's make_any_pointer and
 * has_empty_target (0x8001C4F8, 0x8001C564 and 0x8001C574 in the USA release), but its constructor
 * calls none of them. boost::function uses the two when a function object is assigned to a
 * callback; the PS2 release (SLUS-21261) has the three copies here as well, and the two copies of
 * std::swap that such an assignment needs (0x2AB9B0, 0x2AB9D0). The type of the callback is unknown
 * and the one below is made up. If this file were the first of several that use the original's
 * type, it would have the copies of that type's functions as well. The paths' branch callback has
 * its assignment in an earlier file (0x800190AC-0x80019224), but a bound function that takes its
 * parameter would also leave list1<BranchCallBackParam &>::operator[] here, whose first copy is
 * in PlayerPath.cpp (0x800ACF2C). Revisit if a build that keeps the function turns up. */
UnkTaskManager_8001C4F8 *UnkDeadStripped_8001C4F8(boost::function1<void, PathCtrl *> *callback,
                                                  UnkObject_8001C5C8 *object,
                                                  void (UnkObject_8001C5C8::*method)(PathCtrl *)) {
    *callback = boost::bind(method, object, _1);
    return UnkTaskManager_8001C4F8::Instance();
}
