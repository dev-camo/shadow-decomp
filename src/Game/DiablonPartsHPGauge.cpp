/* Boss::Diablon::Parts::HPGauge (class name from RTTI): the part that shows the boss's health in
 * the boss gauge. Member names are inferred. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/DiablonPartsHPGauge.h"
#include "Game/Diablon.h"
#include "Game/DiablonExecuter.h"
#include "Game/TGiHPGaugeBoss.h"
#include "Game/Task.h"
#include "layout_check.h"

namespace Boss {
namespace Diablon {
namespace Parts {

class HPGauge : public PartsBase {
  public:
    HPGauge(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon);
    virtual ~HPGauge();
    virtual void Update(float dt);

    /* The gauge task, created beneath the diablon's executer and owned by the task tree, which
     * this part only borrows. Update clears it once fn_8004EAC0 finds flag 0x01 on the gauge or
     * on any task above it, so a finishing executer clears it while the gauge itself still
     * runs. */
    /* 0x24 */ TGiHPGaugeBoss *m_gauge;

  private:
    /* A copy would share the gauge task. Declared and not defined. */
    HPGauge(const HPGauge &);
    HPGauge &operator=(const HPGauge &);
};
CHECK_SIZEOF(HPGauge, 0x28);

/* Requires a live diablon: diablon is dereferenced unchecked. The gauge task is created beneath
 * the diablon's field_0x68, which is the executer on the normal path (the executer's
 * fn_802DA06C creates this part); a null field_0x68 would give a gauge task without a parent,
 * which Task's constructor accepts. A failed allocation leaves m_gauge null, so Update does
 * nothing, but fn_800BE2EC still switches the shared gauge on. */
HPGauge::HPGauge(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon)
    : PartsBase(parent, "HPGauge", diablon) {
    m_gauge = new TGiHPGaugeBoss(diablon->field_0x68);
    fn_800BE2EC(true);
}

HPGauge::~HPGauge() {}

/* While the gauge is set, passes the boss's health ratio (fn_802D96FC) to the shared gauge value
 * (fn_800BE2DC), or clears the gauge once fn_8004EAC0 finds flag 0x01 on it or on a task above
 * it. The gauge and every task on its parent chain must still be live for that walk. dt is not
 * used. */
void HPGauge::Update(float dt) {
    if (m_gauge != 0) {
        if (!fn_8004EAC0(m_gauge)) {
            m_gauge = 0;
        } else {
            fn_800BE2DC(fn_802D96FC(m_diablon.get()));
        }
    }
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss

extern "C" Boss::Diablon::Parts::PartsBase *
fn_802DA638(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon) {
    return new Boss::Diablon::Parts::HPGauge(parent, diablon);
}
