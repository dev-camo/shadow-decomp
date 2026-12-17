/* EggShadowAndroid::EggShadowAndroidAI, the AI of the EggShadowAndroid boss, and its Falling,
 * HomingJump, RejectHoming, Jump and MissileAttack states (class names from RTTI); original
 * filename unknown. The file also defines the two turn helpers fn_8029E488 and fn_8029EB5C;
 * EggLastMech also calls fn_8029EB5C, while fn_8029E488's only known caller is RejectHoming. */
#include "Game/EggShadowAndroidAI.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/EggShadowAndroid.h"
#include "Game/Enemy.h"
#include "Game/EnemyCharInfo.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyMoveFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/PlayerCommands.h"
#include "Game/TEnemyAIState.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_800B7A48.h"
#include "Game/fn_8012773C.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace EggShadowAndroid {

class EnemyAIState_EggShadowAndroidAI_MissileAttack : public TEnemyAIState {
  public:
    EnemyAIState_EggShadowAndroidAI_MissileAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggShadowAndroidAI_MissileAttack *Instance();

    /* 0x4 */ EggShadowAndroidAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggShadowAndroidAI_MissileAttack, 0x8);

EnemyAIState_EggShadowAndroidAI_MissileAttack::EnemyAIState_EggShadowAndroidAI_MissileAttack()
    : m_ai(0) {}

void EnemyAIState_EggShadowAndroidAI_MissileAttack::SetOwner(EnemyBaseAI *ai) {
    EggShadowAndroidAI *owner = dynamic_cast<EggShadowAndroidAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_EggShadowAndroidAI_Jump : public TEnemyAIState {
  public:
    EnemyAIState_EggShadowAndroidAI_Jump();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggShadowAndroidAI_Jump *Instance();

    /* 0x4 */ EggShadowAndroidAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggShadowAndroidAI_Jump, 0x8);

EnemyAIState_EggShadowAndroidAI_Jump::EnemyAIState_EggShadowAndroidAI_Jump() : m_ai(0) {}

void EnemyAIState_EggShadowAndroidAI_Jump::SetOwner(EnemyBaseAI *ai) {
    EggShadowAndroidAI *owner = dynamic_cast<EggShadowAndroidAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_EggShadowAndroidAI_RejectHoming : public TEnemyAIState {
  public:
    EnemyAIState_EggShadowAndroidAI_RejectHoming();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggShadowAndroidAI_RejectHoming *Instance();

    /* 0x4 */ EggShadowAndroidAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggShadowAndroidAI_RejectHoming, 0x8);

EnemyAIState_EggShadowAndroidAI_RejectHoming::EnemyAIState_EggShadowAndroidAI_RejectHoming()
    : m_ai(0) {}

void EnemyAIState_EggShadowAndroidAI_RejectHoming::SetOwner(EnemyBaseAI *ai) {
    EggShadowAndroidAI *owner = dynamic_cast<EggShadowAndroidAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_EggShadowAndroidAI_HomingJump : public TEnemyAIState {
  public:
    EnemyAIState_EggShadowAndroidAI_HomingJump();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggShadowAndroidAI_HomingJump *Instance();

    /* 0x4 */ EggShadowAndroidAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggShadowAndroidAI_HomingJump, 0x8);

EnemyAIState_EggShadowAndroidAI_HomingJump::EnemyAIState_EggShadowAndroidAI_HomingJump()
    : m_ai(0) {}

void EnemyAIState_EggShadowAndroidAI_HomingJump::SetOwner(EnemyBaseAI *ai) {
    EggShadowAndroidAI *owner = dynamic_cast<EggShadowAndroidAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_EggShadowAndroidAI_Falling : public TEnemyAIState {
  public:
    EnemyAIState_EggShadowAndroidAI_Falling();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggShadowAndroidAI_Falling *Instance();

    /* 0x4 */ EggShadowAndroidAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggShadowAndroidAI_Falling, 0x8);

EnemyAIState_EggShadowAndroidAI_Falling::EnemyAIState_EggShadowAndroidAI_Falling() : m_ai(0) {}

void EnemyAIState_EggShadowAndroidAI_Falling::SetOwner(EnemyBaseAI *ai) {
    EggShadowAndroidAI *owner = dynamic_cast<EggShadowAndroidAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

EggShadowAndroidAI::EggShadowAndroidAI() {
    field_0x74 = dynamic_cast<EggShadowAndroid *>(m_enemy->m_display);
}

EggShadowAndroidAI::~EggShadowAndroidAI() {}

EnemyAIState_EggShadowAndroidAI_Jump *EnemyAIState_EggShadowAndroidAI_Jump::Instance() {
    static EnemyAIState_EggShadowAndroidAI_Jump instance;
    return &instance;
}

void EggShadowAndroidAI::fn_8019DC9C(CharCommand &command) {
    if (command.m_type == 0x16 && static_cast<AnnounceAttackCommand &>(command).field_0x1C == 0) {
        m_target = static_cast<AnnounceAttackCommand &>(command).m_sender;
        command.m_flags |= 2;
        field_0x28.fn_8019F944(EnemyAIState_EggShadowAndroidAI_Jump::Instance());
    } else {
        EnemyBaseAI::fn_8019DC9C(command);
    }
}

void EggShadowAndroidAI::fn_8019D4D8() {
    if (field_0x74->m_setData.appearType == 0) {
        field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Wait::Instance());
    } else {
        field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_GoHome::Instance());
    }
}

void EggShadowAndroidAI::fn_8019D428() {
    field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Wait::Instance());
}

EnemyAIState_EggShadowAndroidAI_MissileAttack *
EnemyAIState_EggShadowAndroidAI_MissileAttack::Instance() {
    static EnemyAIState_EggShadowAndroidAI_MissileAttack instance;
    return &instance;
}

void EggShadowAndroidAI::fn_8019D1C8() {
    field_0x28.fn_8019F944(EnemyAIState_EggShadowAndroidAI_MissileAttack::Instance());
}

void EnemyAIState_EggShadowAndroidAI_MissileAttack::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
}

void EnemyAIState_EggShadowAndroidAI_MissileAttack::Update() {
    if (m_ai->m_enemy->m_status->fn_8017B700()) {
        if (fn_8019AF04(m_ai->m_enemy) &&
            fn_8000A980(m_ai->field_0x38.fn_8019F698()) < DegreesToRadians(5.0f)) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
        } else {
            m_ai->fn_8019D428();
        }
    }
}

