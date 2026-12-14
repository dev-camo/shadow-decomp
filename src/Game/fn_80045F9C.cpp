/* Sonicteam::System::IHeap's out-of-line member and the alignment helper the heaps use. The
 * original file name is unknown. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Heap.h"

std::uintptr_t AlignUp(std::uintptr_t value, std::uintptr_t alignment) {
    value += alignment - 1;
    return value & ~(alignment - 1);
}

namespace Sonicteam {
namespace System {

void IHeap::Unknown3() {}

} // namespace System
} // namespace Sonicteam
