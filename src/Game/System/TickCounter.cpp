/* TickCounter (name inferred, and the file name after it). In the North American Xbox release the
 * functions of Vector2 lie between GetTick (0x3109C0) and those of Heap (from 0x311090 on), so the
 * two classes have files of their own. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include <dolphin/os.h>
#include "Game/System/TickCounter.h"

TickCounter::TickCounter() {}

TickCounter::~TickCounter() {}

TickCount TickCounter::GetTick() {
    return TickCount(OSGetTick());
}
