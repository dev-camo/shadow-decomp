/* NpcControlSonicType.cpp (filename from RTTI
 * "@unnamed@NpcControlSonicType_cpp@::NpcSonicType", "AttackJump", "WatchJump"). The control Npc of
 * the NPCs that run, and the tasks that let them jump. The first out-of-line copies of the float
 * clamp, min and max helpers are here too.
 *
 * Nothing here uses PlayerEffect.h. The original includes it, and ahead of NpcManage.h:
 * the static pointers to the instances of NpcManager and UnkObject_800A26E0 are in this file's
 * .sbss (USA (GUPE8P) 0x805EE30C and 0x805EE310), and the compiler emits such pointers in reverse
 * order of the classes. */
#include "Game/Player/Npc/NpcControlSonicType.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/Npc/NpcManage.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerController.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerHistory.h"
#include "Game/Player/PlayerInput.h"
#include "Game/Player/PlayerTargetBase.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Common/Target.h"
#include "Game/System/Task.h"
#include "Game/GameState/GameState.h"
#include "Game/Player/Npc/HideDistantNpc.h"
#include "Game/Math/Random.h"
#include "Game/Mission/EnemyMissionQuery.h"
#include "Game/Player/PlayerKind.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"
#include <cmath>
#include <vector>

using Player::EndJumpCommand;
using Player::HomingAttackCommand;
using Player::PlayerBase;
using Player::StartAttackCommand;
using Player::StartJumpCommand;
using Player::Control::ControlBase;
using Player::Control::InitializeArgs;
using Player::Npc::Npc;

namespace {

/* How long a target of one kind has been near the NPC, between 0 and 1 seconds (name inferred). It
 * is a class: the vector of these calls its fill (USA (GUPE8P) 0x8007097C) and copy-backward
 * (0x8007099C) helpers out of line from insert, and a vector of plain float expands both. The PS2
 * release (SLUS-21261) keeps the constructor (0x4A0CA0), which takes no argument and stores 0.
 * Matching workaround: Subtract and Add are inferred, no build has a copy of them. A literal that
 * is passed by reference is an object of its own in .sdata, created where the compiler reads it.
 * The 1.0f of the one call of Min (0x805E3EE0) and one 0.0f for both calls of Max (0x805E3EE4)
 * stand in front of the pointer to NpcSonicType's name (0x805E3EE8), so they belong to inline
 * functions that stand before its definition, in reverse order as for all functions defined in a
 * class. Literals in the callers would stand behind the pointer, one for each call, and a float
 * variable with the value 0 is in .sbss. Revisit if the original class is identified. */
class TargetTimer {
  public:
    TargetTimer() : m_value(0.0f) {}

    void Subtract(float time) {
        m_value -= time;
        m_value = Max(m_value, 0.0f);
    }

    void Add(float time) {
        m_value += time;
        m_value = Min(m_value, 1.0f);
    }

    /* 0x0 */ float m_value;
};
CHECK_SIZEOF(TargetTimer, 0x4);

/* One timer for each kind of target (names inferred). */
class TargetTimerList {
  public:
    TargetTimerList();
    ~TargetTimerList();

    void AddZeros(int count);
    TargetTimer &operator[](int index);
    float UnkDeadStripped_8006FA70(int index);

    /* 0x0 */ std::vector<TargetTimer> m_data;
};
CHECK_SIZEOF(TargetTimerList, 0xC);

/* WatchJump (class name from RTTI, with Task as its only base): lets the NPC jump after delay
 * seconds, and lets it hold the jump as long as target, the player that it follows, does. Without a
 * target the NPC holds the jump until it lands. The task is a child of the NPC's controller. Member
 * names are inferred. */
class WatchJump : public Task {
  public:
    enum State { STATE_WAIT, STATE_JUMP };

    WatchJump(const boost::shared_ptr<Npc> &npc, const boost::weak_ptr<PlayerBase> &target,
              float delay);
    virtual ~WatchJump();
    virtual void Update(float dt);

