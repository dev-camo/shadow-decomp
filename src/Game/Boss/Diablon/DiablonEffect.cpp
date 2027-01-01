/* Boss::Diablon::Effect (class name from RTTI): the diablon's effect task. File name inferred
 * from the class. The methods below are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Boss/Diablon/DiablonEffect.h"
#include "Game/Effect/EffectUtility.h"
#include "Game/Effect/EffectLauncherPJS.h"

namespace Boss {
namespace Diablon {

/* diablon must hold a live diablon: the constructor registers the task in its m_effect, and
 * m_diablon keeps the diablon alive until the destructor has cleared that registration. The task
 * holds a reference on Diablon's effect launcher: LoadEffectLauncher adds 1 to the entry's count
 * (creating the launcher when the entry is empty; on the normal path DiablonSet::Initialize has
 * already acquired it) and m_launcher copies the entry's shared pointer. The destructor's
 * ReleaseEffectLauncher subtracts 1, and the table empties the entry only when the count reaches 0,
 * so another holder keeps it. */
Effect::Effect(Task *parent, const boost::shared_ptr<Diablon> &diablon)
    : Task(parent), m_diablon(diablon) {
    m_name = "Effect";
    m_diablon->m_effect = this;
    LoadEffectLauncher(EFFECT_LAUNCHER_DIABLON);
    m_launcher = GetEffectLauncher(EFFECT_LAUNCHER_DIABLON);
}

Effect::~Effect() {
    m_diablon->m_effect = 0;
    ReleaseEffectLauncher(EFFECT_LAUNCHER_DIABLON);
}

void Effect::Update(float dt) {}

/* m_launcher is dereferenced without a check. Both requests borrow pointers: when the requested
 * effect element locks, it keeps the scale of the diablon's m_frameTime as its time-scale source,
 * and the matrix overload also keeps matrix as its matrix source. Each source must stay valid while
 * the element uses it (RequestStop, for example, clears the matrix source but keeps the time-scale
 * pointer). The id-only overload shares only the time-scale requirement. */
boost::weak_ptr< ::Effect::System::EffectElement> Effect::RequestEffect(const Matrix34 *matrix,
                                                                        int id) {
    return m_launcher->LaunchFollowingMatrix(matrix, id, &m_diablon->GetFrameTime()->scale);
}

boost::weak_ptr< ::Effect::System::EffectElement> Effect::RequestEffect(int id) {
    return m_launcher->Launch(id, &m_diablon->GetFrameTime()->scale);
}

} // namespace Diablon
} // namespace Boss
