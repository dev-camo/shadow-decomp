/* Gadget (class described in Gadget.h). File name inferred from the class. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/Gadget.h"
#include "Game/Set/SetAdapter.h"

const char *Gadget::s_name = "Gadget";

Gadget::Gadget(Task *parent, SetAdapter *owner) : Task(parent) {
    m_name = s_name;
    m_owner = 0;
    if (owner) {
        m_owner = owner;
        m_owner->AttachTask(this);
    }
}

Gadget::~Gadget() {
    if (m_owner) {
        m_owner->DetachTask();
        m_owner = 0;
    }
}

void Gadget::Update(float dt) {
    if (IsFinished()) {
        return;
    }

    UpdateBody(dt);
}

bool Gadget::IsFinished() {
    if (MustFinish()) {
        Finish();
        return true;
    }
    if (IsOutOfRange()) {
        Finish();
        return true;
    }
    return false;
}

bool Gadget::MustFinish() {
    if (m_owner && m_owner->MustFinish()) {
        return true;
    }
    return false;
}

bool Gadget::IsOutOfRange() {
    if (m_owner && m_owner->IsOutOfRange()) {
        return true;
    }
    return false;
}

void Gadget::MarkError() {
    if (m_owner) {
        m_owner->MarkError();
    }
}

void Gadget::DeactivateUntilOutOfRange() {
    if (m_owner) {
        m_owner->DeactivateUntilOutOfRange();
    }
}

void Gadget::Deactivate() {
    if (m_owner) {
        m_owner->Deactivate();
    }
}

void Gadget::DeactivateAndKeepState() {
    if (m_owner) {
        m_owner->DeactivateAndKeepState();
    }
}
