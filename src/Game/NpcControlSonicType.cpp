/* Game/NpcControlSonicType.cpp (filename from RTTI
 * "@unnamed@NpcControlSonicType_cpp@::NpcSonicType", "AttackJump", "WatchJump").
 * Implements the Sonic-style NPC control (follow, target acquisition, jump-and-attack helpers)
 * and the float clamp/min/max helpers whose first out-of-line copies land here.
 *
 * NonMatching residual (pinned objdiff-cli report, identical across GUPE8P/GUPJ8P/GUPP8P):
 *   85/87 functions at 100.00% (10,660/11,788 code bytes; 99.06% fuzzy match):
 *   - NpcSonicType::fn_8006E984 (99.76%, 1,020 B, 255/255 insns): 6-word r3/r4 register swap on
 *     lbl_804F1834[m_npc->field_0x64].field_0x8 (same known tie as PlayerBehaviorJumpDash.cpp).
 *   - fn_8006F754 (108 B): emitted as Singleton<UnkManager_8006F754, CreateStatic<...>>::Instance()
 *     with identical instructions; kept under its placeholder name in symbols.txt for its existing
 *     callers across 30 units. Update scores 100% with this call under the singleton name.
 *   Whole-object sizes (USA): .text 0x3AC0 vs 0x2E0C (extra discarded weak template/inline copies
 *   from included headers), .rodata 0x22A vs 0x170, .data 0x140 vs 0x98, .bss 0x1C vs 0x20,
 *   .sdata 0x8C vs 0x58, .sbss 0x11 vs 0x10, .sdata2 0x89 vs 0x80 (extra discarded weak RTTI/vtbl
 *   and singleton metadata from included headers). */
#include "Game/NpcControlSonicType.h"
#include "Game/Npc.h"
#include "Game/NpcManage.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerControlCommands.h"
#include "Game/PlayerController.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerTargetBase.h"
#include "Game/Singleton.h"
#include "Game/Target.h"
#include "Game/Task.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_8005AE20.h"
#include "Game/fn_801F42C8.h"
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

typedef Sonicteam::System::Singleton<UnkManager_8006F754,
                                     Sonicteam::System::CreateStatic<UnkManager_8006F754> >
    UnkManagerSingleton_8006F754;

/* A float stored in UnkFloatList_8006FC34 (placeholder name; the original class is unknown). Its
 * assignment is written out as an inline function: the game's vector of these calls its fill
 * (USA 0x8007097C) and copy-backward (0x8007099C) helpers out of line from insert, which MWCC's
 * level-1 inlining does only when the element's assignment is itself an inline function (a plain
 * float vector expands both into insert).
 * Matching workaround: the class and its inline assignment are inferred from that inlining
 * result; it does not establish the original class or rule out another source form with the
 * same effect. Revisit when the original element type is identified. */
struct UnkFloat_8006FC34 {
    UnkFloat_8006FC34(float v) : value(v) {}
    UnkFloat_8006FC34 &operator=(const UnkFloat_8006FC34 &other) {
        value = other.value;
        return *this;
    }

    float value;
};

/* Placeholder wrapper around a vector of floats (AddZeros and m_data names inferred from body). */
class UnkFloatList_8006FC34 {
  public:
    UnkFloatList_8006FC34() {
        m_data.reserve(0x14);
    }
    ~UnkFloatList_8006FC34() {}

    void AddZeros(int count) {
        while (count-- > 0) {
            UnkFloat_8006FC34 v(0.0f);
            m_data.push_back(v);
        }
    }

    float &operator[](int index) {
        return m_data[index].value;
    }

    /* 0x0 */ std::vector<UnkFloat_8006FC34> m_data;
};
CHECK_SIZEOF(UnkFloatList_8006FC34, 0xC);

