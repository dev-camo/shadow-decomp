/* Boss::Desire::DesireBase (class name from RTTI). File name, method names, and member names are
 * inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Boss/Diablon/DiablonDesireBase.h"
#include <string>

/* Matching workaround: stands in for a function that the linker removed. The first copies of the
 * default constructor that std::string has for arrays and of its allocator's constructor stand
 * behind this file's functions (0x80329698 and 0x803296D4), but none of these has an array of
 * strings. The function may also have been in a file of its own in front of the next one, FallRoad;
 * nothing else of it would be left. Revisit if a build that keeps the function turns up. */
std::string *UnkDeadStripped_80329698() {
    return new std::string[2];
}

namespace Boss {
namespace Desire {

DesireBase::DesireBase(const char *name, s32 id)
    : m_flags(), m_name(name), m_id(id), m_value(0.0f) {}

DesireBase::~DesireBase() {}

void DesireBase::OnSelect() {}

} // namespace Desire
} // namespace Boss
