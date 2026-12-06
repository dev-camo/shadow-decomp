/* Boss::Desire::DesireBase (class name from RTTI). File name, method names, and member names are
 * inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/DiablonDesireBase.h"

namespace Boss {
namespace Desire {

DesireBase::DesireBase(const char *name, s32 id)
    : field_0x4(), m_name(name), m_id(id), m_value(0.0f) {}

DesireBase::~DesireBase() {}

void DesireBase::OnSelect() {}

} // namespace Desire
} // namespace Boss
