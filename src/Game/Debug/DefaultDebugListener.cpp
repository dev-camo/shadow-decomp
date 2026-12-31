/* Sonicteam::System::Diagnostics::DefaultDebugListener (class name from RTTI; file name inferred
 * from the class). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Debug/DefaultDebugListener.h"

#include <cstdio>

namespace Sonicteam {
namespace System {
namespace Diagnostics {

void DefaultDebugListener::UnkSlot1(const char *message) {
    puts(message);
}

void DefaultDebugListener::UnkSlot2(const char *message) {
    puts(message);
}

void DefaultDebugListener::UnkSlot3(const char *message) {
    puts(message);
}

} // namespace Diagnostics
} // namespace System
} // namespace Sonicteam