void EnemyAIState_EggShadowAndroidAI_MissileAttack::Exit() {
    m_ai->field_0x74->fn_8029CDD0();
}

void EnemyAIState_EggShadowAndroidAI_Jump::Enter() {
    m_ai->field_0x74->field_0x2B0.Set(0);
    m_ai->field_0x28.fn_8019F9FC();
    m_ai->m_enemy->m_status->fn_8017B61C(5, true);
    m_ai->SetTimer(0.75f);
    *fn_8028F324(m_ai->m_enemy) = Fn8040Vector3(0.0f, 100.0f, 0.0f);
    m_ai->field_0x24 = 0;
}

} // namespace EggShadowAndroid

extern "C" bool fn_8029EB5C(EnemyCharInfo *chara, const Fn8040Vector3 &target, float turnSpeed) {
    Fn8040Vector3 direction = Fn8040Vector3(target - chara->m_position);
    float yaw = fn_80016260(-direction.x, -direction.z);
    float speed = turnSpeed < 0.0f ? chara->field_0xB4 : turnSpeed;
    chara->m_rotation.y = fn_8012773C(yaw, chara->m_rotation.y, speed * chara->fn_8019FFE0());
    if (fn_801C455C(yaw, chara->m_rotation.y)) {
        return true;
    }
    return false;
}

namespace EggShadowAndroid {

EnemyAIState_EggShadowAndroidAI_RejectHoming *
EnemyAIState_EggShadowAndroidAI_RejectHoming::Instance() {
    static EnemyAIState_EggShadowAndroidAI_RejectHoming instance;
    return &instance;
}

void EnemyAIState_EggShadowAndroidAI_Jump::Update() {
    /* The original (USA (GUPE8P) 0x8029E804-0x8029E820) locks m_target and reads the position
     * before the expired() test below, without a null test: it relies on the target that
     * fn_8019DC9C stored before switching to this state still being alive. An expired target
     * would dereference an empty shared_ptr here. */
    fn_8029EB5C(fn_8017D014(m_ai->m_enemy).lock().get(), m_ai->m_target.lock()->m_position, 10.0f);
    if (!m_ai->IsTimeUp()) {
        AddVector(fn_8029C750(m_ai->m_enemy), Fn8040Vector3(0.0f, 270.0f, 0.0f));
    }
    if (!m_ai->m_target.expired() &&
        m_ai->m_target.lock()->m_position.y < fn_8017C690(m_ai->m_enemy)->y + 5.0f &&
        fn_800B7A48(m_ai->m_target.lock())) {
        m_ai->field_0x28.fn_8019F9F0();
        m_ai->field_0x28.fn_8019F944(EnemyAIState_EggShadowAndroidAI_RejectHoming::Instance());
        return;
    }
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(6, true);
            m_ai->field_0x74->fn_8029C8DC();
            m_ai->field_0x24 = 1;
        }
        break;
    case 1:
        if (fn_8028F324(m_ai->m_enemy)->y < 0.0f || m_ai->m_enemy->m_movement->fn_8019588C()) {
            m_ai->field_0x74->fn_8029C870();
            m_ai->field_0x24 = 2;
        }
        break;
    case 2:
        if (m_ai->m_enemy->m_status->fn_8017B708()) {
            m_ai->field_0x28.fn_8019F9F0();
            m_ai->field_0x28.fn_8019F944(EnemyAIState_EggShadowAndroidAI_Falling::Instance());
            return;
        }
        break;
    }
    m_ai->field_0x74->fn_8029C648();
}

