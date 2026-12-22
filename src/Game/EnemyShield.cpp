/* EnemyShield and EnemyShieldTask (class names from RTTI): detachable enemy shield and its update
 * task. File name inferred from EnemyShield. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/EnemyShield.h"
#include "Game/CharaColliAttack.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/SharedConstants.h"
#include "Game/Task.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_801A35AC.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <cmath>

struct UnkEnemyShieldState_801A7478 {
    explicit UnkEnemyShieldState_801A7478(Enemy *owner);
    ~UnkEnemyShieldState_801A7478() {
        m_model.fn_801A3B58();
    }

    void fn_801A7D90(const Unk801A35ACDescriptor &parts, int id);
    void fn_801A7CD8(float dt);
    void fn_801A7C4C(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    void fn_801A7C04();
    void fn_801A7B40();
    bool fn_801A7A5C(float dt);
    float fn_801A79F0();

    void fn_801A7478_inline() {
        m_model.fn_801A3B58();
        m_state = 2;
        m_owner = 0;
    }

    /* Borrowed raw owner pointer; while retained, owner must remain live (fn_801A79F0 reads
     * m_owner->field_0xEC in state 0 and fn_801A7B40 reads fn_8017C684(m_owner) on detachment),
     * or the shield must be detached (fn_801A7C04) or cleared (fn_801A7478_inline) before owner
     * teardown. */
    /* 0x00 */ Enemy *m_owner;
    /* 0x04 */ Unk801A35AC m_model;
    /* 0x0C */ s32 m_state;
    /* 0x10 */ float m_hp;
    /* 0x14 */ float m_timer;
    /* 0x18 */ Fn8040Vector3 m_pos;
    /* 0x24 */ Fn8040Vector3 m_vel;
    /* 0x30 */ UnkRotation3 m_rot;
};
CHECK_SIZEOF(UnkEnemyShieldState_801A7478, 0x3C);

/* Original RTTI name. Steps an EnemyShield's state until destroyed or state >= 2. */
class EnemyShieldTask : public Task {
  public:
    EnemyShieldTask(Task *parent, const boost::shared_ptr<EnemyShield> &shield);
    virtual ~EnemyShieldTask();
    virtual void Update(float dt);

    /* 0x28 */ boost::shared_ptr<EnemyShield> m_shield;
};
CHECK_SIZEOF(EnemyShieldTask, 0x30);

UnkEnemyShieldState_801A7478::UnkEnemyShieldState_801A7478(Enemy *owner)
    : m_owner(owner), m_model(), m_state(0), m_rot(0.0f, 0.0f, 0.0f) {
    m_hp = 4.0f;
    m_timer = 1.5f;
    fn_8040CE60(&m_pos);
    fn_8040CE60(&m_vel);
    fn_8040E970(&m_rot);
}

/* Loads the shield model and attaches it to the owner's frame id (requires non-null
 * m_owner->m_display when m_owner is non-null). */
/* Matching workaround: the named key and this setting keep the load of the owner's resource
 * key in r0 before the model call, leaving parts in r4 across the null check. Either change
 * alone puts the load in r4 before register allocation and changes 11 words. Applying the
 * setting to the file changes two Boost constructors. Revisit if the original key access
 * or compiler settings are recovered. */
#pragma opt_dead_assignments off
void UnkEnemyShieldState_801A7478::fn_801A7D90(const Unk801A35ACDescriptor &parts, int id) {
    if (m_owner != 0) {
        int resourceKey = m_owner->field_0x24;
        m_model.fn_801A3CE4(resourceKey, parts, 0);
        Unk801A35AC *dispModel = m_owner->m_display->fn_8019B3B4();
        if (dispModel != 0) {
            RwFrame *frame = dispModel->fn_801A3704(id);
            if (frame != 0) {
                m_model.fn_801A3814(frame);
            }
        }
    }
}
#pragma opt_dead_assignments reset

void UnkEnemyShieldState_801A7478::fn_801A7CD8(float dt) {
    switch (m_state) {
    case 0:
        break;
    case 1:
        if ((lbl_8057D6A0.field_0x88.field_0x8 & 1) != 0) {
            m_model.fn_801A3AFC();
        } else {
            m_model.fn_801A3AA0();
        }
        if (fn_801A7A5C(dt)) {
            m_state = 2;
        }
        break;
    case 2:
        return;
    }
    m_model.fn_801A39E0(fn_801A79F0());
    m_model.fn_801A38E8();
}

/* Absorbs damage from param->field_0x50 into m_hp and detaches when m_hp <= 0 (requires non-null
 * param). */
