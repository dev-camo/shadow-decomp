#ifndef GAME_PLAYERSHADOWMOTIONHAND_H
#define GAME_PLAYERSHADOWMOTIONHAND_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <vector>
#include "layout_check.h"

struct _stMtnPlayWork;
struct Matrix34;
struct UnkModelCommand_804CD558;

namespace Player {
class PlayerBase;

namespace Shadow {

struct MotionResources;

/* The hidden part of MotionHand, defined in Game/PlayerShadowMotionHand.cpp (name inferred). */
class MotionHandImpl;

/* Player::Shadow::MotionHand (class name and Task base from RTTI): the models of Shadow's hands.
 * They come in four pairs. The left hand is empty in the first one and has the grip for a gun, a
 * sword and a bar in the others; the right hand is the same in all of them. The two empty hands
 * have motions, which go with the state of the body. ShadowMotion creates this task under itself.
 * The names of the functions are inferred. */
class MotionHand : public Task {
  public:
    /* What the empty hands do. The names are inferred, most of them from the names of the motions.
     * The PS2 release (SLUS-21261) keeps a state in one byte. */
    enum State {
        STATE_NONE, /* no motion */
        STATE_FIST,
        STATE_IDLE,
        STATE_IDLE_B,
        STATE_ATTACK,
        STATE_HANG,
        STATE_HANG_START,
        STATE_VERTICAL_HANG,
        STATE_VERTICAL_HANG_START,
        STATE_TURN_OVER,
        STATE_TURN_OVER_START,
        STATE_CHAOS_BLAST,
        STATE_CHAOS_CONTROL_START,
        STATE_CHAOS_CONTROL,
        STATE_EXTERNAL, /* motions that SetExternalMotion brought */
        STATE_MAX       /* also "no state yet" */
    };

    MotionHand(Task *parent, const boost::shared_ptr<PlayerBase> &owner,
               const MotionResources &resources);

    /* Take the selected pair out of its RenderWare world and put it back. */
    void Hide();
    void Show();

    /* Gives the motion controls of the empty hands, null where the character has no such model. */
    void GetPlayWorks(_stMtnPlayWork *&left, _stMtnPlayWork *&right);

    /* Returns the matrix of a node of the hands, or null when they do not have it. */
    Matrix34 *FindNodeMatrix(int nodeId);

    /* Continues the motions of the hands from this frame in the next update. */
    void SetRequestedFrame(float frame);

    /* Plays the motions that motion has for the hands in a loop (STATE_EXTERNAL). They start at
     * once and without blending. */
    void SetExternalMotion(const UnkModelCommand_804CD558 &motion, float blendFrames);

    /* Changes to state in the next update and blends into its motions during blendFrames. Does
     * nothing when state is the one that was asked for last. */
    void SetMotion(State state, float blendFrames);

    /* Shows another pair (0 to 3) at the hands of the body. A hidden player's pair stays out of the
     * worlds. */
    void SelectPair(int pair);

    /* Appends the clumps of the selected pair to objects. */
    void CollectClumps(std::vector<void *> &objects);

    /* Moves the selected pair to the hands of the body and steps its motions. When a motion has
     * ended, the state that follows it begins in the next call. */
    void UpdateModels();

    virtual ~MotionHand();
    /* Empty: ShadowMotion calls UpdateModels. */
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<MotionHandImpl> m_impl;

  private:
    /* Copying is disabled: Task's tree links and boost::scoped_ptr cannot be copied. Declared and
     * not defined. */
    MotionHand(const MotionHand &);
    MotionHand &operator=(const MotionHand &);
};
CHECK_SIZEOF(MotionHand, 0x30);

} // namespace Shadow
} // namespace Player

#endif
