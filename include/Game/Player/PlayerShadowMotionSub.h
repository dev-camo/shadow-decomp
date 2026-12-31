#ifndef GAME_PLAYER_PLAYERSHADOWMOTIONSUB_H
#define GAME_PLAYER_PLAYERSHADOWMOTIONSUB_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <vector>
#include "layout_check.h"

namespace Player {
class PlayerBase;

namespace Shadow {

/* Player::Shadow::MotionSub (class name and Task base from RTTI): a task that ShadowMotion creates
 * through CreateMotionSub and forwards calls to. It shows up to three extra models for the owner,
 * placed at three of the owner's motion nodes (behaviour inferred). Its 0x20-byte implementation
 * object (MotionSub::Impl, constructor USA 0x8034FBFC) is defined in
 * PlayerShadowMotionSub.cpp. Impl, Hide, Show, CollectClumps, UpdateModels and CreateMotionSub
 * are inferred names. */
class MotionSub : public Task {
  public:
    class Impl;

    MotionSub(Task *parent, const boost::shared_ptr<Player::PlayerBase> &owner, int variant);

    /* Removes the models from their worlds (name inferred). */
    void Hide();
    /* Puts the models in the worlds their stage areas select (name inferred). */
    void Show();
    /* Appends the models to objects (name inferred). */
    void CollectClumps(std::vector<void *> &objects);
    /* Empty. ShadowMotion calls it after the functions of the same name of MotionHand and
     * MotionEye. */
    void UpdateModels();
    /* Places the models at their motion nodes (dt is unused). */
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
    /* 0x2C */ u8 field_0x2C[4]; /* Unrecovered storage. */

  private:
    /* The task tree destroys the task through Task's virtual destructor, and this file never
     * destroys one directly, so the reconstructed interface keeps it private. */
    virtual ~MotionSub();
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: a memberwise copy would duplicate Task's tree links for a task that the tree
     * does not list, and both destructors would release the state. Declared and not defined. */
    MotionSub(const MotionSub &);
    MotionSub &operator=(const MotionSub &);
};
CHECK_SIZEOF(MotionSub, 0x30);

/* Returns a new MotionSub for the owner, or null when owner->GetCharacter() is not one of
 * CHARACTER_2P_GUN_PINK, CHARACTER_2P_GUN_BLUE, CHARACTER_2P_CANNON_ORANGE or
 * CHARACTER_2P_CANNON_GREEN (name inferred from its body). */
MotionSub *CreateMotionSub(Task *parent, const boost::shared_ptr<PlayerBase> &owner);

} // namespace Shadow
} // namespace Player

#endif