void EnemyAIState_EggShadowAndroidAI_Jump::Exit() {
    m_ai->field_0x74->field_0x2B0.Reset(0);
    m_ai->field_0x74->fn_8029C870();
    m_ai->field_0x28.fn_8019F9F0();
}

void EnemyAIState_EggShadowAndroidAI_RejectHoming::Enter() {
    m_ai->field_0x74->field_0x2B0.Set(0);
    m_ai->field_0x28.fn_8019F9FC();
    if (m_ai->m_enemy->m_status->fn_8017B6F8() != 6) {
        m_ai->m_enemy->m_status->fn_8017B61C(6, true);
    }
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x3005, fn_8017C690(m_ai->m_enemy),
                0, 1);
    m_ai->field_0x74->fn_8029C9BC();
    m_ai->field_0x74->field_0x2AC.Set(1);
    m_ai->SetTimer(3.0f);
    m_ai->field_0x24 = 0;
}

EnemyAIState_EggShadowAndroidAI_HomingJump *EnemyAIState_EggShadowAndroidAI_HomingJump::Instance() {
    static EnemyAIState_EggShadowAndroidAI_HomingJump instance;
    return &instance;
}

} // namespace EggShadowAndroid

extern "C" bool fn_8029E488(EnemyCharInfo *chara, const Fn8040Vector3 &target, float turnSpeed) {
    Fn8040Vector3 direction = Fn8040Vector3(target - chara->m_position);
    Fn8040Vector2 angles = fn_8040F760(direction);
    float pitch = angles.x;
    if (turnSpeed < 0.0f) {
        turnSpeed = chara->field_0xB4;
    }
    turnSpeed *= chara->fn_8019FFE0();
    if (pitch > chara->field_0xB8) {
        pitch = chara->field_0xB8;
    } else if (pitch < -chara->field_0xB8) {
        pitch = -chara->field_0xB8;
    }
    chara->m_rotation.y = fn_8012773C(angles.y, chara->m_rotation.y, turnSpeed);
    chara->m_rotation.x = fn_8012773C(pitch, chara->m_rotation.x, turnSpeed);
    chara->m_rotation.z = fn_8012773C(0.0f, chara->m_rotation.z, turnSpeed);
    if (!fn_801C455C(angles.y, chara->m_rotation.y)) {
        return false;
    }
    if (fn_801C455C(pitch, chara->m_rotation.x)) {
        return true;
    }
    return false;
}

