#include "Game/Common/PickupCharInfo.h"

#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/Target.h"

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

void PickupCharInfo::CreateTarget(const boost::weak_ptr<CharInfo> &owner, float range, int flags) {
    m_target = Target::Create(owner, flags | Target::Status::PickUp | Target::Status::LookAt);
    m_target->SetRange(range);
}

void PickupCharInfo::SetTargetPosition(const Vector3 *position) {
    m_target->SetPosition(*position);
}
