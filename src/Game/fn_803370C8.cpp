/* The boss desire manager's functions (placeholder file name: its first function's address).
 * DiablonController and BossSonic's restart control each keep one manager. */
#include "Game/UnkDesireManager_80337510.h"
#include "Game/DiablonDesireBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "boost/scoped_array.hpp"

/* Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

/* The manager's state (placeholder name; layout and behaviour from the functions below). */
class UnkDesireManagerState_80337558 {
  public:
    UnkDesireManagerState_80337558();
    ~UnkDesireManagerState_80337558();

    /* The number of slots in m_desires (set by fn_8033735C). */
    /* 0x0 */ int m_count;
    /* Bit 0 suspends the desires' updates and bit 1 their selection, except for desires that
     * override it (their flags 2 and 3). */
    /* 0x4 */ UnkBitFlags_80014E04 m_flags;
    /* 0x8 */ boost::scoped_array<boost::shared_ptr<Boss::Desire::DesireBase> > m_desires;
};
CHECK_SIZEOF(UnkDesireManagerState_80337558, 0xC);

/* The state's constructor and destructor are ordinary definitions placed here: the original
 * emits them after the manager's constructor (the destructor at USA 0x80337558, then the
 * constructor at 0x803375A8), which in-class definitions do not reproduce. */
UnkDesireManagerState_80337558::UnkDesireManagerState_80337558() : m_desires(0) {
    m_count = 0;
}

/* Matching workaround: #pragma auto_inline on/reset around ~UnkDesireManagerState_80337558()
 * keeps boost::checked_delete<UnkDesireManagerState_80337558> out of line under -inline noauto
 * (without it, scoped_ptr<UnkDesireManagerState_80337558>::~scoped_ptr expands checked_delete,
 * USA (GUPE8P) 0x803374EC, inline). Revisit if a cleaner inline trigger is found. */
#pragma auto_inline on
UnkDesireManagerState_80337558::~UnkDesireManagerState_80337558() {}
#pragma auto_inline reset

UnkDesireManager_80337510::UnkDesireManager_80337510()
    : m_state(new UnkDesireManagerState_80337558) {}

UnkDesireManager_80337510::~UnkDesireManager_80337510() {}

void fn_8033735C(UnkDesireManager_80337510 *manager, int count) {
    manager->m_state->m_count = count;
    manager->m_state->m_desires.reset(new boost::shared_ptr<Boss::Desire::DesireBase>[count]);
}

void fn_80337328(UnkDesireManager_80337510 *manager, int desireIndex,
                 const boost::shared_ptr<Boss::Desire::DesireBase> &desire) {
    manager->m_state->m_desires[desireIndex] = desire;
}

void fn_80337300(UnkDesireManager_80337510 *manager, int flagIndex, bool value) {
    manager->m_state->m_flags.Set(flagIndex, value);
}

void fn_803370C8(UnkDesireManager_80337510 *manager, float dt) {
    boost::shared_ptr<Boss::Desire::DesireBase> selected;
    for (int i = 0; i < manager->m_state->m_count; i++) {
        boost::shared_ptr<Boss::Desire::DesireBase> desire = manager->m_state->m_desires[i];
        if (desire) {
            if (desire->field_0x4.Test(2) ||
                (!desire->field_0x4.Test(0) && !manager->m_state->m_flags.Test(0))) {
                desire->Update(dt);
            }
            if (desire->IsFull()) {
                if (desire->field_0x4.Test(3) ||
                    (!desire->field_0x4.Test(1) && !manager->m_state->m_flags.Test(1))) {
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
