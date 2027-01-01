/* Boss::Diablon::Parts::HPGauge (class name from RTTI): the part that shows the boss's health in
 * the boss gauge. Member names are inferred. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Boss/Diablon/DiablonPartsHPGauge.h"
#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Boss/Diablon/DiablonExecuter.h"
#include "Game/GameInfo/GiHPGaugeBoss.h"
#include "Game/System/Task.h"
#include "layout_check.h"

namespace Boss {
namespace Diablon {
namespace Parts {

class HPGauge : public PartsBase {
  public:
    HPGauge(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon);
    virtual ~HPGauge();
    virtual void Update(float dt);

    /* The gauge task, created beneath the diablon's executer and owned by the task tree, which this
     * part only borrows. Update clears it once the gauge or any task above it has finished, so a
     * finishing executer clears it while the gauge itself still runs. */
    /* 0x24 */ TGiHPGaugeBoss *m_gauge;

  private:
    /* A copy would share the gauge task. Declared and not defined. */
    HPGauge(const HPGauge &);
    HPGauge &operator=(const HPGauge &);
};
CHECK_SIZEOF_GC(HPGauge, 0x28);
CHECK_SIZEOF_PS2(HPGauge, 0x24);

/* Requires a live diablon: diablon is dereferenced unchecked. The gauge task is created beneath
 * diablon->m_executer (set by the executer before CreateParts creates this part); a null m_executer
 * would give a gauge task without a parent, which Task's constructor accepts. A failed allocation
 * leaves m_gauge null, so Update does nothing, but SetEnabled still switches the shared gauge
 * on. */
HPGauge::HPGauge(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon)
    : PartsBase(parent, "HPGauge", diablon) {
    m_gauge = new TGiHPGaugeBoss(diablon->m_executer);
    TGiHPGaugeBoss::SetEnabled(true);
}

HPGauge::~HPGauge() {}

/* While the gauge is set, passes the boss's health ratio (Diablon::GetHpRatio) to the shared gauge
 * value (SetValue), or clears the gauge once it or a task above it has finished. The gauge and
 * every task on its parent chain must still be live for that walk. dt is not used. */
void HPGauge::Update(float dt) {
    if (!m_gauge) {
        return;
    }
    if (!m_gauge->IsAlive()) {
        m_gauge = 0;
        return;
    }
    TGiHPGaugeBoss::SetValue(m_diablon->GetHpRatio());
}

PartsBase *CreateHPGauge(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon) {
    return new HPGauge(parent, diablon);
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss
