#include "Game/Boss/Diablon/DiablonPartsBase.h"
#include "Game/Boss/Diablon/Diablon.h"

namespace Boss {
namespace Diablon {
namespace Parts {

namespace {

inline void AppendChild(PartsBase *parent, PartsBase *child) {
    PartsBase **link = &parent->m_child;
    while (*link) {
        link = &(*link)->m_next;
    }
    *link = child;
    child->m_parent = parent;
}

} // namespace

PartsBase::PartsBase(PartsBase *parent, const char *name, const boost::shared_ptr<Diablon> &diablon)
    : m_diablon(diablon), m_name(name), m_parent(parent), m_child(0), m_next(0),
      field_0x1C(FIELD_0X1C_0), m_finished(0) {
    if (m_parent) {
        AppendChild(m_parent, this);
    }
}

PartsBase::~PartsBase() {
    while (m_child) {
        delete m_child;
    }
    if (m_parent) {
        PartsBase **link = &m_parent->m_child;
        while (*link != this || !*link) {
            link = &(*link)->m_next;
        }
        if (*link == this) {
            *link = m_next;
        }
        m_parent = 0;
    }
}

void PartsBase::UpdateChildren(float dt) {
    PartsBase *child = m_child;
    while (child) {
        child->Update(dt);
        child->UpdateChildren(dt);
        if (child->m_finished != 0) {
            PartsBase *next = child->m_next;
            delete child;
            child = next;
        } else {
            child = child->m_next;
        }
    }
}

void PartsBase::OnActionChildren(const Action &action) {
    for (PartsBase *child = m_child; child; child = child->m_next) {
        child->OnAction(action);
        child->OnActionChildren(action);
    }
}

void PartsBase::OnAction(const Action &action) {
    (void)action;
}

void PartsBase::Update(float dt) {
    (void)dt;
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss
