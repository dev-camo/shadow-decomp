#include "Game/PickupCharInfo.h"

#include "Game/CharCommandUnit.h"
#include "Game/Target.h"

PickupCharInfo::SetGrabPositionCallback::SetGrabPositionCallback() {}

PickupCharInfo::PickupCharInfo(int arg0) : CharInfo(arg0) {
    m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit());
}

PickupCharInfo::SetGrabPositionCallback::~SetGrabPositionCallback() {}

PickupCharInfo::~PickupCharInfo() {}

void PickupCharInfo::fn_801DC980(CharCommand *command) {
    fn_801D9C0C(m_commandUnit, command);
}

bool PickupCharInfo::SetGrabPositionCallback::fn_801E423C() const {
    return m_function.empty();
}

void PickupCharInfo::SetGrabPositionCallback::fn_801E4210(SetGrabPositionArgs &args) {
    if (!m_function.empty()) {
        m_function(args);
    }
}

void PickupCharInfo::fn_801E41C4(const Fn8040Matrix34 *matrix) {
    if (!m_grabHandler.fn_801E423C()) {
        SetGrabPositionArgs args;
        args.m_matrix = matrix;
        m_grabHandler.fn_801E4210(args);
    }
}

void PickupCharInfo::fn_801E4160(const boost::weak_ptr<CharInfo> &owner, int flags, float value) {
    m_target = fn_801E7128(owner, flags | 0x2020);
    m_target->SetField20(value);
}

void PickupCharInfo::fn_801E413C(const Fn8040Vector3 *position) {
    fn_800CCE38(m_target.get(), *position);
}
