#ifndef GAME_PLAYER_PLAYERSHADOWMOTIONEYE_H
#define GAME_PLAYER_PLAYERSHADOWMOTIONEYE_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <vector>
#include "layout_check.h"

namespace Player {
class PlayerBase;

namespace Shadow {

struct MotionResources;

/* The hidden part of MotionEye, defined in PlayerShadowMotionEye.cpp (name inferred). */
class MotionEyeImpl;

/* Player::Shadow::MotionEye (class name and Task base from RTTI): the models of Shadow's eyes and
 * of his eyelids, which blink. ShadowMotion creates this task under itself. The names of the
 * functions are inferred. */
class MotionEye : public Task {
  public:
    /* The owner must have its motion already (PlayerBase::m_motion). */
    MotionEye(Task *parent, const boost::shared_ptr<PlayerBase> &owner,
              const MotionResources &resources);

    /* Returns the frame that the eyelids show, from 0 (open) to 4 (closed). */
    int GetEyelidFrame();

    /* Hide and show the models. */
    void Hide();
    void Show();

    /* Appends the clumps of both eyes and of the eyelids to objects. That of an eye is null when
     * the character has no model for it. Open eyelids have no clump. */
    void CollectClumps(std::vector<void *> &objects);

    /* Empty. ShadowMotion calls it after MotionHand::UpdateModels. */
    void UpdateModels();

    virtual ~MotionEye();
    /* Moves the models to the head of the body and lets the eyelids blink. The time comes from the
     * player (CharInfo::m_frameTime), not from dt. */
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<MotionEyeImpl> m_impl;

  private:
    /* Copying is disabled: Task's tree links and boost::scoped_ptr cannot be copied. Declared and
     * not defined. */
    MotionEye(const MotionEye &);
    MotionEye &operator=(const MotionEye &);
};
CHECK_SIZEOF(MotionEye, 0x30);

} // namespace Shadow
} // namespace Player

#endif