    /* 0x28 */ boost::shared_ptr<Npc> m_npc;
    /* 0x30 */ boost::weak_ptr<PlayerBase> m_target;
    /* 0x38 */ float m_delay;
    /* 0x3C */ float m_holdTime;
    /* 0x40 */ bool m_watching;
    /* 0x44 */ int m_state; /* a State */
};
CHECK_SIZEOF(WatchJump, 0x48);

WatchJump::WatchJump(const boost::shared_ptr<Npc> &npc, const boost::weak_ptr<PlayerBase> &target,
                     float delay)
    : Task(npc->m_controller), m_npc(npc), m_target(target), m_delay(delay) {
    m_name = "WatchJump";
    m_holdTime = 0.0f;
    m_watching = true;
    m_state = STATE_WAIT;
}

WatchJump::~WatchJump() {}

void WatchJump::Update(float dt) {
    boost::shared_ptr<PlayerBase> target = m_target.lock();
    if (target) {
        Player::PlayerInput *input = target->GetInput();
        if (m_watching) {
            if (input->m_buttons & Player::PlayerInput::BUTTON_JUMP) {
                m_holdTime += dt;
            } else {
                m_watching = false;
            }
        }
    } else {
        m_holdTime = 1.0f + dt;
    }

    switch (m_state) {
    case STATE_WAIT:
        m_delay -= dt;
        if (m_delay <= 0.0f) {
            m_delay = 0.0f;
            if (m_npc->m_abilities.Test(Player::PlayerAbility::Jump)) {
                m_npc->ReceiveCommand(new StartJumpCommand(4));
                m_state++;
            } else {
                Finish();
            }
        }
        break;
    case STATE_JUMP:
        m_holdTime -= dt;
        if (m_holdTime <= 0.0f) {
            m_holdTime = 0.0f;
            m_npc->ReceiveCommand(new EndJumpCommand(4));
            Finish();
        }
        if (m_npc->m_status.Test(Player::PlayerStatus::OnGround)) {
            Finish();
        }
        break;
    }
}

/* AttackJump (class name from RTTI, with Task as its only base): lets the NPC attack target with a
 * jump. It starts with a StartJumpCommand unless homing is set and the NPC has the ability
 * HomingAttack already. When the NPC falls, the task sends a HomingAttackCommand if homing is set,
 * and ends. With a time that is not negative it ends after this time and lets go of the jump. It
 * also ends when the target is lost. While it exists, *ownerSlot points to it. The task is a child
 * of the controller of the NPC. Member names are inferred. */
class AttackJump : public Task {
  public:
    AttackJump(AttackJump **ownerSlot, const boost::shared_ptr<Npc> &npc,
               const boost::weak_ptr<Target> &target, float time, bool homing);
    virtual ~AttackJump();
    virtual void Update(float dt);

    /* 0x28 */ AttackJump **m_ownerSlot;
    /* 0x2C */ boost::shared_ptr<Npc> m_npc;
    /* 0x34 */ boost::weak_ptr<Target> m_target;
    /* 0x3C */ float m_timer;
    /* 0x40 */ bool m_homing;
    /* 0x44 */ int m_state; /* always 0, nothing reads it */
};
CHECK_SIZEOF(AttackJump, 0x48);

AttackJump::AttackJump(AttackJump **ownerSlot, const boost::shared_ptr<Npc> &npc,
                       const boost::weak_ptr<Target> &target, float time, bool homing)
    : Task(npc->m_controller), m_ownerSlot(ownerSlot), m_npc(npc), m_target(target), m_timer(time),
      m_homing(homing) {
    m_name = "AttackJump";
    if (m_ownerSlot) {
        *m_ownerSlot = this;
    }
    m_state = 0;
    if (!m_npc->m_abilities.Test(Player::PlayerAbility::HomingAttack) || !m_homing) {
        if (m_npc->m_abilities.Test(Player::PlayerAbility::Jump)) {
            m_npc->ReceiveCommand(new StartJumpCommand(4));
        } else {
            Finish();
        }
    }
}

AttackJump::~AttackJump() {
    if (m_ownerSlot) {
        *m_ownerSlot = NULL;
    }
}

void AttackJump::Update(float dt) {
    if (!Target::IsEnabled(m_target)) {
        Finish();
        return;
    }
    if (m_timer >= 0.0f) {
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_npc->ReceiveCommand(new EndJumpCommand(4));
            Finish();
            return;
        }
    }
    if (IsPlayerFalling(m_npc)) {
        if (m_homing) {
            m_npc->ReceiveCommand(new HomingAttackCommand(m_target, 4));
        }
        Finish();
    }
}

TargetTimerList::TargetTimerList() {
    m_data.reserve(20);
}

