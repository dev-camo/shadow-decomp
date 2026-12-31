/* Boss::Desire::DesireManager (file, class, nested Impl, namespace placement, and method/member
 * names inferred). DiablonController and BossSonicWork each keep one manager. */
#include "Game/Boss/BossDesireManager.h"
#include "Game/Boss/Diablon/DiablonDesireBase.h"
#include "Game/System/BitSet.h"
#include "boost/scoped_array.hpp"

/* Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

namespace Boss {
namespace Desire {

/* The manager's pimpl state (layout and behaviour from the functions below). */
class DesireManager::Impl {
  public:
    Impl();
    ~Impl();

    /* The number of slots in m_desires (set by CreateSlots). */
    /* 0x0 */ int m_count;
    /* FLAG_PAUSE_UPDATE suspends the desires' updates and FLAG_PAUSE_SELECT their selection, except
     * for desires that override it (DesireBase::FLAG_FORCE_UPDATE and
     * DesireBase::FLAG_FORCE_SELECT). */
    /* 0x4 */ BitSet32 m_flags;
    /* 0x8 */ boost::scoped_array<boost::shared_ptr<DesireBase> > m_desires;
};
CHECK_SIZEOF(DesireManager::Impl, 0xC);

/* The state's constructor and destructor are ordinary definitions placed here: the original
 * emits them after the manager's constructor (the destructor at USA 0x80337558, then the
 * constructor at 0x803375A8), which in-class definitions do not reproduce. */
DesireManager::Impl::Impl() : m_desires(0) {
    m_count = 0;
}

DesireManager::Impl::~Impl() {}

DesireManager::DesireManager() : m_impl(new Impl) {}

DesireManager::~DesireManager() {}

void DesireManager::CreateSlots(int count) {
    m_impl->m_count = count;
    m_impl->m_desires.reset(new boost::shared_ptr<DesireBase>[count]);
}

void DesireManager::SetDesire(int index, const boost::shared_ptr<DesireBase> &desire) {
    m_impl->m_desires[index] = desire;
}

void DesireManager::SetFlag(Flag flag, bool value) {
    m_impl->m_flags.Set(flag, value);
}

void DesireManager::Update(float dt) {
    boost::shared_ptr<DesireBase> selected;
    for (int i = 0; i < m_impl->m_count; i++) {
        boost::shared_ptr<DesireBase> desire = m_impl->m_desires[i];
        if (desire) {
            if (desire->m_flags.Test(DesireBase::FLAG_FORCE_UPDATE) ||
                (!desire->m_flags.Test(DesireBase::FLAG_PAUSE_UPDATE) &&
                 !m_impl->m_flags.Test(FLAG_PAUSE_UPDATE))) {
                desire->Update(dt);
            }
            if (desire->IsFull()) {
                if (desire->m_flags.Test(DesireBase::FLAG_FORCE_SELECT) ||
                    (!desire->m_flags.Test(DesireBase::FLAG_PAUSE_SELECT) &&
                     !m_impl->m_flags.Test(FLAG_PAUSE_SELECT))) {
                    if (selected) {
                        selected->SetValue(0.98f);
                    }
                    selected = desire;
                }
            }
        }
    }
    if (selected) {
        selected->OnSelect();
    }
}

} // namespace Desire
} // namespace Boss
