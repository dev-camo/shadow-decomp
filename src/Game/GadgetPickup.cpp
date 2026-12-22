/* Game/GadgetPickup.cpp: GadgetPickup::SetPickupBaseTask, GadgetPickup::PickupBaseTask and the
 * key function of GadgetPickup::PickupBase (class names from RTTI). File name inferred from the
 * namespace and the place of this code among the Gadget files. Method names marked
 * "(name inferred)" are not original. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/GadgetPickup.h"
#include "Game/MetersToUnits.h"
#include "Game/fn_80169BE4.h"
#include "Game/UnkTaskManager_8001C4F8.h"

namespace GadgetPickup {

const char *SetPickupBaseTask::s_name = "SetPickupBaseTask";

/* s_extraRadius (name inferred): SetPickupBaseTask::ResetFromOwner adds it to fn_800C9E18's value
 * for the owner before squaring the sum into the task's m_radiusSq. */
static const float s_extraRadius = MetersToUnits(5.0f);

void PickupBase::SetTransform(const Vector3 *position, const UnkRotation3 *rotation) {
    m_position = *position;
    m_rotation = *rotation;
}

PickupBaseTask::PickupBaseTask(Task *parent, const boost::shared_ptr<PickupBase> &unit)
    : Task(parent) {
    m_unit = unit;
    m_radiusSq = 0.0f;
    m_name = m_unit->field_0x3C;
}

PickupBaseTask::~PickupBaseTask() {}

void PickupBaseTask::Update(float dt) {
    m_unit->Update(dt);

    UnkBitFlags_80014E04 flags;
    flags.Set(1);
    if (m_unit->TestFlags(flags)) {
        Finish();
    }

    if (m_radiusSq > 0.0f && fn_80169BE4(&m_unit->m_position, m_radiusSq)) {
        Finish();
    }
}

void PickupBaseTask::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    m_unit->ResetFromOwner(owner);
}

bool PickupBaseTask::fn_801687A4() {
    UnkBitFlags_80014E04 flags;
    flags.Set(0);
    flags.Set(1);
    return m_unit->TestFlags(flags);
}

void PickupBaseTask::SetRadius(float radius) {
    m_radiusSq = radius * radius;
}

SetPickupBaseTask::SetPickupBaseTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner,
                                     const boost::shared_ptr<PickupBase> &unit)
    : Gadget(parent, owner) {
    m_name = s_name;
    m_task = new PickupBaseTask(0, unit);
    ResetFromOwner(owner);
}

SetPickupBaseTask::~SetPickupBaseTask() {
    if (m_task != 0) {
        Task *parent = UnkTaskManager_8001C4F8::Instance()->GetLayer(15);
        fn_8004EB80(m_task, parent);
        m_task->Finish();
    }
}

void SetPickupBaseTask::UpdateBody(float dt) {
    if (m_task != 0) {
        m_task->Update(dt);
        if (m_task->fn_801687A4()) {
            Task *parent = UnkTaskManager_8001C4F8::Instance()->GetLayer(11);
            fn_8004EB80(m_task, parent);
            m_task = 0;
            fn_8015A794(this);
            Finish();
        }
    }
}

void SetPickupBaseTask::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    if (m_task != 0) {
        m_task->ResetFromOwner(owner);

        float radius = 0.0f;
        fn_800C9E18(owner, &radius);
        radius += s_extraRadius;
        m_task->m_radiusSq = radius * radius;
    }
}

} // namespace GadgetPickup
