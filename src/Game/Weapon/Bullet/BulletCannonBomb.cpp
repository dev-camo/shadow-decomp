/* Weapon::Bullet::CannonBomb (class name from RTTI; USA (GUPE8P) 0x800544A8..0x80055484). File name
 * inferred from the class. Member names and non-virtual method names are inferred from the bodies.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Weapon/Bullet/BulletCannonBomb.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/AttackWeakList.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Math/Geometry.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliManager;

/* The parameters of an explosion (names inferred). */
struct CannonBombParams {
    /* 0x00 */ float damage;
    /* 0x04 */ float maxRadius;
    /* 0x08 */ u32 soundId;
    /* 0x0C */ int effectId;
    /* 0x10 */ float duration;
};
CHECK_SIZEOF(CannonBombParams, 0x14);

static const CannonBombParams s_cannonBombParams[Weapon::Bullet::CannonKind::Count] = {
    {4.0f, MetersToUnits(3.0f), SE_WV20_EXPLOSION02, COMMON_EFFECT_GUN_HIT_G, 0.5f},
    {8.0f, MetersToUnits(5.0f), SE_WV22_EXPLOSION03, COMMON_EFFECT_GUN_HIT_Z, 0.5f},
    {14.0f, MetersToUnits(10.0f), SE_WV24_EXPLOSION04, COMMON_EFFECT_GUN_HIT_T, 0.5f},
    {4.0f, MetersToUnits(4.0f), SE_WV26_EXPLOSION02, COMMON_EFFECT_GUN_HIT_Z, 0.5f},
    {8.0f, MetersToUnits(7.0f), SE_WV28_EXPLOSION03, COMMON_EFFECT_GUN_HIT_Z, 0.5f},
    {8.0f, MetersToUnits(5.0f), SE_WV22_EXPLOSION03, COMMON_EFFECT_GUN_HIT_Z, 0.5f},
    {4.0f, MetersToUnits(4.0f), SE_WV26_EXPLOSION02, COMMON_EFFECT_GUN_HIT_Z, 0.5f},
    {0.0f, MetersToUnits(0.0f), SE_WV26_EXPLOSION02, COMMON_EFFECT_GUN_HIT_Z, 0.5f},
    {0.0f, MetersToUnits(0.0f), SE_WV26_EXPLOSION02, COMMON_EFFECT_GUN_HIT_Z, 0.5f},
};

namespace Weapon {
namespace Bullet {

CannonBomb::CannonBomb(const BulletBase &parent, CannonKind::Id kind,
                       const boost::weak_ptr<CharaColliAttack> &prevAttack)
    : BulletBase(parent), m_kind(kind) {
    m_maxRadius = s_cannonBombParams[m_kind].maxRadius;
    m_timer = 0.0f;
    AudioManager::Instance()->Play(static_cast<u16>(s_cannonBombParams[m_kind].soundId),
                                   &m_motion.position, 0, SE_OPTION_POSITION);
    PlayEffect(m_motion.position, Vector3(0.0f, 1.0f, 0.0f), s_cannonBombParams[m_kind].effectId,
               parent.m_owner);
    SetupCollision(parent, s_cannonBombParams[m_kind].damage, prevAttack);
}

CannonBomb::~CannonBomb() {
    ClearCollision();
}

void CannonBomb::Update(float dt) {
    m_timer += dt;
    if (m_timer < s_cannonBombParams[m_kind].duration) {
        UpdateCollision();
    } else {
        delete this;
    }
}

void CannonBomb::SetupCollision(const BulletBase &parent, float damage,
                                const boost::weak_ptr<CharaColliAttack> &prevAttack) {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    if (m_colli) {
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
    if (attack) {
        attack->SetAttack(ATTACK_LEVEL_5, damage, ATTACK_KIND_EXPLOSION,
                          AttackCallback(boost::bind(&CannonBomb::OnHitBefore, this, _1)),
                          AttackCallback(boost::bind(&CannonBomb::OnHitAfter, this, _1)));
        if (!prevAttack.expired()) {
            attack->CopyHits(prevAttack);
        }
    }
    UpdateCollision();
}

void CannonBomb::ClearCollision() {
    if (m_colli) {
        m_colli.reset();
    }
}

void CannonBomb::UpdateCollision() {
    if (m_colli) {
        m_colli->SetPosition(m_motion.position);
        m_colli->SetSize(m_maxRadius * m_timer / s_cannonBombParams[m_kind].duration, 0.0f, 0.0f,
                         -2);
    }
}

void CannonBomb::OnHitBefore(AttackCallbackParam &param) {}

void CannonBomb::OnHitAfter(AttackCallbackParam &param) {
    boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());
    if (attack) {
        attack->AddHit(param.m_defender);
    }
}

void CannonBomb::Create(const BulletBase *parent, CannonKind::Id kind,
                        const boost::weak_ptr<CharaColliAttack> &prevAttack) {
    new CannonBomb(*parent, kind, prevAttack);
}

} // namespace Bullet
} // namespace Weapon