/* Self-owning child Task attached to npc->field_0x224 that mirrors a followed player's jump hold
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
    : Task(npc->field_0x224), m_npc(npc), m_target(target), m_delay(delay) {
    m_name = "WatchJump";
    m_holdTime = 0.0f;
    m_watching = true;
    m_state = 0;
}

WatchJump::~WatchJump() {}

void WatchJump::Update(float dt) {
    boost::shared_ptr<PlayerBase> target = m_target.lock();
    if (target) {
        UnkObject_80079F8C *input = fn_8006F8D0(target.get());
        if (m_watching) {
            if (input->field_0x18 & 0x10) {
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
            if (m_npc->field_0xA0.Test(1)) {
                m_npc->fn_801DC980(new StartJumpCommand(4));
                m_state++;
            } else {
                m_flags |= 1;
            }
        }
        break;
    case 1:
        m_holdTime -= dt;
        if (m_holdTime <= 0.0f) {
            m_holdTime = 0.0f;
            m_npc->fn_801DC980(new EndJumpCommand(4));
            m_flags |= 1;
        }
        if (fn_8006CD78(m_npc->field_0xA8.field_0x0, 2)) {
            m_flags |= 1;
        }
        break;
    }
}

/* Self-owning child Task attached to npc->field_0x224 that performs an attack jump (and optional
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
    : Task(npc->field_0x224), m_ownerSlot(ownerSlot), m_npc(npc), m_target(target), m_timer(timer),
      m_homing(homing) {
    m_name = "AttackJump";
    if (m_ownerSlot != NULL) {
        *m_ownerSlot = this;
    }
    m_state = 0;
    if (!m_npc->field_0xA0.Test(2) || !m_homing) {
        if (m_npc->field_0xA0.Test(1)) {
            m_npc->fn_801DC980(new StartJumpCommand(4));
        } else {
            m_flags |= 1;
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
        m_flags |= 1;
        return;
    }
    if (m_timer >= 0.0f) {
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_npc->fn_801DC980(new EndJumpCommand(4));
            m_flags |= 1;
            return;
        }
    }
    if (fn_800B7B58(m_npc)) {
        if (m_homing) {
            m_npc->fn_801DC980(new HomingAttackCommand(m_target, 4));
        }
        m_flags |= 1;
    }
}

/* Sonic-style NPC control (class name from RTTI; member names inferred). Constructor leaves
 * m_state, m_goalPos, and m_anchorPos to fn_8009E1A4 (matching the original binary). Update and
 * its helpers require a valid m_npc (and fn_8006F494 requires non-null m_npc->field_0x24C). */
class NpcSonicType : public ControlBase {
  public:
    NpcSonicType(const boost::shared_ptr<PlayerBase> &player);
    virtual ~NpcSonicType();
    virtual void fn_8009E1A4(int previousId, const InitializeArgs &args);
    virtual void fn_8009E17C(int nextId);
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
    /* 0x40 */ Fn8040Vector3 m_goalPos;
    /* 0x4C */ Fn8040Vector3 m_anchorPos;
};
CHECK_SIZEOF(NpcSonicType, 0x58);

/* File-local non-const floats matching .sdata placement (names inferred from call sites). */
float s_maxTimer = 1.0f;
float s_minTimer = 0.0f;
const char *NpcSonicType::s_name = "NpcSonicType";
float s_clampMin = 0.0f;
float s_clampMax = 1.0f;

NpcSonicType::NpcSonicType(const boost::shared_ptr<PlayerBase> &player)
    : ControlBase(player, s_name, 2) {
    m_npc = boost::dynamic_pointer_cast<Npc>(m_player);
    m_timers.AddZeros(3);
    m_targetKind = 0;
    m_attackJump = NULL;
}

NpcSonicType::~NpcSonicType() {
    if (m_attackJump != NULL) {
        m_attackJump->m_ownerSlot = NULL;
        m_attackJump->m_flags |= 1;
    }
}

void NpcSonicType::fn_8009E1A4(int, const InitializeArgs &) {
    m_goalPos = m_player->m_position;
    m_anchorPos = m_player->m_position;
    m_flags.Clear();
    m_state = 0;
}

void NpcSonicType::fn_8009E17C(int) {}

