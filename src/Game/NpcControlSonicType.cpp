/* Game/NpcControlSonicType.cpp (filename from RTTI
 * "@unnamed@NpcControlSonicType_cpp@::NpcSonicType", "AttackJump", "WatchJump"). Implements the
 * Sonic-style NPC control (follow, target acquisition, jump-and-attack helpers) and the float
 * clamp/min/max helpers whose first out-of-line copies land here.
 *
 * Nothing here uses Game/PlayerEffect.h. The original includes it, and ahead of Game/NpcManage.h:
 * the static pointers to the instances of NpcManager and UnkObject_800A26E0 are in this file's
 * .sbss (USA (GUPE8P) 0x805EE30C and 0x805EE310), and the compiler emits such pointers in reverse
 * order of the classes. */
#include "Game/NpcControlSonicType.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/Npc.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerEffect.h"
#include "Game/NpcManage.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerControlCommands.h"
#include "Game/PlayerController.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerHistory.h"
#include "Game/PlayerInput.h"
#include "Game/PlayerTargetBase.h"
#include "Game/PlayerUtility.h"
#include "Game/Target.h"
#include "Game/Task.h"
#include "Game/GameState.h"
#include "Game/HideDistantNpc.h"
#include "Game/fn_8020D1E8.h"
#include "Game/fn_802285A0.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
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

/* A time between 0 and 1 (placeholder name; UnkFloatList_8006FC34 holds them). It is a class: the
 * vector of these calls its fill (USA (GUPE8P) 0x8007097C) and copy-backward (0x8007099C) helpers
 * out of line from insert, and a vector of plain float expands both. The PS2 release (SLUS-21261)
 * keeps the constructor (0x4A0CA0), which takes no argument and stores 0.
 * Matching workaround: Subtract and Add are inferred, no build has a copy of them. A literal that
 * is passed by reference is an object of its own in .sdata, created where the compiler reads it.
 * The 1.0f of the one call of Min (0x805E3EE0) and one 0.0f for both calls of Max (0x805E3EE4)
 * stand in front of the pointer to NpcSonicType's name (0x805E3EE8), so they belong to inline
 * functions that stand before its definition, in reverse order as for all functions defined in a
 * class. Literals in the callers would stand behind the pointer, one for each call, and a float
 * variable with the value 0 is in .sbss. Revisit if the original class is identified. */
class UnkFloat_8006FC34 {
  public:
    UnkFloat_8006FC34() : m_value(0.0f) {}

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
CHECK_SIZEOF(UnkFloat_8006FC34, 0x4);

/* Placeholder wrapper around a vector of times (AddZeros and m_data names inferred from body). */
class UnkFloatList_8006FC34 {
  public:
    UnkFloatList_8006FC34();
    ~UnkFloatList_8006FC34();

    void AddZeros(int count);
    UnkFloat_8006FC34 &operator[](int index);
    float UnkDeadStripped_8006FA70(int index);

    /* 0x0 */ std::vector<UnkFloat_8006FC34> m_data;
};
CHECK_SIZEOF(UnkFloatList_8006FC34, 0xC);

/* Self-owning child Task attached to npc->m_controller that mirrors a followed player's jump hold
 * duration and deletes itself via m_flags |= 1 (requires non-null npc; member names inferred). */
class WatchJump : public Task {
  public:
    WatchJump(const boost::shared_ptr<Npc> &npc, const boost::weak_ptr<PlayerBase> &target,
              float delay);
    virtual ~WatchJump();
    virtual void Update(float dt);

