#include "Game/Target.h"
#include "Game/TargetManageTask.h"

/* Definitions are in reverse address order for MWCC's -inline deferred emission. */

Target::Target(int flags)
    : m_position(0.0f, 0.0f, 0.0f), field_0x14(0.0f, 0.0f, -1.0f), field_0x20(-1.0f),
      m_facingLimit(0.0f), m_info(), m_flags(flags) {
    m_flags |= 1;
    u32 f = m_flags;
    if ((f & 0x1C08) != 0) {
        f |= 0x2000;
    }
    if ((f & 0xF8000) == 0) {
        f |= 0x8000;
    }
    m_flags = f;
}

Target::Target(const boost::weak_ptr<CharInfo> &info, int flags)
    : m_position(0.0f, 0.0f, 0.0f), field_0x14(0.0f, 0.0f, -1.0f), field_0x20(-1.0f),
      m_facingLimit(0.0f), m_info(info), m_flags(flags) {
    m_flags |= 1;
    u32 f = m_flags;
    if ((f & 0x1C08) != 0) {
        f |= 0x2000;
    }
    if ((f & 0xF8000) == 0) {
        f |= 0x8000;
    }
    m_flags = f;
}

Target::~Target() {}

extern "C" Fn8040Vector3 fn_801E7410(const Target *target) {
    return target->m_position;
}

Fn8040Vector3 Target::fn_801E73EC(const Fn8040Vector3 *point) {
    return m_position;
}

extern "C" void fn_801E73B0(Target *object, const Fn8040Vector3 &vector) {
    object->field_0x14 = vector;
    object->m_flags |= 2;
}

/* Custom shared_ptr deleter for Target (USA 0x801E7370): deletes target and notifies the target
 * manager. */
extern "C" void fn_801E7370(Target *target) {
    delete target;
    fn_801E7A20(UnkTargetManagerSingleton_80060058::Instance());
}

/* Allocates a Target, wraps it in a shared_ptr with fn_801E7370 as deleter, registers it with
 * UnkTargetManagerSingleton_80060058's manager via fn_801E7AF4 and returns it. Allocation failure
 * passes a null Target to fn_801E7AF4, which dereferences it without a null check. */
extern "C" boost::shared_ptr<Target> fn_801E72DC(int arg0) {
    boost::shared_ptr<Target> target(new Target(arg0), fn_801E7370);
    fn_801E7AF4(UnkTargetManagerSingleton_80060058::Instance(), target);
    return target;
}

/* Allocates a Target for info, wraps it in a shared_ptr with fn_801E7370 as deleter, registers it
 * with UnkTargetManagerSingleton_80060058's manager via fn_801E7AF4 and returns it. Allocation
 * failure passes a null Target to fn_801E7AF4, which dereferences it without a null check. */
extern "C" boost::shared_ptr<Target> fn_801E7128(const boost::weak_ptr<CharInfo> &info, int arg1) {
    boost::shared_ptr<Target> target(new Target(info, arg1), fn_801E7370);
    fn_801E7AF4(UnkTargetManagerSingleton_80060058::Instance(), target);
    return target;
}

extern "C" void fn_801E7108(boost::shared_ptr<Target> &object) {
    object.reset();
}

extern "C" bool fn_801E7094(const boost::weak_ptr<Target> &weak) {
    bool result;
    if (weak.expired()) {
        result = false;
    } else if (!(weak.lock()->m_flags & 1)) {
        result = false;
    } else {
        result = true;
    }
    return result;
}