TargetTimerList::~TargetTimerList() {}

void TargetTimerList::AddZeros(int count) {
    while (count-- > 0) {
        m_data.push_back(TargetTimer());
    }
}

TargetTimer &TargetTimerList::operator[](int index) {
    return m_data[index];
}

/* Matching workaround: stands in for a function that the linker removed. The copy of the vector's
 * operator[] (USA (GUPE8P) 0x8006FA70) stands behind NpcSonicType's constructor, which does not
 * call it, and ahead of the list's operator[], which does. The compiler puts the copy of an inline
 * function behind the first function that calls it, and it generates a file's last function first,
 * so a function defined here called the vector's operator[]. The PS2 release (SLUS-21261) has the
 * same order (0x4A0BD0). That it was a member of the list is inferred, and what it did is not
 * known. Revisit if a build that keeps it turns up. */
float TargetTimerList::UnkDeadStripped_8006FA70(int index) {
    return m_data[index].m_value;
}

/* NpcSonicType (class name from RTTI, with Player::Control::ControlBase as its only base): the
 * control Npc of the NPCs that run. An active NPC follows its player and attacks enemies on the
 * way; an NPC that is not active stays at its start position. The names of the members and
 * functions are inferred.
 *
 * The control does not check that the player is a Player::Npc::Npc and that its m_target is set.
 * The constructor leaves m_state, m_point and m_startPosition to Initialize. */
class NpcSonicType : public ControlBase {
  public:
    enum State {
        STATE_WAIT,
        STATE_ATTACK, /* from the start of an attack until the NPC stands or runs again */
        STATE_MOVE,   /* on the way to m_point */
        STATE_RUN     /* runs along with the player */
    };

    enum TargetKind { TARGET_NONE, TARGET_ENEMY, TARGET_OBJECT, TARGET_KIND_COUNT };

    /* The bits of m_flags. */
    enum Flag {
        FLAG_TURNING = 0,      /* turns to the player (TurnToPlayer) */
        FLAG_MAKE_ROOM = 1,    /* walks away from a player that came too close */
        FLAG_ENEMY_NEAR = 2,   /* the nearest target is an enemy in reach (TARGET_ENEMY) */
        FLAG_GROUND_ATTACK = 3 /* the next attack is one from the ground, not a jump */
    };

    NpcSonicType(const boost::shared_ptr<PlayerBase> &player);
    virtual ~NpcSonicType();
    virtual void Initialize(Player::Control::Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Player::Control::Type::Id nextId);
    /* Does nothing while the NPC is too far away (HideDistantNpc) or the stage is stopped. When the
     * NPC is active and its own pad is in use, changes to the control UserInput. */
    virtual void Update(float dt);

