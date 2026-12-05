/* GunRobotAI, the AI of the GUN_ROBOT enemy, and its WeaponAttack state (class names from RTTI);
 * original filename unknown. */
#include "Game/GunRobotAI.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemySetFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/GunRobot.h"
#include "Game/TEnemyAIState.h"
#include "layout_check.h"

class EnemyAIState_GunRobotAI_WeaponAttack : public TEnemyAIState {
  public:
    EnemyAIState_GunRobotAI_WeaponAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunRobotAI_WeaponAttack *Instance();

    /* 0x4 */ GunRobotAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunRobotAI_WeaponAttack, 0x8);

EnemyAIState_GunRobotAI_WeaponAttack::EnemyAIState_GunRobotAI_WeaponAttack() : m_ai(0) {}

void EnemyAIState_GunRobotAI_WeaponAttack::SetOwner(EnemyBaseAI *ai) {
    GunRobotAI *owner = dynamic_cast<GunRobotAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

GunRobotAI::GunRobotAI() {
    field_0x7C = dynamic_cast<GunRobot *>(m_enemy->m_display);
}

GunRobotAI::~GunRobotAI() {}

void GunRobotAI::fn_8019D4D8() {
    switch (field_0x7C->fn_801954DC()) {
    case 0:
        if (field_0x7C->fn_8017C3CC() == 0) {
            field_0x28.fn_8019F944(EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Instance());
        } else {
            field_0x28.fn_8019F944(EnemyAIState_EnemyWalkerAI_WaitAction_Moving::Instance());
        }
        break;
    case 1:
    case 2:
    case 3:
        field_0x28.fn_8019F944(EnemyAIState_EnemyWalkerAI_ReturnHome::Instance());
        break;
    default:
        field_0x28.fn_8019F944(EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Instance());
        break;
    }
}

void GunRobotAI::fn_8019D428() {
    if (field_0x7C->fn_8017C3CC() == 0) {
        field_0x28.fn_8019F944(EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Instance());
    } else {
        field_0x28.fn_8019F944(EnemyAIState_EnemyWalkerAI_WaitAction_Moving::Instance());
    }
}

void GunRobotAI::fn_8019D278() {
    field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Caution::Instance());
}

EnemyAIState_GunRobotAI_WeaponAttack *EnemyAIState_GunRobotAI_WeaponAttack::Instance() {
    static EnemyAIState_GunRobotAI_WeaponAttack instance;
    return &instance;
}

void GunRobotAI::fn_8019D1C8() {
    field_0x28.fn_8019F944(EnemyAIState_GunRobotAI_WeaponAttack::Instance());
}

void GunRobotAI::fn_8019CCB4() {
    m_enemy->m_display->fn_801834D4();
    m_enemy->m_set->fn_80180BE4();
}

void EnemyAIState_GunRobotAI_WeaponAttack::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x7C->fn_8017FA78(), true);
    m_ai->field_0x24 = 0;
}

void EnemyAIState_GunRobotAI_WeaponAttack::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x7C->fn_8017EE98(), true);
            m_ai->m_enemy->fn_8017DE10(
                fn_8019AADC(m_ai->field_0x7C, fn_8017C690(m_ai->m_enemy), 30.0f));
            m_ai->field_0x24++;
        }
        break;
    case 1: {
        const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
        if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
            m_ai->fn_8019D428();
        } else if (m_ai->field_0x7C->fn_8019AD0C()) {
            fn_8019B0B0(m_ai->m_enemy, m_ai->field_0x38.fn_8019F65C());
            m_ai->field_0x24++;
        }
        break;
    }
    case 2:
        if (m_ai->field_0x7C->fn_8019ABF4()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x7C->fn_8017FA78(), true);
            m_ai->field_0x24 = 0;
        }
        break;
    }
}

void EnemyAIState_GunRobotAI_WeaponAttack::Exit() {}

/* Matching workaround: placeholder storage for the last 12 twelve-byte slots of this file's .bss
 * (USA (GUPE8P) 0x805808A0-0x80580930). The .bss holds the destructor records of the state
 * accessors' instance statics, and the linker keeps it whole because fn_8019D4D8 forms the address
 * of its start (0x80580780) as a base. The WeaponAttack state's record, which its accessor
 * registers (0x8018629C), is the last identified one (0x80580894), and the .bss ends 12 slots after
 * it; nothing in the DOL reads or writes those slots or identifies what they hold. Revisit when the
 * objects they belong to are identified. */
static UnkEnemyAIRecord s_unkRecordsTail[12];
