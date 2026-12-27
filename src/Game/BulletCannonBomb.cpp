/* Weapon::Bullet::CannonBomb (class name from RTTI; USA (GUPE8P) 0x800544A8..0x80055484, folding
 * Game/fn_80054DD0.cpp). File name inferred from the class. Member names and non-virtual method
 * names are inferred from the bodies. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/BulletCannonBomb.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/MetersToUnits.h"
#include "Game/UnkAttackList_8005A8C0.h"
#include "Game/AudioManager.h"
#include "Game/CharaColliManager.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliManager;

/* Per-kind explosion parameters (placeholder type/field names inferred from usage). */
struct UnkCannonBombParam_8051DA28 {
    /* 0x00 */ float attackPower;
    /* 0x04 */ float maxRadius;
    /* 0x08 */ u32 soundId;
    /* 0x0C */ int effectId;
    /* 0x10 */ float duration;
};
CHECK_SIZEOF(UnkCannonBombParam_8051DA28, 0x14);

static const UnkCannonBombParam_8051DA28 s_bombParams[9] = {
    {4.0f, MetersToUnits(3.0f), 0x2014, 0x100, 0.5f},
    {8.0f, MetersToUnits(5.0f), 0x2016, 0x106, 0.5f},
    {14.0f, MetersToUnits(10.0f), 0x2018, 0x135, 0.5f},
    {4.0f, MetersToUnits(4.0f), 0x201A, 0x106, 0.5f},
    {8.0f, MetersToUnits(7.0f), 0x201C, 0x106, 0.5f},
    {8.0f, MetersToUnits(5.0f), 0x2016, 0x106, 0.5f},
    {4.0f, MetersToUnits(4.0f), 0x201A, 0x106, 0.5f},
    {0.0f, MetersToUnits(0.0f), 0x201A, 0x106, 0.5f},
    {0.0f, MetersToUnits(0.0f), 0x201A, 0x106, 0.5f},
};

namespace Weapon {
namespace Bullet {

CannonBomb::CannonBomb(const BulletBase &parent, int kind,
                       const boost::weak_ptr<CharaColliAttack> &prevAttack)
    : BulletBase(parent), m_kind(kind) {
    m_maxRadius = s_bombParams[m_kind].maxRadius;
    m_timer = 0.0f;
    AudioManager::Instance()->Play(static_cast<u16>(s_bombParams[m_kind].soundId),
                                   &m_motion.position, 0, SE_OPTION_POSITION);
    fn_8005E32C(m_motion.position, Vector3(0.0f, 1.0f, 0.0f), s_bombParams[m_kind].effectId,
                parent.m_owner);
    SetupCollision(parent, prevAttack, s_bombParams[m_kind].attackPower);
}

CannonBomb::~CannonBomb() {
    ClearCollision();
}

void CannonBomb::Update(float dt) {
    m_timer += dt;
    if (m_timer < s_bombParams[m_kind].duration) {
        UpdateCollision();
    } else {
        delete this;
    }
}

void CannonBomb::SetupCollision(const BulletBase &parent,
                                const boost::weak_ptr<CharaColliAttack> &prevAttack,
                                float attackPower) {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    if (m_colli.get() != 0) {
        ClearCollision();
    }

    /* The original passes an uninitialised stack vector to CreateSphere (whose initial position is
     * overwritten immediately by UpdateCollision below); portable builds initialise it. */
    Vector3 pos;
#ifndef SHADOW_MATCHING
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
#endif
    m_colli =
        manager->CreateSphere(pos, 0.0f, 0, parent.m_cullingGroup, 0, parent.m_owner, g_zeroVector);
    m_attack = manager->CreateAttack(m_colli);

    boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());
    if (attack.get() != 0) {
        attack->fn_80054DD0(5, attackPower, 0x200,
                            AttackCallback(boost::bind(&CannonBomb::OnAttackCallback0, this, _1)),
                            AttackCallback(boost::bind(&CannonBomb::OnAttackCallback1, this, _1)));
        if (!prevAttack.expired()) {
            attack->fn_80054C6C(prevAttack);
        }
    }
    UpdateCollision();
}

void CannonBomb::ClearCollision() {
    if (m_colli.get() != 0) {
        m_colli.reset();
    }
}

void CannonBomb::UpdateCollision() {
    if (m_colli.get() != 0) {
        m_colli->SetPosition(m_motion.position);
        m_colli->SetSize(m_maxRadius * m_timer / s_bombParams[m_kind].duration, -2, 0.0f, 0.0f);
    }
}

void CannonBomb::OnAttackCallback0(AttackCallbackParam &param) {}

void CannonBomb::OnAttackCallback1(AttackCallbackParam &param) {
    boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());
    if (attack.get() != 0) {
        attack->fn_800532F8(param.field_0x8);
    }
}

void CannonBomb::Create(const BulletBase *parent, int kind,
                        const boost::weak_ptr<CharaColliAttack> &prevAttack) {
    new CannonBomb(*parent, kind, prevAttack);
}

} // namespace Bullet
} // namespace Weapon
