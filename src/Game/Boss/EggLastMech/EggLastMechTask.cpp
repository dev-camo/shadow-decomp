/* EggLastMech::EggLastMechTask (class name from RTTI; the gadget's descriptor is "EGG_LASTMECH"):
 * the task that owns the EggLastMech boss (EggLastMech.cpp). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Boss/EggLastMech/EggLastMechTask.h"
#include "Game/Gadget/Gadget.h"

namespace EggLastMech {

const char *EggLastMechTask::s_name = "EggLastMech";

/* Without an owner the task has no boss. Otherwise it registers itself with the owner and creates
 * the boss, whose Init runs when the allocation succeeded. */
EggLastMechTask::EggLastMechTask(Task *parent, SetAdapter *owner) : Task(parent), m_owner(0) {
    m_name = s_name;
    if (owner) {
        m_owner = owner;
        m_owner->AttachTask(this);
        m_mech = EggLastMech::Create(this);
        if (m_mech) {
            m_mech->Init(m_owner);
        }
    }
}

EggLastMechTask::~EggLastMechTask() {
    if (m_owner) {
        m_owner->Deactivate();
        m_owner = 0;
    }
}

/* Ends the boss (Finish) when there is an owner and SetAdapter::MustFinish reports it, and updates
 * the boss otherwise. Nothing happens without a boss. */
void EggLastMechTask::Update(float dt) {
    if (m_mech) {
        if (m_owner && m_owner->MustFinish()) {
            Finish();
        } else {
            m_mech->Update(dt);
        }
    }
}

/* Releases the boss and finishes the task. */
void EggLastMechTask::Finish() {
    if (m_mech) {
        m_mech.reset();
    }
    Task::Finish();
}

} // namespace EggLastMech