void NpcSonicType::Update(float dt) {
    if (fn_801F42C8(m_npc->field_0x260, m_anchorPos)) {
        return;
    }
    if (lbl_8057D6A0.field_0xA8.field_0x20 != 0) {
        return;
    }
    if (m_npc->fn_80073708() && fn_8006F8D0(m_npc.get())->GetIdleTime() == 0.0f) {
        InitializeArgs args(0);
        m_npc->field_0x224->fn_8009EBA4(args);
        return;
    }
    fn_8006F494(dt);
    fn_8006F238(dt);
    fn_8006EEF0();
    fn_8006EE70(dt);
    fn_8006E654(dt);
    UnkManager_8006F754 *mgr = UnkManagerSingleton_8006F754::Instance();
    mgr->field_0xC = 1;
}

void NpcSonicType::fn_8006F494(float dt) {
    boost::shared_ptr<Target> target = m_npc->field_0x24C->UnkSlot8().lock();
    m_flags.Reset(2);
    if (target && m_state != 3) {
        int kind = 0;
        u32 flags = target->m_flags;
        if (flags & 0x18) {
            if (fn_8040D180(target->fn_801E73EC(&m_npc->m_position), m_npc->m_position) < 2500.0f) {
                kind = 2;
            }
        } else if (flags & 0x600000) {
            float distSq = fn_8040D180(target->fn_801E73EC(&m_npc->m_position), m_npc->m_position);
            float radius = target->field_0x20;
            if (distSq < radius * radius) {
                kind = 2;
            }
        } else if (flags & 0x70000) {
            if (m_npc->field_0x64 != 9 && UnkManagerSingleton_8006F754::Instance()->field_0xC &&
                fn_8020D2A8(m_npc->fn_80073A08()) != 1) {
                if (fn_8040D180(target->fn_801E73EC(&m_npc->m_position), m_npc->m_position) <
                    10000.0f) {
                    kind = 1;
                    m_flags.Set(2);
                }
            }
        }

        for (int i = 0; i < 3; i++) {
            if (i != kind) {
                float &t = m_timers[i];
                t -= dt;
                t = fn_80070494(t, s_minTimer);
            }
        }
        if (kind != 0) {
            float &t = m_timers[kind];
            t += dt;
            t = fn_800704AC(t, s_maxTimer);
            if (t >= 1.0f) {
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
        float &t = m_timers[i];
        t -= dt;
        t = fn_80070494(t, s_minTimer);
    }
}

void NpcSonicType::fn_8006F238(float) {
    boost::shared_ptr<PlayerBase> target = m_npc->fn_8007363C().lock();
    if (m_npc->fn_80073708() && target) {
        UnkPlayerRecord_80078CEC *cur = target->field_0x250->fn_800A82C8(0);
        UnkPlayerRecord_80078CEC *prev = target->field_0x250->fn_800A82C8(1);
        if (fn_8006CD78(cur->field_0x58.field_0x0, 4) &&
            !fn_8006CD78(prev->field_0x58.field_0x0, 4)) {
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
        if (!fn_801E7094(m_target) && fn_8006CD78(target->field_0xA8.field_0x0, 3)) {
            m_state = 3;
        }
    }
}

void NpcSonicType::fn_8006EEF0() {
    if (fn_801E7094(m_target)) {
        m_goalPos = m_target.lock()->fn_801E73EC(&m_npc->m_position);
        return;
    }
    if (m_npc->fn_80073708()) {
        boost::shared_ptr<PlayerBase> target = m_npc->fn_8007363C().lock();
        if (!target) {
            return;
        }
        Fn8040Vector3 up(fn_80079698(target.get()));
        Fn8040Vector3 fwd(fn_800796DC(target.get()));
        Fn8040Vector3 right(fn_8040CEE8(fn_8040CFB8(fwd, up)));
        Fn8040Vector3 base(target->m_position + up * 0.0f);
        if (fn_8040CF90(right, m_npc->m_position - target->m_position) >= 0.0f) {
            AddVector(&base, right * 10.0f);
        } else {
            SubtractVector(&base, right * 10.0f);
        }

        Fn8040Vector3 diff(m_goalPos - base);
        float proj = fn_8040CF90(diff, up);
        if (proj < 0.0f) {
            SubtractVector(&diff, up * proj);
        } else if (proj > 10.0f) {
            SubtractVector(&diff, up * (proj - fn_8005AE20(1.0f)));
        }

        if (fn_8040CF2C(diff) > 625.0f) {
            diff = fn_8040CEE8(diff) * 25.0f;
        }
        m_goalPos = base + diff;

        diff = m_goalPos - target->m_position;
        if (fn_8040CF2C(diff) < 400.0f) {
            diff = fn_8040CEE8(diff) * 20.0f;
            m_goalPos = target->m_position + diff;
        }
    } else {
        m_goalPos = m_anchorPos;
    }
}

void NpcSonicType::fn_8006EE70(float dt) {
    if (fn_801E7094(m_target)) {
        fn_8006E984(dt);
    } else if (m_npc->fn_80073708()) {
        fn_8006E774(dt);
    } else {
        fn_8006E6B0(dt);
    }
}

void NpcSonicType::fn_8006E984(float) {
    Fn8040Vector3 diff(m_goalPos - m_npc->m_position);
    Fn8040Vector3 perp, par;
    fn_8040F990(&par, &perp, diff, fn_80079698(m_npc.get()));
    float totalDist = fn_8040CF50(diff);
    float horizDist = fn_8040CF50(perp);
    float vertDist = fn_8040CF50(par);

    if (m_timers[m_targetKind] <= 0.0f) {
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
        if (m_npc->field_0xA0.Test(2) && lbl_804F1834[m_npc->field_0x64].field_0x8 != 0) {
            new AttackJump(&m_attackJump, m_npc, m_target, -1.0f, true);
        }
        if (m_npc->field_0x22C->fn_800A7EEC(1) || m_npc->field_0x22C->fn_800A7EEC(3) ||
            m_npc->field_0x22C->fn_800A7EEC(0)) {
            if (m_npc->field_0x64 == 9 || fn_8040EE90() < 0.5f) {
                m_flags.Set(3);
            } else {
                m_flags.Reset(3);
            }
            m_state = 2;
        }
        break;
    case 2:
        if (m_flags.Test(2)) {
            if (horizDist < 70.0f && lbl_804F1834[m_npc->field_0x64].field_0x8 != 0) {
                new AttackJump(&m_attackJump, m_npc, m_target, -1.0f, true);
                m_state = 1;
            } else if (m_flags.Test(3)) {
                if (fn_8006CD78(m_npc->field_0xA8.field_0x0, 2)) {
                    if (vertDist >= 20.0f) {
                        m_flags.Reset(3);
                    } else if (horizDist < 30.0f) {
                        m_npc->fn_801DC980(new StartAttackCommand(4));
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
    boost::shared_ptr<PlayerBase> target = m_npc->fn_8007363C().lock();
    if (!target) {
        return;
    }
    switch (m_state) {
    case 0: {
        Fn8040Vector3 diff(target->m_position - m_npc->m_position);
        fn_8040F990(NULL, &diff, diff, fn_80079698(m_npc.get()));
        float dist = fn_8040CF50(diff);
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
        Fn8040Vector3 diff(m_goalPos - m_npc->m_position);
        Fn8040Vector3 par;
        fn_8040F990(&par, &diff, diff, fn_80079698(m_npc.get()));
        float dist = fn_8040CF50(diff);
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
        if (fn_8040CF2C(target->field_0x250->fn_800A82C8(0)->field_0x0) < 0.9f) {
            m_state = 2;
        }
        break;
    }
}

void NpcSonicType::fn_8006E6B0(float) {
    Fn8040Vector3 diff(m_goalPos - m_npc->m_position);
    fn_8040F990(NULL, &diff, diff, fn_80079698(m_npc.get()));
    float dist = fn_8040CF50(diff);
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
    Fn8040Vector3 dir(m_goalPos - m_npc->m_position);
    fn_8040F990(NULL, &dir, dir, fn_80079698(m_npc.get()));
    float dist = fn_8040CF50(dir);
    fn_8040CE74(&dir);
    if (dist < 40.0f) {
        fn_8040CE38(&dir, dist / 40.0f);
    }
    float minLen = 0.152344f;
    if (fn_8006CD78(m_npc->field_0xA8.field_0x0, 2)) {
        if (m_flags.Test(2)) {
            minLen = 1.0f;
        } else if (fn_801E7094(m_target)) {
            minLen = 0.85f;
        }
    }
    if (fn_8040CF2C(dir) < minLen * minLen) {
        dir = fn_8040CEE8(dir) * minLen;
    }
    m_npc->fn_801DC980(new AccelerateInputCommand(dir, 4));
}

void NpcSonicType::fn_8006E014(float dt) {
    boost::shared_ptr<PlayerBase> target = m_npc->fn_8007363C().lock();
    if (!m_npc->fn_80073A20() && target) {
        Fn8040Vector3 diff(target->m_position - m_npc->m_position);
        float dot = Dot(fn_800796DC(target.get()), fn_8040CEE8(diff));
        if (dot > 0.26f) {
            float t = (dot - 0.26f) / 0.74f;
            t += 0.5f;
            t = fn_80070460(t, s_clampMin, s_clampMax);
            t = pow(static_cast<double>(t), 0.5);

            UnkPlayerRecord_80078CEC *rec = target->field_0x250->fn_800A82C8(0);
            if (fn_8006CD78(m_npc->field_0xA8.field_0x0, 2) &&
                fn_8006CD78(rec->field_0x58.field_0x0, 2)) {
                Fn8040Vector3 accel(rec->field_0x24 - target->field_0x100);
                fn_8040CE38(&accel, t);
                m_npc->fn_801DC980(new AccelerateCommand(accel, 4));
                fn_80093BA0(m_npc, fn_8040CEE8(accel), 10.0f * dt);
            } else {
                m_npc->fn_801DC980(new AccelerateInputCommand(rec->field_0x0, 4));
            }
            if (fn_8006CD78(m_npc->field_0xA8.field_0x0, 2) && !m_npc->field_0xA4.Test(0)) {
                Fn8040Vector3 pull(m_goalPos - m_npc->m_position);
                fn_8040F990(NULL, &pull, pull, fn_80079698(m_npc.get()));
                m_npc->fn_801DC980(new AccelerateCommand(pull * 25.0f, 4));
            }
        }
    }
}

void NpcSonicType::fn_8006DE7C(const boost::shared_ptr<PlayerBase> &target) {
    if (!m_npc->fn_80073A20() && target) {
        Fn8040Vector3 dir(fn_8040CEE8((target->m_position - m_npc->m_position)));
        Fn8040Vector3 targetFwd(fn_800796DC(target.get()));
        Fn8040Vector3 npcFwd(fn_800796DC(m_npc.get()));
        float dot = fn_8040CF90(dir, fn_800796DC(m_npc.get()));
        if (dot < 0.342f) {
            m_flags.Set(0);
        } else if (dot > 0.996f) {
            m_flags.Reset(0);
        }
        if (fn_8040CF90(npcFwd, dir) < 0.0f && fn_8040CF90(npcFwd, targetFwd) >= 0.0f) {
            m_flags.Reset(0);
        }
        if (m_flags.Test(0)) {
            Fn8040Vector3 input(dir * 0.1f);
            m_npc->fn_801DC980(new AccelerateInputCommand(input, 4));
        }
    }
}

} // namespace

/* Inferred from their placement and callers: fn_80070460/fn_80070494/fn_800704AC are likely weak
 * float template copies (Clamp/Max/Min) whose first link-order definitions land here; defined
 * extern "C" here to match include/Game/fn_8040_vector_types.h without churning existing callers.
 */
extern "C" const float &fn_80070494(const float &a, const float &b) {
    return a < b ? b : a;
}

extern "C" const float &fn_800704AC(const float &a, const float &b) {
    return a < b ? a : b;
}

extern "C" const float &fn_80070460(const float &val, const float &lo, const float &hi) {
    return fn_800704AC(fn_80070494(val, lo), hi);
}

/* Returns player->field_0x218.get() (requires non-null player; declared in PlayerBase.h). */
extern "C" UnkObject_80079F8C *fn_8006F8D0(PlayerBase *player) {
    return player->field_0x218.get();
}

ControlBase *fn_8006DE34(const boost::shared_ptr<PlayerBase> &player) {
    return new NpcSonicType(player);
}
