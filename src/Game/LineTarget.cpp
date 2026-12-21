#include "Game/LineTarget.h"
#include "Game/TargetManageTask.h"

using Sonicteam::System::Geometry::Line;

/* Definitions are in reverse address order for MWCC's -inline deferred emission. */

LineTarget::LineTarget(const boost::weak_ptr<CharInfo> &info, int flags) : Target(info, flags) {}

LineTarget::~LineTarget() {}

extern "C" void fn_801E2C9C(LineTarget *object, const Line &segment) {
    object->m_segment = segment;
}

/* Computes the point on m_segment closest to point, stores it in m_position, and returns it
 * (requires non-null point). */
Fn8040Vector3 LineTarget::fn_801E73EC(const Fn8040Vector3 *point) {
    m_position = fn_8040FC3C(&m_segment, point);
    return m_position;
}

/* Custom shared_ptr deleter for LineTarget (USA 0x801E2C0C): deletes target and notifies the
 * target manager. */
extern "C" void fn_801E2C0C(LineTarget *target) {
    delete target;
    fn_801E7A20(UnkTargetManagerSingleton_80060058::Instance());
}

extern "C" boost::shared_ptr<LineTarget> fn_801E29D8(boost::weak_ptr<CharInfo> info, int arg1) {
    boost::shared_ptr<LineTarget> target(new LineTarget(info, arg1), fn_801E2C0C);
    fn_801E7AF4(UnkTargetManagerSingleton_80060058::Instance(), target);
    return target;
}