namespace EggShadowAndroid {

void EnemyAIState_EggShadowAndroidAI_RejectHoming::Update() {
    if (m_ai->field_0x74->fn_8029C75C()) {
        m_ai->field_0x28.fn_8019F9F0();
        m_ai->field_0x28.fn_8019F944(EnemyAIState_EggShadowAndroidAI_HomingJump::Instance());
        return;
    }
    if (m_ai->IsTimeUp() || m_ai->m_target.expired()) {
        m_ai->field_0x28.fn_8019F9F0();
        m_ai->field_0x28.fn_8019F944(EnemyAIState_EggShadowAndroidAI_Falling::Instance());
        return;
    }
    fn_8029E488(fn_8017D014(m_ai->m_enemy).lock().get(), m_ai->m_target.lock()->m_position, 10.0f);
    Fn8040Vector3 forward =
        fn_8040D0AC(Fn8040Vector3(0.0f, 0.0f, -1.0f), fn_8017C684(m_ai->m_enemy)->y);
    forward = fn_8040D118(forward, fn_8017C684(m_ai->m_enemy)->x);
    forward = fn_8040D044(forward, fn_8017C684(m_ai->m_enemy)->z);
    AddVector(fn_8029C750(m_ai->m_enemy), forward * 1000.0f);
    *fn_8028F324(m_ai->m_enemy) = forward * fn_8040CF50(*fn_8028F324(m_ai->m_enemy));
    m_ai->field_0x74->fn_8029C648();
}

void EnemyAIState_EggShadowAndroidAI_RejectHoming::Exit() {
    m_ai->field_0x74->field_0x2B0.Reset(0);
    m_ai->field_0x28.fn_8019F9F0();
    m_ai->field_0x74->field_0x2AC.Reset(1);
    m_ai->field_0x74->fn_8029C97C();
}

void EnemyAIState_EggShadowAndroidAI_HomingJump::Enter() {
    m_ai->field_0x74->field_0x2B0.Set(0);
    m_ai->field_0x28.fn_8019F9FC();
    m_ai->SetTimer(0.75f);
    *fn_8028F324(m_ai->m_enemy) = Fn8040Vector3(0.0f, 100.0f, 0.0f);
    m_ai->field_0x24 = 0;
}

EnemyAIState_EggShadowAndroidAI_Falling *EnemyAIState_EggShadowAndroidAI_Falling::Instance() {
    static EnemyAIState_EggShadowAndroidAI_Falling instance;
    return &instance;
}

/* The motions that the HomingJump state picks from at random once the enemy's status allows it
 * (slot 0x28). */
static const int s_homingJumpMotions[3] = {7, 8, 9};

void EnemyAIState_EggShadowAndroidAI_HomingJump::Update() {
    if (!m_ai->IsTimeUp()) {
        AddVector(fn_8029C750(m_ai->m_enemy), Fn8040Vector3(0.0f, 200.0f, 0.0f));
    }
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->m_enemy->m_status->fn_8017B708()) {
            //! @bug fn_8040EA90 can return its count itself (its float rounds up to 1), and the
            //! original then reads the word after the three motions (USA (GUPE8P) 0x8029E004,
            //! Japan (GUPJ8P) 0x8029E41C, PAL (GUPP8P) 0x8029E410).
#ifdef SHADOW_MATCHING
            m_ai->m_enemy->m_status->fn_8017B61C(s_homingJumpMotions[fn_8040EA90(3)], true);
#else
            /* Builds without SHADOW_MATCHING take the last motion instead. Matching builds keep
             * the original's single expression: a named index changes its registers. */
            u32 motion = fn_8040EA90(3);
            if (motion >= 3) {
                motion = 2;
            }
            m_ai->m_enemy->m_status->fn_8017B61C(s_homingJumpMotions[motion], true);
#endif
            m_ai->field_0x24++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->field_0x28.fn_8019F9F0();
            m_ai->field_0x28.fn_8019F944(EnemyAIState_EggShadowAndroidAI_Falling::Instance());
            return;
        }
        break;
    }
    m_ai->field_0x74->fn_8029C648();
}

void EnemyAIState_EggShadowAndroidAI_HomingJump::Exit() {
    m_ai->field_0x74->field_0x2B0.Reset(0);
    m_ai->field_0x28.fn_8019F9F0();
}

void EnemyAIState_EggShadowAndroidAI_Falling::Enter() {
    *fn_8028F324(m_ai->m_enemy) = Fn8040Vector3(0.0f, -1.0f, 0.0f);
    m_ai->field_0x74->field_0x2B0.Set(0);
    m_ai->field_0x28.fn_8019F9FC();
    if (m_ai->m_enemy->m_status->fn_8017B6F8() != 6) {
        m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8019B4C8(), true);
    }
    m_ai->field_0x74->fn_8029C7D0();
}

void EnemyAIState_EggShadowAndroidAI_Falling::Update() {
    fn_8017C684(m_ai->m_enemy)->x = fn_8040F314(fn_8017C684(m_ai->m_enemy)->x, 0.0f, 0.5f);
    fn_8017C684(m_ai->m_enemy)->z = fn_8040F314(fn_8017C684(m_ai->m_enemy)->z, 0.0f, 0.5f);
    if (m_ai->m_enemy->m_status->fn_8017B6F8() == 6 && m_ai->m_enemy->m_status->fn_8017B708()) {
        m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8019B4C8(), true);
    }
    float ground = m_ai->m_enemy->m_movement->fn_8019B458();
    if (fn_8017C690(m_ai->m_enemy)->y - ground < 10.0f) {
        m_ai->field_0x74->field_0x2B0.Reset(0);
        m_ai->field_0x74->fn_8029C764();
    }
    if (m_ai->m_enemy->m_status->fn_8017B700()) {
        m_ai->field_0x28.fn_8019F9F0();
        fn_8017C684(m_ai->m_enemy)->x = 0.0f;
        fn_8017C684(m_ai->m_enemy)->z = 0.0f;
        m_ai->fn_8019D428();
    }
}

void EnemyAIState_EggShadowAndroidAI_Falling::Exit() {
    m_ai->field_0x74->field_0x2B0.Reset(0);
    m_ai->field_0x28.fn_8019F9F0();
    m_ai->field_0x74->fn_8029C764();
}

} // namespace EggShadowAndroid
