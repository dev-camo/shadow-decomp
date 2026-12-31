/* Boss::Diablon::Desire::DiablonDesireBase (class name from RTTI). File name, method names, and
 * member names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Boss/Diablon/DiablonDesireBase.h"

namespace Boss {
namespace Diablon {
namespace Desire {

DiablonDesireBase::DiablonDesireBase(const boost::shared_ptr<Diablon> &diablon, const char *name,
                                     s32 id)
    : Boss::Desire::DesireBase(name, id), m_diablon(diablon) {}

DiablonDesireBase::~DiablonDesireBase() {}

void DiablonDesireBase::OnSelect() {}

} // namespace Desire
} // namespace Diablon
} // namespace Boss
