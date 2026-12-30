#ifndef GAME_EGGLASTMECHAISTATE_H
#define GAME_EGGLASTMECHAISTATE_H

#include "Game/EggLastMech.h"
#include "layout_check.h"

namespace EggLastMech {
namespace AIState {

/* EggLastMech::AIState::* (class names from RTTI): the boss's AI states, defined in
 * Game/EggLastMechAIState.cpp in the order they are declared here. Each has one instance,
 * constructed on first use by Instance (name inferred, as for the enemy AI states). GetId returns
 * the state's number (values from the code; EggLastMech::IsPlayingHalfHealthEvent tests for Event's
 * 4). The boss changes state through ChangeState; the argument it passes is described at
 * EggLastMechAIStateBase::Enter. Behaviour descriptions come from the code; the meanings of the
 * motion, sound and camera numbers are not known. */

/* Does nothing. The boss's state machine starts with it as its current and previous state. */
class Nop : public EggLastMechAIStateBase {
  public:
    static Nop *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 0;
    }
};
CHECK_SIZEOF(Nop, 0x4);

/* Locks the state machine (LockStateMachine) and waits until the boss has stopped (IsStopped),
 * then changes to Event with its own argument, the event to play. */
class EventStart : public EggLastMechAIStateBase {
  public:
    static EventStart *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 3;
    }

    /* 0x4 */ EventId m_event;
};
CHECK_SIZEOF(EventStart, 0x8);

/* Plays event arg of the event table in Game/EggLastMechAIState.cpp: a motion, a camera motion,
 * a sound and a message, then the follow-up the event asks for. The state machine is locked while
 * it runs. */
class Event : public EggLastMechAIStateBase {
  public:
    static Event *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 4;
    }

    /* The original's instance is 8 bytes (USA (GUPE8P) .sbss 0x805F0998), but nothing in this
     * file reads or writes the bytes after the vtable pointer, so their type is not known. */
    /* 0x4 */ u8 field_0x4[0x8 - 0x4];
};
CHECK_SIZEOF(Event, 0x8);

/* The first state. Locks the state machine until the running stage action is StageAction::Play,
 * then shows the boss's name card and changes to Event with EVENT_START. */
class Start : public EggLastMechAIStateBase {
  public:
    static Start *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 1;
    }
};
CHECK_SIZEOF(Start, 0x4);

/* Waits for the time at the address that arg holds, or 1 when arg is 0, then changes to Flee. */
class Idle : public EggLastMechAIStateBase {
  public:
    static Idle *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 2;
    }
};
CHECK_SIZEOF(Idle, 0x4);

/* Moves the boss toward the destination that PathNavigator::SampleNextPoint gives for a random 8
 * to 12 time units, then stops the first switch that still spins for the boss's side
 * (SlotManager::SelectSlot) and either keeps fleeing or brakes into Idle. */
class Flee : public EggLastMechAIStateBase {
  public:
    static Flee *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 5;
    }
};
CHECK_SIZEOF(Flee, 0x4);

/* Chases the destination that PathNavigator gives toward the player for 10 time units at speed
 * 800 (SpawnBomb every 0.6 of them while more than 1 is left), then brakes into Idle. */
class Pursuit : public EggLastMechAIStateBase {
  public:
    static Pursuit *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 6;
    }

    /* The boss's speed (EnemyCharInfo::field_0xAC) before Enter set it, restored by Exit (name
     * inferred). */
    /* 0x4 */ float m_savedSpeed;
    /* Counts down to the next SpawnBomb call (name inferred). */
    /* 0x8 */ float m_bombTimer;
};
CHECK_SIZEOF(Pursuit, 0xC);

/* Plays the braking motion until the boss has stopped (IsStopped), then changes to the state
 * whose pointer arg holds. */
class Brake : public EggLastMechAIStateBase {
  public:
    static Brake *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 15;
    }

    /* 0x4 */ EggLastMechAIStateBase *m_next;
};
CHECK_SIZEOF(Brake, 0x8);

/* The reaction states, which the boss enters through Brake (EggLastMech::StartReactionState). */

/* Fires (EGGLASTBOSS_FEVERMSLNOCAM, SE_ZF060_MISSILEFEVER1) once the boss has stopped, then changes
 * to Idle, waiting 2.5 time units when the reaction's side is SLOT_SIDE_PLAYER
 * (SlotResult::m_side). */
class FeverMissile : public EggLastMechAIStateBase {
  public:
    static FeverMissile *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 7;
    }
};
CHECK_SIZEOF(FeverMissile, 0x4);

/* Drops the bomb (EGGLASTBOSS_FEVERBOMBNOCAM) once the boss has stopped, then changes to
 * FeverBombFailed when the reaction's side is SLOT_SIDE_PLAYER and to Pursuit otherwise. */
class FeverBomb : public EggLastMechAIStateBase {
  public:
    static FeverBomb *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 8;
    }
};
CHECK_SIZEOF(FeverBomb, 0x4);

/* Four steps with the motions EGGLASTBOSS_FEVERBOMBFAILEDA, B and C, SE_ZF055_DAMAGE2 and
 * SpawnBomb, then Idle. */
class FeverBombFailed : public EggLastMechAIStateBase {
  public:
    static FeverBombFailed *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 9;
    }
};
CHECK_SIZEOF(FeverBombFailed, 0x4);

/* Plays EGGLASTBOSS_FEVEROTHERNOCAM; at its end, wakes the objects near the player
 * (WakeNearbyObjects) and plays SE_ZF064_PAWNFEVER2 if the player still exists, then changes to
 * Idle. */
class FeverPawn : public EggLastMechAIStateBase {
  public:
    static FeverPawn *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 10;
    }
};
CHECK_SIZEOF(FeverPawn, 0x4);

/* Plays EGGLASTBOSS_FEVEROTHERNOCAM and SE_ZF067_SHADOWFEVER; at the motion's end, calls
 * FillDarkGauge and changes to Idle. */
class FeverShadow : public EggLastMechAIStateBase {
  public:
    static FeverShadow *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 11;
    }
};
CHECK_SIZEOF(FeverShadow, 0x4);

/* Plays EGGLASTBOSS_FEVEROTHERNOCAM; at its end, calls SpawnFeverRings if the player still exists,
 * then changes to Idle. */
class FeverRing : public EggLastMechAIStateBase {
  public:
    static FeverRing *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 12;
    }
};
CHECK_SIZEOF(FeverRing, 0x4);

/* Waits 1 time unit, wakes the objects of the player's cell (SetControl::Wakeup), then changes to
 * Flee. */
class BreakTime : public EggLastMechAIStateBase {
  public:
    static BreakTime *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 13;
    }
};
CHECK_SIZEOF(BreakTime, 0x4);

/* The boss is defeated (EggLastMech::CheckDefeated): plays EVENT_END, then waits until the camera
 * motion has less than 180 frames (3 seconds, at 60 frames per second) left, calls
 * EggLastMechSlotDisp2D::UnloadProject and requests StageAction::Goal. */
class End : public EggLastMechAIStateBase {
  public:
    static End *Instance();
    virtual void Enter(EggLastMech *mech, std::intptr_t arg);
    virtual void Execute(EggLastMech *mech);
    virtual void Exit(EggLastMech *mech);
    virtual int GetId() {
        return 14;
    }
};
CHECK_SIZEOF(End, 0x4);

} // namespace AIState
} // namespace EggLastMech

#endif
