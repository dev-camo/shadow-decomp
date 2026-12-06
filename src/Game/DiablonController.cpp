/* Boss::Diablon::Controller (class name from RTTI, with Task as its only base). File name,
 * nested Impl class name, method names, and member names are inferred. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Diablon.h"
#include "Game/DiablonDesireBase.h"
#include "Game/Task.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* Boss AI desire manager (placeholder name; original class name unknown). Its constructor
 * (0x80337510) allocates a 0xC-byte owned state object into m_state and its destructor (0x80337454)
 * destroys it. fn_8033735C writes directly through m_state to allocate the slot array, fn_80337328
 * registers a desire into that slot array by index, fn_80337300 sets a flag bit, and fn_803370C8
 * updates all desires (behaviour inferred from callers). Preconditions: the state allocation in
 * the constructor must succeed before calling fn_8033735C, and the slot allocation in fn_8033735C
 * must succeed before calling fn_80337328. */
class UnkDesireManager_80337510 {
  public:
    UnkDesireManager_80337510();
    ~UnkDesireManager_80337510();

    /* 0x0 */ void *m_state;
};
CHECK_SIZEOF(UnkDesireManager_80337510, 0x4);

extern "C" {
void fn_803370C8(UnkDesireManager_80337510 *manager, float dt);
void fn_80337300(UnkDesireManager_80337510 *manager, int flagIndex, bool value);
void fn_80337328(UnkDesireManager_80337510 *manager, int desireIndex,
                 const boost::shared_ptr<Boss::Desire::DesireBase> &desire);
void fn_8033735C(UnkDesireManager_80337510 *manager, int count);

/* Diablon desire factories (defined in DiablonDesire{Move,Wipe,Beam,Bomb,Event}.cpp). */
boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>
fn_8031C074(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon);
boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>
fn_802E8434(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon);
boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>
fn_802E73BC(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon);
boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>
fn_802E798C(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon);
boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>
fn_802E7E5C(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon);
}

namespace Boss {
namespace Diablon {

class Controller : public Task {
  public:
    class Impl {
      public:
        explicit Impl(const boost::shared_ptr<Diablon> &diablon);
        ~Impl();

        void RegisterDesires();
        void Update(float dt);

        /* 0x0 */ boost::shared_ptr<Diablon> m_diablon;
        /* 0x8 */ UnkDesireManager_80337510 m_desires;
    };

    /* Preconditions: diablon must be non-null; parent may be null (forwarded to Task::Task);
     * allocation of Impl (and its UnkDesireManager_80337510 state/slots) must succeed because
     * m_impl is dereferenced immediately to store this in diablon->m_controller until
     * ~Controller() clears it. */
    Controller(Task *parent, const boost::shared_ptr<Diablon> &diablon);
    /* Preconditions: m_impl and m_impl->m_diablon must be non-null. */
    virtual ~Controller();
    /* Preconditions: m_impl, m_impl->m_diablon, and m_impl->m_diablon->field_0x60 must be
     * non-null. Updates desires with *field_0x60 while lbl_8057D6A0.field_0xA8.field_0x20 is 0. */
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(Boss::Diablon::Controller::Impl, 0xC);
CHECK_SIZEOF(Boss::Diablon::Controller, 0x30);

Controller::Impl::Impl(const boost::shared_ptr<Diablon> &diablon) : m_diablon(diablon) {
    fn_8033735C(&m_desires, 5);
    RegisterDesires();
}

/* Matching workaround: auto_inline around this destructor. The original keeps
 * boost::checked_delete<Impl> out of line (USA (GUPE8P) 0x802D5A9C, called from
 * boost::scoped_ptr<Impl>::~scoped_ptr at 0x802D5A50) and emits Controller::Impl::~Impl at its
 * definition; with GC/2.7 -inline noauto that needs auto_inline here: without it, checked_delete
 * is expanded into ~scoped_ptr and has no out-of-line copy (measured). A tooling constraint, not
 * a claim about the original source; revisit if another compiler configuration reproduces this
 * without the pragma. */
#pragma auto_inline on
Controller::Impl::~Impl() {}
#pragma auto_inline reset

void Controller::Impl::RegisterDesires() {
    fn_80337328(&m_desires, 0, fn_8031C074(m_diablon));
    fn_80337328(&m_desires, 1, fn_802E8434(m_diablon));
    fn_80337328(&m_desires, 2, fn_802E73BC(m_diablon));
    fn_80337328(&m_desires, 3, fn_802E798C(m_diablon));
    fn_80337328(&m_desires, 4, fn_802E7E5C(m_diablon));
}

void Controller::Impl::Update(float dt) {
    fn_80337300(&m_desires, 0, m_diablon->field_0x88.Test(7));
    fn_80337300(&m_desires, 1, m_diablon->field_0x88.Test(8));
    fn_803370C8(&m_desires, dt);
}

Controller::Controller(Task *parent, const boost::shared_ptr<Diablon> &diablon)
    : Task(parent), m_impl(new Impl(diablon)) {
    m_name = "Controller";
    m_impl->m_diablon->m_controller = this;
}

Controller::~Controller() {
    m_impl->m_diablon->m_controller = 0;
}

void Controller::Update(float dt) {
    (void)dt;
    float step = *m_impl->m_diablon->field_0x60;
    if (lbl_8057D6A0.field_0xA8.field_0x20 == 0) {
        m_impl->Update(step);
    }
}

} // namespace Diablon
} // namespace Boss
