#include "Game/PickupCharInfo.h"

#include "Game/CharCommandUnit.h"
#include "Game/Target.h"

PickupCharInfo::PickupCharInfo(Id id) : CharInfo(id) {
    m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit());
}

PickupCharInfo::~PickupCharInfo() {}

void PickupCharInfo::ReceiveCommand(CharCommand *command) {
    SendCommand(m_commandUnit, command);
}

void PickupCharInfo::SetGrabPosition(const Matrix34 *matrix) {
    if (!m_grabHandler.IsEmpty()) {
        SetGrabPositionArgs args;
        args.m_matrix = matrix;
        m_grabHandler(args);
    }
}

void PickupCharInfo::CreateTarget(const boost::weak_ptr<CharInfo> &owner, int flags, float range) {
    m_target = fn_801E7128(owner, flags | 0x2020);
    m_target->SetRange(range);
}

void PickupCharInfo::SetTargetPosition(const Vector3 *position) {
    fn_800CCE38(m_target.get(), *position);
}
