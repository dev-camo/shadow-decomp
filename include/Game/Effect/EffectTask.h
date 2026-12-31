#ifndef GAME_EFFECT_EFFECTTASK_H
#define GAME_EFFECT_EFFECTTASK_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Effect {
namespace PJS {

class EffectDrawFullScreenShimmerTask;

/* Effect::PJS::EffectTask (class name from RTTI; task name "EffectManageTask"): top-level effect
 * manager task that allocates the effect pool, initializes EffectManagerPJS and its render tasks
 * through a private implementation object, and advances EffectManagerPJS each frame. */
class EffectTask : public Task {
  public:
    EffectTask(Task *parent, u32 poolSize);
    virtual ~EffectTask();
    virtual void Update(float dt);

  private:
    class Impl;
    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(EffectTask, 0x30);

/* Creates the task that draws the shimmer of the full screen under parent and returns it, or 0 when
 * the allocation fails (name inferred). */
EffectDrawFullScreenShimmerTask *CreateEffectDrawFullScreenShimmerTask(Task *parent);

} // namespace PJS
} // namespace Effect

#endif
