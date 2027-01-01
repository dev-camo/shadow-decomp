#ifndef GAME_PLAYER_NPC_NPCTAILSTAIL_H
#define GAME_PLAYER_NPC_NPCTAILSTAIL_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <vector>

struct MaterialParam;

namespace Player {
namespace Npc {

class Npc;

namespace Tails {

/* The 0x10-byte implementation object owned by Tail (0x8032D0FC constructs it; type name
 * inferred). */
class TailImpl;

/* Player::Npc::Tails::Tail (class name and Task base from RTTI): the task that carries the model
 * of Tails' tails; the Tails motion task creates it under itself. Method names are inferred from
 * their bodies and WeaponModel calls. Update, Hide, Show and SetMotion forward to the object at
 * 0x28 without checking it: the constructor stores a null pointer there when that object's
 * allocation fails, so they require a successful allocation (CollectClumps is empty and does not
 * use it). */
class Tail : public Task {
  public:
    /* The motions of the model, named after those of the file TAILS.MTP (TAILSTAIL_IDLE and so on);
     * that they are an enumeration is inferred. */
    enum Motion {
        MOTION_IDLE = 0,
        MOTION_ATC,
        MOTION_BREAK_A,
        MOTION_BREAK_B,
        MOTION_BREAK_C,
        MOTION_DAM_M_A,
        MOTION_DAM_M_B,
        MOTION_DAM_M_C,
        MOTION_EDGE_OTTO,
        MOTION_FW_JUMP,
        MOTION_JUMP_A,
        MOTION_JUMP_B,
        MOTION_JUMP_C,
        MOTION_JUMP_D,
        MOTION_JUMP_E,
        MOTION_MEET,
        MOTION_WALK,
        MOTION_SLOW_RUN,
        MOTION_MID_RUN,
        MOTION_TOP_RUN,
        MOTION_TRAP_JUMP,
        MOTION_COUNT
    };

    /* Stores the task name "Tail" and creates the object at 0x28 for owner, which loads the model
     * with parameters (0x8032CED8). Requirements of that object: see TailImpl in
     * NpcTailsTail.cpp. */
    Tail(Task *parent, const boost::shared_ptr<Npc> &owner, const MaterialParam *parameters);
    virtual ~Tail();
    /* Places the model at the owner's motion node matrix and advances it by dt. */
    virtual void Update(float dt);

    /* Hide or show the model, if there is one (names inferred). The Hide and Show of the motion
     * call them. */
    void Hide();
    void Show();
    /* Starts motion, a Motion, and makes it loop, when the model was created. The Tails motion
     * passes a word of its motion-state table here (name inferred). */
    void SetMotion(Motion motion);
    /* Does nothing. The Tails motion passes its list of objects here, as other motion files pass
     * theirs to the hand task; the parameter type and name follow that call (name inferred). */
    void CollectClumps(std::vector<void *> &objects);

    /* 0x28 */ boost::scoped_ptr<TailImpl> m_impl;

  private:
    /* Copying is disabled: Task's tree links and boost::scoped_ptr cannot be copied. Declared and
     * not defined. */
    Tail(const Tail &);
    Tail &operator=(const Tail &);
};
CHECK_SIZEOF(Tail, 0x30);

} // namespace Tails
} // namespace Npc
} // namespace Player

#endif