    /* Decides of which kind the target nearest to the NPC is from its flags.
     * - TARGET_OBJECT: a ring or an item box within 50 units, or a place of the Hero or Dark
     *   mission within its own range.
     * - TARGET_ENEMY: a target of one of the three groups of enemies within 100 units. Maria
     *   attacks no enemies, and no NPC attacks while NpcManager::m_canAttack is clear or when its
     *   mission has one enemy left (GetRemainingEnemyCount).
     *
     * The timer of this kind goes up and the others go down. After one second the target becomes
     * m_target. All timers go down while there is no nearest target and in STATE_RUN. */
    void UpdateTarget(float dt);
    void DecreaseTimers(float dt);
    /* For an active NPC: when its player jumps, lets it jump too, 0.05 seconds later in STATE_RUN
     * and 0.5 seconds later in STATE_MOVE. Changes to STATE_RUN when the player has the status bit
     * FastRun and there is no m_target. */
    void WatchPlayer(float dt);
    /* Sets m_point: the position of m_target, or without one a point beside the player, or the
     * start position when the NPC is not active. */
    void UpdateTargetPoint();
    /* Sets the state with one of the three functions below. */
    void UpdateState(float dt);
    /* With an m_target: goes there, and attacks it while FLAG_ENEMY_NEAR is set. Gives the target
     * up when the timer of its kind has run out. */
    void UpdateStateWithTarget(float dt);
    /* Without one, for an active NPC: starts to move when the player is more than 40 or less than
     * 15 units away, and turns to the player while it waits. Ends STATE_RUN when the square of the
     * player's input vector is below 0.9. */
    void UpdateStateActive(float dt);
    /* Without one, for an NPC that is not active: goes back to its start position when it is more
     * than 40 units away. */
    void UpdateStateInactive(float dt);
    /* Sends the commands that move the NPC in the current state. */
    void SendCommands(float dt);
    /* Moves on towards m_point unless an AttackJump is running. */
    void UpdateAttack(float dt);
    /* Steers the NPC to m_point, more slowly when it is less than 40 units away. */
    void MoveToPoint();
    /* While the player is ahead, the NPC gets the acceleration of the player when both are on the
     * ground, else the input of the player. On the ground, but not in a loop, it is also pulled to
     * m_point. */
    void RunWithPlayer(float dt);
    /* Turns a waiting NPC to the player when it looks more than about 70 degrees past it, unless it
     * has its back to the player and both look the same way. */
    void TurnToPlayer(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;

    /* 0x14 */ TargetTimerList m_timers; /* by TargetKind */
    /* 0x20 */ TargetKind m_targetKind;  /* of m_target */
    /* 0x24 */ boost::weak_ptr<Target> m_target;
    /* 0x2C */ boost::shared_ptr<Npc> m_npc;
    /* 0x34 */ BitSet32 m_flags;
    /* 0x38 */ State m_state;
    /* 0x3C */ AttackJump *m_attackJump;
    /* 0x40 */ Vector3 m_point; /* where the NPC wants to go */
    /* 0x4C */ Vector3 m_startPosition;
};
CHECK_SIZEOF_GC(NpcSonicType, 0x58);
CHECK_SIZEOF_PS2(NpcSonicType, 0x60);

const char *NpcSonicType::s_name = "NpcSonicType";

NpcSonicType::NpcSonicType(const boost::shared_ptr<PlayerBase> &player)
    : ControlBase(player, s_name, Player::Control::Type::Npc) {
    m_npc = boost::dynamic_pointer_cast<Npc>(m_player);
    m_timers.AddZeros(TARGET_KIND_COUNT);
    m_targetKind = TARGET_NONE;
    m_attackJump = NULL;
}

NpcSonicType::~NpcSonicType() {
    if (m_attackJump) {
        m_attackJump->m_ownerSlot = NULL;
        m_attackJump->Finish();
    }
}

void NpcSonicType::Initialize(Player::Control::Type::Id, const InitializeArgs &) {
    m_point = m_player->m_position;
    m_startPosition = m_player->m_position;
    m_flags.Clear();
    m_state = STATE_WAIT;
}

void NpcSonicType::Finalize(Player::Control::Type::Id) {}

void NpcSonicType::Update(float dt) {
    if (HideDistantNpc(m_npc->m_self, m_startPosition)) {
        return;
    }
    if (g_gameState.currentStage.IsStopped()) {
        return;
    }
    if (m_npc->IsActive() && m_npc->GetInput()->GetIdleTime() == 0.0f) {
        InitializeArgs args(Player::Control::Type::UserInput);
        m_npc->m_controller->ChangeControl(args);
        return;
    }
    UpdateTarget(dt);
    WatchPlayer(dt);
    UpdateTargetPoint();
    UpdateState(dt);
    SendCommands(dt);
    NpcManager::Instance()->SetCanAttack(true);
}

void NpcSonicType::UpdateTarget(float dt) {
    boost::shared_ptr<Target> target = m_npc->m_target->GetNearestTarget().lock();
    m_flags.Reset(FLAG_ENEMY_NEAR);
    if (target && m_state != STATE_RUN) {
        TargetKind kind = TARGET_NONE;
        u32 flags = target->m_flags;
        if (flags & (Target::Status::LightDash | Target::Status::ItemBox)) {
            if (DistanceSquared(target->GetClosestPoint(&m_npc->m_position), m_npc->m_position) <
                2500.0f) {
                kind = TARGET_OBJECT;
            }
        } else if (flags & (Target::Status::HeroMission | Target::Status::DarkMission)) {
            float distSq =
                DistanceSquared(target->GetClosestPoint(&m_npc->m_position), m_npc->m_position);
            float radius = target->m_range;
            if (distSq < radius * radius) {
                kind = TARGET_OBJECT;
            }
        } else if (flags & (Target::Status::GroupGun | Target::Status::GroupBk |
                            Target::Status::GroupEgg)) {
            if (m_npc->m_character != CHARACTER_MARIA && NpcManager::Instance()->m_canAttack &&
                GetRemainingEnemyCount(m_npc->GetMissionType()) != 1) {
                if (DistanceSquared(target->GetClosestPoint(&m_npc->m_position),
                                    m_npc->m_position) < 10000.0f) {
                    kind = TARGET_ENEMY;
                    m_flags.Set(FLAG_ENEMY_NEAR);
                }
            }
        }

        for (int i = 0; i < TARGET_KIND_COUNT; i++) {
            if (i != kind) {
                m_timers[i].Subtract(dt);
            }
        }
        if (kind != TARGET_NONE) {
            TargetTimer &timer = m_timers[kind];
            timer.Add(dt);
            if (timer.m_value >= 1.0f) {
                m_target = target;
                m_targetKind = kind;
            }
        }
    } else {
        DecreaseTimers(dt);
    }
}

void NpcSonicType::DecreaseTimers(float dt) {
    for (int i = 0; i < TARGET_KIND_COUNT; i++) {
        m_timers[i].Subtract(dt);
    }
}

void NpcSonicType::WatchPlayer(float) {
    boost::shared_ptr<PlayerBase> player = m_npc->GetFollowTarget().lock();
    if (m_npc->IsActive() && player) {
        Player::PlayerHistoryRecord *current = player->m_history->GetRecord(0);
        Player::PlayerHistoryRecord *previous = player->m_history->GetRecord(1);
        if (current->status.Test(Player::PlayerStatus::Jump) &&
            !previous->status.Test(Player::PlayerStatus::Jump)) {
            float delay;
            switch (m_state) {
            case STATE_MOVE:
                delay = 0.5f;
                break;
            case STATE_RUN:
                delay = 0.05f;
                break;
            default:
                delay = -1.0f;
                break;
            }
            if (delay >= 0.0f) {
                new WatchJump(m_npc, player, delay);
            }
        }
        if (!Target::IsEnabled(m_target) && player->m_status.Test(Player::PlayerStatus::FastRun)) {
            m_state = STATE_RUN;
        }
    }
}

void NpcSonicType::UpdateTargetPoint() {
    if (Target::IsEnabled(m_target)) {
        m_point = m_target.lock()->GetClosestPoint(&m_npc->m_position);
    } else if (m_npc->IsActive()) {
        boost::shared_ptr<PlayerBase> player = m_npc->GetFollowTarget().lock();
        if (!player) {
            return;
        }
        Vector3 up(player->GetUp());
        Vector3 forward(player->GetForward());
        Vector3 right(Cross(forward, up).Normalized());
        Vector3 base(player->m_position + up * 0.0f);
        if (Dot(right, m_npc->m_position - player->m_position) >= 0.0f) {
            base += right * 10.0f;
        } else {
            base -= right * 10.0f;
        }

        Vector3 offset(m_point - base);
        float height = Dot(offset, up);
        if (height < 0.0f) {
            offset -= up * height;
        } else if (height > MetersToUnits(1.0f)) {
            offset -= up * (height - MetersToUnits(1.0f));
        }

        if (offset.LengthSquared() > 625.0f) {
            offset = offset.Normalized() * 25.0f;
        }
        m_point = base + offset;

        offset = m_point - player->m_position;
        if (offset.LengthSquared() < 400.0f) {
            offset = offset.Normalized() * 20.0f;
            m_point = player->m_position + offset;
        }
    } else {
        m_point = m_startPosition;
    }
}

void NpcSonicType::UpdateState(float dt) {
    if (Target::IsEnabled(m_target)) {
        UpdateStateWithTarget(dt);
    } else if (m_npc->IsActive()) {
        UpdateStateActive(dt);
    } else {
        UpdateStateInactive(dt);
    }
}

void NpcSonicType::UpdateStateWithTarget(float) {
    Vector3 offset(m_point - m_npc->m_position);
    Vector3 horizontal, vertical;
    SplitVector(&vertical, &horizontal, offset, m_npc->GetUp());
    float distance = offset.Length();
    float horizontalDistance = horizontal.Length();
    float verticalDistance = vertical.Length();

    if (m_timers[m_targetKind].m_value <= 0.0f) {
        m_state = STATE_WAIT;
        m_targetKind = TARGET_NONE;
        m_target.reset();
        return;
    }

    switch (m_state) {
    case STATE_WAIT:
        if (distance > 1.0f) {
            m_state = STATE_MOVE;
        }
        break;
    case STATE_ATTACK:
        if (m_attackJump) {
            break;
        }
        if (m_npc->m_abilities.Test(Player::PlayerAbility::HomingAttack) &&
            g_characterTable[m_npc->GetCharacter()].hasHomingAttack) {
            new AttackJump(&m_attackJump, m_npc, m_target, -1.0f, true);
        }
        if (m_npc->m_executer->IsBehavior(Player::Behavior::Type::Ground) ||
            m_npc->m_executer->IsBehavior(Player::Behavior::Type::Landing) ||
            m_npc->m_executer->IsBehavior(Player::Behavior::Type::Idle)) {
            if (m_npc->GetCharacter() == CHARACTER_MARIA || RandomFloat() < 0.5f) {
                m_flags.Set(FLAG_GROUND_ATTACK);
            } else {
                m_flags.Reset(FLAG_GROUND_ATTACK);
            }
            m_state = STATE_MOVE;
        }
        break;
    case STATE_MOVE:
        if (m_flags.Test(FLAG_ENEMY_NEAR)) {
            if (horizontalDistance < 70.0f &&
                g_characterTable[m_npc->GetCharacter()].hasHomingAttack) {
                new AttackJump(&m_attackJump, m_npc, m_target, -1.0f, true);
                m_state = STATE_ATTACK;
            } else if (m_flags.Test(FLAG_GROUND_ATTACK)) {
                if (m_npc->m_status.Test(Player::PlayerStatus::OnGround)) {
                    if (verticalDistance >= 20.0f) {
                        m_flags.Reset(FLAG_GROUND_ATTACK);
                    } else if (horizontalDistance < 30.0f) {
                        m_npc->ReceiveCommand(new StartAttackCommand(4));
                        m_state = STATE_ATTACK;
                    }
                }
            } else if (horizontalDistance < 30.0f) {
                float time = 0.25f * (verticalDistance / 20.0f);
                new AttackJump(&m_attackJump, m_npc, m_target, time, false);
                m_state = STATE_ATTACK;
            }
        } else if (horizontalDistance < 1.0f) {
            if (verticalDistance > 10.0f) {
                new WatchJump(m_npc, boost::weak_ptr<PlayerBase>(), 0.0f);
            }
            m_state = STATE_WAIT;
        }
        break;
    case STATE_RUN:
    default:
        m_state = STATE_WAIT;
        break;
    }
}

void NpcSonicType::UpdateStateActive(float) {
    boost::shared_ptr<PlayerBase> player = m_npc->GetFollowTarget().lock();
    if (!player) {
        return;
    }
    switch (m_state) {
    case STATE_WAIT: {
        Vector3 offset(player->m_position - m_npc->m_position);
        SplitVector(NULL, &offset, offset, m_npc->GetUp());
        float distance = offset.Length();
        if (distance > 40.0f) {
            m_state = STATE_MOVE;
        }
        if (distance < 15.0f) {
            m_state = STATE_MOVE;
            m_flags.Set(FLAG_MAKE_ROOM);
        }
        TurnToPlayer(player);
        break;
    }
    case STATE_ATTACK:
        m_state = STATE_WAIT;
        break;
    case STATE_MOVE: {
        Vector3 offset(m_point - m_npc->m_position);
        Vector3 vertical;
        SplitVector(&vertical, &offset, offset, m_npc->GetUp());
        float distance = offset.Length();
        if (m_flags.Test(FLAG_MAKE_ROOM)) {
            if (distance < 1.0f) {
                m_flags.Reset(FLAG_MAKE_ROOM);
            }
        } else if (distance < 5.0f && distance > 0.0f) {
            m_state = STATE_WAIT;
        }
        break;
    }
    case STATE_RUN:
    default:
        if (player->m_history->GetRecord(0)->inputVector.LengthSquared() < 0.9f) {
            m_state = STATE_MOVE;
        }
        break;
    }
}

void NpcSonicType::UpdateStateInactive(float) {
    Vector3 offset(m_point - m_npc->m_position);
    SplitVector(NULL, &offset, offset, m_npc->GetUp());
    float distance = offset.Length();
    switch (m_state) {
    case STATE_WAIT:
        if (distance > 40.0f) {
            m_state = STATE_MOVE;
        }
        break;
    case STATE_MOVE:
        if (distance < 1.0f) {
            m_state = STATE_WAIT;
        }
        break;
    case STATE_ATTACK:
    case STATE_RUN:
    default:
        m_state = STATE_WAIT;
        break;
    }
}

void NpcSonicType::SendCommands(float dt) {
    switch (m_state) {
    case STATE_WAIT:
        break;
    case STATE_ATTACK:
        UpdateAttack(dt);
        break;
    case STATE_MOVE:
        MoveToPoint();
        break;
    case STATE_RUN:
        RunWithPlayer(dt);
        break;
    }
}

void NpcSonicType::UpdateAttack(float dt) {
    if (m_npc && !m_attackJump) {
        MoveToPoint();
    }
}

void NpcSonicType::MoveToPoint() {
    if (m_npc) {
        Vector3 direction(m_point - m_npc->m_position);
        SplitVector(NULL, &direction, direction, m_npc->GetUp());
        float distance = direction.Length();
        direction.Normalize();
        if (distance < 40.0f) {
            direction *= distance / 40.0f;
        }
        float minLength = 0.152344f;
        if (m_npc->m_status.Test(Player::PlayerStatus::OnGround)) {
            if (m_flags.Test(FLAG_ENEMY_NEAR)) {
                minLength = 1.0f;
            } else if (Target::IsEnabled(m_target)) {
                minLength = 0.85f;
            }
        }
        if (direction.LengthSquared() < minLength * minLength) {
            direction = direction.Normalized() * minLength;
        }
        m_npc->ReceiveCommand(new AccelerateInputCommand(direction, 4));
    }
}

void NpcSonicType::RunWithPlayer(float dt) {
    boost::shared_ptr<PlayerBase> player = m_npc->GetFollowTarget().lock();
    if (!m_npc->IsHidden() && player) {
        Vector3 offset(player->m_position - m_npc->m_position);
        float dot = Dot(player->GetForward(), offset.Normalized());
        if (dot > 0.26f) {
            float t = (dot - 0.26f) / 0.74f;
            t += 0.5f;
            t = Clamp(t, 0.0f, 1.0f);
            t = powf(t, 0.5f);

            Player::PlayerHistoryRecord *record = player->m_history->GetRecord(0);
            if (m_npc->m_status.Test(Player::PlayerStatus::OnGround) &&
                record->status.Test(Player::PlayerStatus::OnGround)) {
                Vector3 acceleration(record->acceleration - player->m_gravity);
                acceleration *= t;
                m_npc->ReceiveCommand(new AccelerateCommand(acceleration, 4));
                TurnToDirection(m_npc, acceleration.Normalized(), 10.0f * dt);
            } else {
                m_npc->ReceiveCommand(new AccelerateInputCommand(record->inputVector, 4));
            }
            if (m_npc->m_status.Test(Player::PlayerStatus::OnGround) &&
                !m_npc->m_touchFlags.Test(Player::PlayerTouch::Loop)) {
                Vector3 pull(m_point - m_npc->m_position);
                SplitVector(NULL, &pull, pull, m_npc->GetUp());
                m_npc->ReceiveCommand(new AccelerateCommand(pull * 25.0f, 4));
            }
        }
    }
}

void NpcSonicType::TurnToPlayer(const boost::shared_ptr<PlayerBase> &player) {
    if (!m_npc->IsHidden() && player) {
        Vector3 direction((player->m_position - m_npc->m_position).Normalized());
        Vector3 playerForward(player->GetForward());
        Vector3 npcForward(m_npc->GetForward());
        float dot = Dot(direction, m_npc->GetForward());
        if (dot < 0.342f) {
            m_flags.Set(FLAG_TURNING);
        } else if (dot > 0.996f) {
            m_flags.Reset(FLAG_TURNING);
        }
        if (Dot(npcForward, direction) < 0.0f && Dot(npcForward, playerForward) >= 0.0f) {
            m_flags.Reset(FLAG_TURNING);
        }
        if (m_flags.Test(FLAG_TURNING)) {
            Vector3 input(direction * 0.1f);
            m_npc->ReceiveCommand(new AccelerateInputCommand(input, 4));
        }
    }
}

} // namespace

namespace Player {
namespace Npc {
namespace SonicType {

Control::ControlBase *CreateControl(const boost::shared_ptr<PlayerBase> &player) {
    return new NpcSonicType(player);
}

} // namespace SonicType
} // namespace Npc
} // namespace Player