void UnkEnemyShieldState_801A7478::fn_801A7C4C(
    SonicteamUSA::System::CharaColli::AttackCallbackParam *param) {
    float prevHp = m_hp;
    if ((m_hp -= param->field_0x50) <= 0.0f) {
        m_hp = 0.0f;
        fn_801A7C04();
    }
    param->field_0x50 -= prevHp - m_hp;
    if (param->field_0x50 < 0.0f) {
        param->field_0x50 = 0.0f;
    }
}

void UnkEnemyShieldState_801A7478::fn_801A7C04() {
    if (m_state < 1) {
        fn_801A7B40();
        m_state = 1;
        m_owner = 0;
    }
}

void UnkEnemyShieldState_801A7478::fn_801A7B40() {
    RwFrame *frame = m_model.fn_801A3750();
    if (frame != 0) {
        Fn8040Matrix34 mtx = fn_802C8068(frame);
        m_pos = fn_8040FB08(&mtx);
        fn_800494F8(&m_rot, &mtx);
    }
    if (m_owner != 0) {
        m_vel = fn_8040D0AC(Fn8040Vector3(0.0f, 50.0f, 5.0f), fn_8017C684(m_owner)->y);
    }
    m_model.fn_801A37C8();
}

bool UnkEnemyShieldState_801A7478::fn_801A7A5C(float dt) {
    Fn8040Vector3 accel;
    accel.x = 0.0f;
    accel.y = -60.0f;
    accel.z = 0.0f;
    fn_804103E8(&m_pos, &m_vel, &accel, 0.0f, dt);
    m_rot.y = fn_8040E99C(m_rot.y + dt * (100.0f * (lbl_805FAD38 / 180.0f)));
    m_rot.z = fn_8040E99C(m_rot.z + dt * (30.0f * (lbl_805FAD38 / 180.0f)));
    m_model.fn_801A367C(m_pos, m_rot);
    if ((m_timer -= dt) < 0.0f) {
        m_timer = 0.0f;
        return true;
    }
    return false;
}

float UnkEnemyShieldState_801A7478::fn_801A79F0() {
    if (m_state >= 1) {
        return std::cos(0.5f * ((1.0f - m_timer / 1.5f) * lbl_805FAD38));
    }
    if (m_owner != 0) {
        return m_owner->field_0xEC;
    }
    return 0.0f;
}

EnemyShieldTask::EnemyShieldTask(Task *parent, const boost::shared_ptr<EnemyShield> &shield)
    : Task(parent), m_shield(shield) {
    m_name = "EnemyShield";
}

EnemyShieldTask::~EnemyShieldTask() {}

/* Steps m_shield's state or marks this task finished (requires non-null m_shield->m_impl when
 * m_shield is non-null). */
void EnemyShieldTask::Update(float dt) {
    if (!m_shield || m_shield->m_impl->m_state >= 2) {
        m_flags |= 1;
    } else {
        m_shield->m_impl->fn_801A7CD8(dt);
    }
}

EnemyShield::EnemyShield(Enemy *owner) : m_impl(new UnkEnemyShieldState_801A7478(owner)) {}

/* Matching workaround: auto_inline around this destructor. The original keeps
 * boost::checked_delete<EnemyShield> (0x801A7758, USA) out of line and emits ~EnemyShield at its
 * definition; with the stock GC/2.7 compiler and -inline noauto, auto_inline is needed here to
 * prevent checked_deleter<EnemyShield>::operator() from inlining checked_delete<EnemyShield>.
 * Revisit if compiler inlining behavior or flags change. */
#pragma auto_inline on
EnemyShield::~EnemyShield() {}
#pragma auto_inline reset

boost::weak_ptr<EnemyShield> fn_801A752C(Enemy *owner, const Unk801A35ACDescriptor &parts, int id) {
    boost::shared_ptr<EnemyShield> shield = boost::shared_ptr<EnemyShield>(new EnemyShield(owner));
    if (shield) {
        shield->m_impl->fn_801A7D90(parts, id);
    }
    new EnemyShieldTask(UnkTaskManager_8001C4F8::Instance()->GetLayer(14), shield);
    return shield;
}

void EnemyShield::fn_801A7508(SonicteamUSA::System::CharaColli::AttackCallbackParam *param) {
    m_impl->fn_801A7C4C(param);
}

bool EnemyShield::fn_801A74E8() {
    return m_impl->m_state >= 1;
}

void EnemyShield::fn_801A74C4() {
    m_impl->fn_801A7C04();
}

void EnemyShield::fn_801A7478() {
    m_impl->fn_801A7478_inline();
}
