/* Boss::Diablon::Controller (class name from RTTI, with Task as its only base). File name,
 * nested Impl class name, method names, and member names are inferred. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Boss/Diablon/DiablonController.h"
#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Boss/Diablon/DiablonDesireBase.h"
#include "Game/System/Task.h"
#include "Game/Boss/BossDesireManager.h"
#include "Game/GameState/GameState.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Diablon {

class Controller::Impl {
  public:
    explicit Impl(const boost::shared_ptr<Diablon> &diablon);
    ~Impl();

    void RegisterDesires();
    void Update(float dt);

    /* 0x0 */ boost::shared_ptr<Diablon> m_diablon;
    /* 0x8 */ Boss::Desire::DesireManager m_desires;
};
CHECK_SIZEOF(Boss::Diablon::Controller::Impl, 0xC);

Controller::Impl::Impl(const boost::shared_ptr<Diablon> &diablon) : m_diablon(diablon) {
    m_desires.CreateSlots(5);
    RegisterDesires();
}

Controller::Impl::~Impl() {}

void Controller::Impl::RegisterDesires() {
    m_desires.SetDesire(0, Desire::CreateMove(m_diablon));
    m_desires.SetDesire(1, Desire::CreateWipe(m_diablon));
    m_desires.SetDesire(2, Desire::CreateBeam(m_diablon));
    m_desires.SetDesire(3, Desire::CreateBomb(m_diablon));
    m_desires.SetDesire(4, Desire::CreateEvent(m_diablon));
}

void Controller::Impl::Update(float dt) {
    m_desires.SetFlag(Boss::Desire::DesireManager::FLAG_PAUSE_UPDATE,
                      m_diablon->m_flags.Test(Diablon::FLAG_PAUSE_DESIRE_UPDATE));
    m_desires.SetFlag(Boss::Desire::DesireManager::FLAG_PAUSE_SELECT,
                      m_diablon->m_flags.Test(Diablon::FLAG_PAUSE_DESIRE_SELECT));
    m_desires.Update(dt);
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
    float step = m_impl->m_diablon->GetFrameTime()->time;
    if (g_gameState.currentStage.IsStopped()) {
        return;
    }
    m_impl->Update(step);
}

} // namespace Diablon
} // namespace Boss
