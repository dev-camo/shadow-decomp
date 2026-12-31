/* GadgetPickup.cpp: GadgetPickup::SetPickupBaseTask, GadgetPickup::PickupBaseTask and the
 * key function of GadgetPickup::PickupBase (class names from RTTI). File name inferred from the
 * namespace and the place of this code among the Gadget files. Method names marked
 * "(name inferred)" are not original. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Gadget/GadgetPickup.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Common/TaskManager.h"

namespace GadgetPickup {

const char *SetPickupBaseTask::s_name = "SetPickupBaseTask";

/* s_extraRadius (name inferred): SetPickupBaseTask::ResetFromOwner adds it to
 * SetAdapter::GetRange's value for the owner before squaring the sum into the task's m_radiusSq. */
static const float s_extraRadius = MetersToUnits(5.0f);

void PickupBase::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    m_position = *position;
    m_rotation = *rotation;
}

PickupBaseTask::PickupBaseTask(Task *parent, const boost::shared_ptr<PickupBase> &unit)
    : Task(parent) {
    m_unit = unit;
    m_radiusSq = 0.0f;
    m_name = m_unit->m_name;
}

PickupBaseTask::~PickupBaseTask() {}

void PickupBaseTask::Update(float dt) {
    m_unit->Update(dt);

    BitSet32 flags;
    flags.Set(PickupBase::TEST_DONE);
    if (m_unit->TestFlags(flags)) {
        Finish();
    }

    if (m_radiusSq > 0.0f && GadgetUtility::IsFarFromCameras(&m_unit->m_position, m_radiusSq)) {
        Finish();
    }
}

void PickupBaseTask::ResetFromOwner(SetAdapter *owner) {
    m_unit->Reset(owner);
}

bool PickupBaseTask::IsPickedOrDone() {
    BitSet32 flags;
    flags.Set(PickupBase::TEST_PICKED);
    flags.Set(PickupBase::TEST_DONE);
    return m_unit->TestFlags(flags);
}

void PickupBaseTask::SetRadius(float radius) {
    m_radiusSq = radius * radius;
}

SetPickupBaseTask::SetPickupBaseTask(Task *parent, SetAdapter *owner,
                                     const boost::shared_ptr<PickupBase> &unit)
    : Gadget(parent, owner) {
    m_name = s_name;
    m_task = new PickupBaseTask(0, unit);
    ResetFromOwner(owner);
}

SetPickupBaseTask::~SetPickupBaseTask() {
    if (m_task) {
        Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::PostManager);
        m_task->SetParent(parent);
        m_task->Finish();
    }
}

void SetPickupBaseTask::UpdateBody(float dt) {
    if (m_task) {
        m_task->Update(dt);
        if (m_task->IsPickedOrDone()) {
            Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);
            m_task->SetParent(parent);
            m_task = 0;
            Deactivate();
            Finish();
        }
    }
}

void SetPickupBaseTask::ResetFromOwner(SetAdapter *owner) {
    if (m_task) {
        m_task->ResetFromOwner(owner);

        float radius = 0.0f;
        owner->GetRange(&radius);
        radius += s_extraRadius;
        m_task->m_radiusSq = radius * radius;
    }
}

} // namespace GadgetPickup
