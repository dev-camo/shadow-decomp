/* Boss::Diablon::Behavior::BehaviorBase (class name from RTTI). File name, method names, and
 * member names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Boss/Diablon/DiablonBehaviorBase.h"

namespace Boss {
namespace Diablon {
namespace Behavior {

BehaviorBase::BehaviorBase(const boost::shared_ptr<Diablon> &diablon, const char *name, s32 id)
    : m_diablon(diablon), m_name(name), m_id(id) {}

BehaviorBase::~BehaviorBase() {}

} // namespace Behavior
} // namespace Diablon
} // namespace Boss
