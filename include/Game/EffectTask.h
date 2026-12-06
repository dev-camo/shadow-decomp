#ifndef GAME_EFFECTTASK_H
#define GAME_EFFECTTASK_H

#include "Game/Task.h"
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

} // namespace PJS
} // namespace Effect

extern "C" {
/* Allocates and returns a new Effect::PJS::EffectDrawFullScreenShimmerTask under parent, or returns
 * 0 on allocation failure (the original tests the 0x30-byte allocation at USA (GUPE8P) 0x801D1E80
 * and skips the constructor at 0x801D1E8C when null; behaviour from its body). */
Effect::PJS::EffectDrawFullScreenShimmerTask *fn_801D1E64(Task *parent);
}

#endif