    /* 0x28 */ boost::shared_ptr<Npc> m_npc;
    /* 0x30 */ boost::weak_ptr<PlayerBase> m_target;
    /* 0x38 */ float m_delay;
    /* 0x3C */ float m_holdTime;
    /* 0x40 */ bool m_watching;
    /* 0x44 */ int m_state;
};
CHECK_SIZEOF(WatchJump, 0x48);

WatchJump::WatchJump(const boost::shared_ptr<Npc> &npc, const boost::weak_ptr<PlayerBase> &target,
                     float delay)
    : Task(npc->m_controller), m_npc(npc), m_target(target), m_delay(delay) {
    m_name = "WatchJump";
    m_holdTime = 0.0f;
    m_watching = true;
    m_state = 0;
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
    case 0:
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
    case 1:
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

/* Self-owning child Task attached to npc->m_controller that performs an attack jump (and optional
 * homing attack) and clears *m_ownerSlot on destruction (requires non-null npc; member names
 * inferred). */
class AttackJump : public Task {
  public:
    AttackJump(AttackJump **ownerSlot, const boost::shared_ptr<Npc> &npc,
               const boost::weak_ptr<Target> &target, float timer, bool homing);
    virtual ~AttackJump();
    virtual void Update(float dt);

    /* 0x28 */ AttackJump **m_ownerSlot;
    /* 0x2C */ boost::shared_ptr<Npc> m_npc;
    /* 0x34 */ boost::weak_ptr<Target> m_target;
    /* 0x3C */ float m_timer;
    /* 0x40 */ bool m_homing;
    /* 0x44 */ int m_state;
};
CHECK_SIZEOF(AttackJump, 0x48);

AttackJump::AttackJump(AttackJump **ownerSlot, const boost::shared_ptr<Npc> &npc,
                       const boost::weak_ptr<Target> &target, float timer, bool homing)
    : Task(npc->m_controller), m_ownerSlot(ownerSlot), m_npc(npc), m_target(target), m_timer(timer),
      m_homing(homing) {
    m_name = "AttackJump";
    if (m_ownerSlot != NULL) {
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
    if (m_ownerSlot != NULL) {
        *m_ownerSlot = NULL;
    }
}

void AttackJump::Update(float dt) {
    if (!fn_801E7094(m_target)) {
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

UnkFloatList_8006FC34::UnkFloatList_8006FC34() {
    m_data.reserve(20);
}

UnkFloatList_8006FC34::~UnkFloatList_8006FC34() {}

void UnkFloatList_8006FC34::AddZeros(int count) {
    while (count-- > 0) {
        m_data.push_back(UnkFloat_8006FC34());
    }
}

UnkFloat_8006FC34 &UnkFloatList_8006FC34::operator[](int index) {
    return m_data[index];
}

/* Matching workaround: stands in for a function that the linker removed. The copy of the vector's
 * operator[] (USA (GUPE8P) 0x8006FA70) stands behind NpcSonicType's constructor, which does not
 * call it, and ahead of the list's operator[], which does. The compiler puts the copy of an inline
 * function behind the first function that calls it, and it generates a file's last function first,
 * so a function defined here called the vector's operator[]. The PS2 release (SLUS-21261) has the
 * same order (0x4A0BD0). That it was a member of the list is inferred, and what it did is not
 * known. Revisit if a build that keeps it turns up. */
float UnkFloatList_8006FC34::UnkDeadStripped_8006FA70(int index) {
    return m_data[index].m_value;
}

/* Sonic-style NPC control (class name from RTTI; member names inferred). Constructor leaves
 * m_state, m_goalPos, and m_anchorPos to Initialize (matching the original binary). Update and its
 * helpers require a valid m_npc (and fn_8006F494 requires non-null m_npc->m_target). */
class NpcSonicType : public ControlBase {
  public:
    NpcSonicType(const boost::shared_ptr<PlayerBase> &player);
    virtual ~NpcSonicType();
    virtual void Initialize(Player::Control::Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Player::Control::Type::Id nextId);
    virtual void Update(float dt);

    void fn_8006F494(float dt);
    void fn_8006F41C(float dt);
    void fn_8006F238(float dt);
    void fn_8006EEF0();
    void fn_8006EE70(float dt);
    void fn_8006E984(float dt);
    void fn_8006E774(float dt);
    void fn_8006E6B0(float dt);
    void fn_8006E654(float dt);
    void fn_8006E61C(float dt);
    void fn_8006E4B8(float dt);
    void fn_8006E014(float dt);
    void fn_8006DE7C(const boost::shared_ptr<PlayerBase> &target);

    static const char *s_name;

    /* 0x14 */ UnkFloatList_8006FC34 m_timers;
    /* 0x20 */ int m_targetKind;
    /* 0x24 */ boost::weak_ptr<Target> m_target;
    /* 0x2C */ boost::shared_ptr<Npc> m_npc;
    /* 0x34 */ UnkBitFlagWord<u32> m_flags;
    /* 0x38 */ int m_state;
    /* 0x3C */ AttackJump *m_attackJump;
    /* 0x40 */ Vector3 m_goalPos;
    /* 0x4C */ Vector3 m_anchorPos;
};
CHECK_SIZEOF(NpcSonicType, 0x58);

const char *NpcSonicType::s_name = "NpcSonicType";

NpcSonicType::NpcSonicType(const boost::shared_ptr<PlayerBase> &player)
    : ControlBase(player, s_name, Player::Control::Type::Npc) {
    m_npc = boost::dynamic_pointer_cast<Npc>(m_player);
    m_timers.AddZeros(3);
    m_targetKind = 0;
    m_attackJump = NULL;
}

NpcSonicType::~NpcSonicType() {
    if (m_attackJump != NULL) {
        m_attackJump->m_ownerSlot = NULL;
        m_attackJump->Finish();
    }
}

void NpcSonicType::Initialize(Player::Control::Type::Id, const InitializeArgs &) {
    m_goalPos = m_player->m_position;
    m_anchorPos = m_player->m_position;
    m_flags.Clear();
    m_state = 0;
}

void NpcSonicType::Finalize(Player::Control::Type::Id) {}

void NpcSonicType::Update(float dt) {
    if (HideDistantNpc(m_npc->m_self, m_anchorPos)) {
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
    fn_8006F494(dt);
    fn_8006F238(dt);
    fn_8006EEF0();
    fn_8006EE70(dt);
    fn_8006E654(dt);
    NpcManager *manager = NpcManager::Instance();
    manager->m_canAttack = true;
}

void NpcSonicType::fn_8006F494(float dt) {
    boost::shared_ptr<Target> target = m_npc->m_target->GetNearestTarget().lock();
    m_flags.Reset(2);
    if (target && m_state != 3) {
        int kind = 0;
        u32 flags = target->m_flags;
        if (flags & 0x18) {
            if (DistanceSquared(target->fn_801E73EC(&m_npc->m_position), m_npc->m_position) <
                2500.0f) {
                kind = 2;
            }
        } else if (flags & 0x600000) {
            float distSq =
                DistanceSquared(target->fn_801E73EC(&m_npc->m_position), m_npc->m_position);
            float radius = target->m_range;
            if (distSq < radius * radius) {
                kind = 2;
            }
        } else if (flags & 0x70000) {
            if (m_npc->m_character != CHARACTER_MARIA && NpcManager::Instance()->m_canAttack &&
                fn_8020D2A8(m_npc->GetMissionType()) != 1) {
                if (DistanceSquared(target->fn_801E73EC(&m_npc->m_position), m_npc->m_position) <
                    10000.0f) {
                    kind = 1;
                    m_flags.Set(2);
                }
            }
        }

        for (int i = 0; i < 3; i++) {
            if (i != kind) {
                m_timers[i].Subtract(dt);
            }
        }
        if (kind != 0) {
            UnkFloat_8006FC34 &timer = m_timers[kind];
            timer.Add(dt);
            if (timer.m_value >= 1.0f) {
                m_target = target;
                m_targetKind = kind;
            }
        }
    } else {
        fn_8006F41C(dt);
    }
}

void NpcSonicType::fn_8006F41C(float dt) {
    for (int i = 0; i < 3; i++) {
        m_timers[i].Subtract(dt);
    }
}

void NpcSonicType::fn_8006F238(float) {
    boost::shared_ptr<PlayerBase> target = m_npc->GetFollowTarget().lock();
    if (m_npc->IsActive() && target) {
        Player::PlayerHistoryRecord *cur = target->m_history->GetRecord(0);
        Player::PlayerHistoryRecord *prev = target->m_history->GetRecord(1);
        if (cur->status.Test(Player::PlayerStatus::Jump) &&
            !prev->status.Test(Player::PlayerStatus::Jump)) {
            float delay;
            switch (m_state) {
            case 2:
                delay = 0.5f;
                break;
            case 3:
                delay = 0.05f;
                break;
            default:
                delay = -1.0f;
                break;
            }
            if (delay >= 0.0f) {
                new WatchJump(m_npc, target, delay);
            }
        }
        if (!fn_801E7094(m_target) && target->m_status.Test(Player::PlayerStatus::FastRun)) {
            m_state = 3;
        }
    }
}

void NpcSonicType::fn_8006EEF0() {
    if (fn_801E7094(m_target)) {
        m_goalPos = m_target.lock()->fn_801E73EC(&m_npc->m_position);
        return;
    }
    if (m_npc->IsActive()) {
        boost::shared_ptr<PlayerBase> target = m_npc->GetFollowTarget().lock();
        if (!target) {
            return;
        }
        Vector3 up(target->GetUp());
        Vector3 fwd(target->GetForward());
        Vector3 right(Cross(fwd, up).Normalized());
        Vector3 base(target->m_position + up * 0.0f);
        if (Dot(right, m_npc->m_position - target->m_position) >= 0.0f) {
            base += right * 10.0f;
        } else {
            base -= right * 10.0f;
        }

        Vector3 diff(m_goalPos - base);
        float proj = Dot(diff, up);
        if (proj < 0.0f) {
            diff -= up * proj;
        } else if (proj > MetersToUnits(1.0f)) {
            diff -= up * (proj - MetersToUnits(1.0f));
        }

        if (diff.LengthSquared() > 625.0f) {
            diff = diff.Normalized() * 25.0f;
        }
        m_goalPos = base + diff;

        diff = m_goalPos - target->m_position;
        if (diff.LengthSquared() < 400.0f) {
            diff = diff.Normalized() * 20.0f;
            m_goalPos = target->m_position + diff;
        }
    } else {
        m_goalPos = m_anchorPos;
    }
}

void NpcSonicType::fn_8006EE70(float dt) {
    if (fn_801E7094(m_target)) {
        fn_8006E984(dt);
    } else if (m_npc->IsActive()) {
        fn_8006E774(dt);
    } else {
        fn_8006E6B0(dt);
    }
}

void NpcSonicType::fn_8006E984(float) {
    Vector3 diff(m_goalPos - m_npc->m_position);
    Vector3 perp, par;
    fn_8040F990(&par, &perp, diff, m_npc->GetUp());
    float totalDist = diff.Length();
    float horizDist = perp.Length();
    float vertDist = par.Length();

    if (m_timers[m_targetKind].m_value <= 0.0f) {
        m_state = 0;
        m_targetKind = 0;
        m_target.reset();
        return;
    }

    switch (m_state) {
    case 0:
        if (totalDist > 1.0f) {
            m_state = 2;
        }
        break;
    case 1:
        if (m_attackJump != NULL) {
            break;
        }
        if (m_npc->m_abilities.Test(Player::PlayerAbility::HomingAttack) &&
            lbl_804F1834[m_npc->GetCharacter()].field_0x8 != 0) {
            new AttackJump(&m_attackJump, m_npc, m_target, -1.0f, true);
        }
        if (m_npc->m_executer->IsBehavior(Player::Behavior::Type::Ground) ||
            m_npc->m_executer->IsBehavior(Player::Behavior::Type::Landing) ||
            m_npc->m_executer->IsBehavior(Player::Behavior::Type::Idle)) {
            if (m_npc->m_character == CHARACTER_MARIA || fn_8040EE90() < 0.5f) {
                m_flags.Set(3);
            } else {
                m_flags.Reset(3);
            }
            m_state = 2;
        }
        break;
    case 2:
        if (m_flags.Test(2)) {
            if (horizDist < 70.0f && lbl_804F1834[m_npc->GetCharacter()].field_0x8 != 0) {
                new AttackJump(&m_attackJump, m_npc, m_target, -1.0f, true);
                m_state = 1;
            } else if (m_flags.Test(3)) {
                if (m_npc->m_status.Test(Player::PlayerStatus::OnGround)) {
                    if (vertDist >= 20.0f) {
                        m_flags.Reset(3);
                    } else if (horizDist < 30.0f) {
                        m_npc->ReceiveCommand(new StartAttackCommand(4));
                        m_state = 1;
                    }
                }
            } else if (horizDist < 30.0f) {
                float timer = 0.25f * (vertDist / 20.0f);
                new AttackJump(&m_attackJump, m_npc, m_target, timer, false);
                m_state = 1;
            }
        } else if (horizDist < 1.0f) {
            if (vertDist > 10.0f) {
                new WatchJump(m_npc, boost::weak_ptr<PlayerBase>(), 0.0f);
            }
            m_state = 0;
        }
        break;
    case 3:
    default:
        m_state = 0;
        break;
    }
}

void NpcSonicType::fn_8006E774(float) {
    boost::shared_ptr<PlayerBase> target = m_npc->GetFollowTarget().lock();
    if (!target) {
        return;
    }
    switch (m_state) {
    case 0: {
        Vector3 diff(target->m_position - m_npc->m_position);
        fn_8040F990(NULL, &diff, diff, m_npc->GetUp());
        float dist = diff.Length();
        if (dist > 40.0f) {
            m_state = 2;
        }
        if (dist < 15.0f) {
            m_state = 2;
            m_flags.Set(1);
        }
        fn_8006DE7C(target);
        break;
    }
    case 1:
        m_state = 0;
        break;
    case 2: {
        Vector3 diff(m_goalPos - m_npc->m_position);
        Vector3 par;
        fn_8040F990(&par, &diff, diff, m_npc->GetUp());
        float dist = diff.Length();
        if (m_flags.Test(1)) {
            if (dist < 1.0f) {
                m_flags.Reset(1);
            }
        } else if (dist < 5.0f && dist > 0.0f) {
            m_state = 0;
        }
        break;
    }
    case 3:
    default:
        if (target->m_history->GetRecord(0)->inputVector.LengthSquared() < 0.9f) {
            m_state = 2;
        }
        break;
    }
}

void NpcSonicType::fn_8006E6B0(float) {
    Vector3 diff(m_goalPos - m_npc->m_position);
    fn_8040F990(NULL, &diff, diff, m_npc->GetUp());
    float dist = diff.Length();
    switch (m_state) {
    case 0:
        if (dist > 40.0f) {
            m_state = 2;
        }
        break;
    case 2:
        if (dist < 1.0f) {
            m_state = 0;
        }
        break;
    case 1:
    case 3:
    default:
        m_state = 0;
        break;
    }
}

void NpcSonicType::fn_8006E654(float dt) {
    switch (m_state) {
    case 0:
        break;
    case 1:
        fn_8006E61C(dt);
        break;
    case 2:
        fn_8006E4B8(dt);
        break;
    case 3:
        fn_8006E014(dt);
        break;
    }
}

void NpcSonicType::fn_8006E61C(float dt) {
    if (m_npc && m_attackJump == NULL) {
        fn_8006E4B8(dt);
    }
}

void NpcSonicType::fn_8006E4B8(float) {
    if (!m_npc) {
        return;
    }
    Vector3 dir(m_goalPos - m_npc->m_position);
    fn_8040F990(NULL, &dir, dir, m_npc->GetUp());
    float dist = dir.Length();
    dir.Normalize();
    if (dist < 40.0f) {
        dir *= dist / 40.0f;
    }
    float minLen = 0.152344f;
    if (m_npc->m_status.Test(Player::PlayerStatus::OnGround)) {
        if (m_flags.Test(2)) {
            minLen = 1.0f;
        } else if (fn_801E7094(m_target)) {
            minLen = 0.85f;
        }
    }
    if (dir.LengthSquared() < minLen * minLen) {
        dir = dir.Normalized() * minLen;
    }
    m_npc->ReceiveCommand(new AccelerateInputCommand(dir, 4));
}

void NpcSonicType::fn_8006E014(float dt) {
    boost::shared_ptr<PlayerBase> target = m_npc->GetFollowTarget().lock();
    if (!m_npc->IsHidden() && target) {
        Vector3 diff(target->m_position - m_npc->m_position);
        float dot = Dot(target->GetForward(), diff.Normalized());
        if (dot > 0.26f) {
            float t = (dot - 0.26f) / 0.74f;
            t += 0.5f;
            t = Clamp(t, 0.0f, 1.0f);
            t = pow(static_cast<double>(t), 0.5);

            Player::PlayerHistoryRecord *rec = target->m_history->GetRecord(0);
            if (m_npc->m_status.Test(Player::PlayerStatus::OnGround) &&
                rec->status.Test(Player::PlayerStatus::OnGround)) {
                Vector3 accel(rec->acceleration - target->m_gravity);
                accel *= t;
                m_npc->ReceiveCommand(new AccelerateCommand(accel, 4));
                TurnToDirection(m_npc, accel.Normalized(), 10.0f * dt);
            } else {
                m_npc->ReceiveCommand(new AccelerateInputCommand(rec->inputVector, 4));
            }
            if (m_npc->m_status.Test(Player::PlayerStatus::OnGround) &&
                !m_npc->m_touchFlags.Test(Player::PlayerTouch::Loop)) {
                Vector3 pull(m_goalPos - m_npc->m_position);
                fn_8040F990(NULL, &pull, pull, m_npc->GetUp());
                m_npc->ReceiveCommand(new AccelerateCommand(pull * 25.0f, 4));
            }
        }
    }
}

void NpcSonicType::fn_8006DE7C(const boost::shared_ptr<PlayerBase> &target) {
    if (!m_npc->IsHidden() && target) {
        Vector3 dir((target->m_position - m_npc->m_position).Normalized());
        Vector3 targetFwd(target->GetForward());
        Vector3 npcFwd(m_npc->GetForward());
        float dot = Dot(dir, m_npc->GetForward());
        if (dot < 0.342f) {
            m_flags.Set(0);
        } else if (dot > 0.996f) {
            m_flags.Reset(0);
        }
        if (Dot(npcFwd, dir) < 0.0f && Dot(npcFwd, targetFwd) >= 0.0f) {
            m_flags.Reset(0);
        }
        if (m_flags.Test(0)) {
            Vector3 input(dir * 0.1f);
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
