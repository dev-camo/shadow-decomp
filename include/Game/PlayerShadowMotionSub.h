#ifndef GAME_PLAYERSHADOWMOTIONSUB_H
#define GAME_PLAYERSHADOWMOTIONSUB_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <vector>
#include "layout_check.h"

namespace Player {
class PlayerBase;

namespace Shadow {

/* The 0x20-byte state that MotionSub's constructor (0x8034F828) creates (0x8034FBFC constructs
 * it; type name unknown, defined in Game/PlayerShadowMotionSub.cpp). */
class UnkMotionSubImpl_8034FBFC;

/* Player::Shadow::MotionSub (class name and Task base from RTTI): a task that ShadowMotion creates
 * through fn_8034F890 and forwards calls to. It shows up to three extra models for the owner,
 * placed at three of the owner's motion nodes (behaviour inferred). Member names are placeholders;
 * the signatures follow ShadowMotion's calls. */
class MotionSub : public Task {
  public:
    MotionSub(Task *parent, const boost::shared_ptr<Player::PlayerBase> &owner, int variant);

    /* Removes the models from their worlds. */
    void fn_8034F66C();
    /* Puts the models in the worlds their stage areas select. */
    void fn_8034F6E0();
    /* Appends the models to objects. */
    void fn_8034F704(std::vector<void *> &objects);
    /* Empty. */
    void fn_8034F728();
    /* Places the models at their motion nodes (dt is unused). */
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<UnkMotionSubImpl_8034FBFC> m_impl;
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

} // namespace Shadow
} // namespace Player

extern "C" {
/* Returns a new MotionSub for the owner, or null for an owner whose word at 0x64 is not one of the
 * four values the function selects a variant for (placeholder name; behaviour from its body). */
Player::Shadow::MotionSub *fn_8034F890(Task *parent,
                                       const boost::shared_ptr<Player::PlayerBase> &owner);
}

#endif
