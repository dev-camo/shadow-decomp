/* EmbeddedGun::AutoRifle and EmbeddedBazooka::Bazooka (class names and bases from RTTI): the
 * weapons built into the player character that CreateEmbeddedAutoRifle and CreateEmbeddedBazooka
 * create (USA (GUPE8P) 0x8034FD04-0x80350870). They fire from the owning player's motion nodes
 * instead of a weapon model. File name inferred from the two classes. Names of the factories and
 * non-virtual methods are inferred. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Effect/EffectElement.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerShadow.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Weapon/Bullet/BulletHit.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Weapon/WeaponCannonBase.h"
#include "Game/Weapon/WeaponGunBase.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Weapon/WeaponUtility.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The nodes of the player's motion that the weapons fire from: the shots start at the muzzle, and
 * the rifle's second effect plays at the other node (names inferred). */
static const Player::PlayerMotion::Node kMuzzleNode = Player::PlayerMotion::NODE_EXTRA_1;
static const Player::PlayerMotion::Node kRifleSecondNode = Player::PlayerMotion::NODE_EXTRA_2;

namespace EmbeddedGun {

class AutoRifle : public Weapon::WeaponGunBase {
  public:
    AutoRifle(const boost::weak_ptr<CharInfo> &owner,
              const boost::weak_ptr<Player::PlayerBase> &player);
    virtual ~AutoRifle();
    /* Returns the range of the auto rifle's bullet. */
    virtual float GetRange();
    virtual Vector3 GetGripOffset();
    virtual float GetShootReaction() {
        return 0.5f;
    }
    virtual float GetShootBrake() {
        return 0.0f;
    }
    /* Both shoot from the player's muzzle node when the player still exists, play the shot
     * effects, count the shot and return 0.1 (the muzzle node's matrix must be valid). */
    virtual float Shoot(const Vector3 &shooterVelocity);
    virtual float Shoot(const Vector3 &shooterVelocity, const Vector3 &target);

    /* Plays SE_WV10_AUTORIFLE and COMMON_EFFECT_GUN_GUN02 at muzzle and
     * COMMON_EFFECT_GUN_CARTRIDGE_B at second. */
    void PlayShotEffects(Matrix34 *muzzle, Matrix34 *second);

    /* 0x3C */ boost::weak_ptr<Player::PlayerBase> m_player;
};
CHECK_SIZEOF_GC(EmbeddedGun::AutoRifle, 0x44);
CHECK_SIZEOF_PS2(EmbeddedGun::AutoRifle, 0x60);

} // namespace EmbeddedGun

namespace EmbeddedBazooka {

class Bazooka : public Weapon::WeaponCannonBase {
  public:
    Bazooka(const boost::weak_ptr<CharInfo> &owner,
            const boost::weak_ptr<Player::PlayerBase> &player);
    virtual ~Bazooka();
    /* Returns the range of the bazooka's bullet. */
    virtual float GetRange();
    virtual Vector3 GetGripOffset();
    virtual float GetShootReaction();
    virtual float GetShootBrake();
    /* Fires from the player's muzzle node when the player still exists (the node's matrix must
     * be valid), plays the shot effects, counts the shot and returns 0.5. */
    virtual float Shoot();
    /* As WeaponCannonBase's, from the player's muzzle node; hits nothing when the player is gone or
     * the node has no matrix. */
    virtual Weapon::Bullet::BulletHit EstimateHit();
    /* Empty: Shoot plays the effects itself. */
    virtual void PlayShotEffects();

    /* Plays SE_WV21_BAZOOKA and COMMON_EFFECT_GUN_BAZOOKA at muzzle. */
    void PlayShotEffects(Matrix34 *muzzle);

    /* 0x3C */ boost::weak_ptr<Player::PlayerBase> m_player;
};
CHECK_SIZEOF_GC(EmbeddedBazooka::Bazooka, 0x44);
CHECK_SIZEOF_PS2(EmbeddedBazooka::Bazooka, 0x60);

} // namespace EmbeddedBazooka

namespace EmbeddedGun {

AutoRifle::AutoRifle(const boost::weak_ptr<CharInfo> &owner,
                     const boost::weak_ptr<Player::PlayerBase> &player)
    : WeaponGunBase(owner, Weapon::Kind::EmbeddedGun), m_player(player) {}

AutoRifle::~AutoRifle() {}

float AutoRifle::GetRange() {
    return g_autoRifleBulletDescription.range;
}

Vector3 AutoRifle::GetGripOffset() {
    return Vector3(0.0f, 0.0f, -3.1875f);
}

float AutoRifle::Shoot(const Vector3 &shooterVelocity) {
    if (!m_player.expired()) {
        Player::PlayerMotionNode *muzzle = m_player.lock()->m_motion->GetNode(kMuzzleNode);
        Player::PlayerMotionNode *second = m_player.lock()->m_motion->GetNode(kRifleSecondNode);
        g_autoRifleBulletDescription.create(
            Weapon::MakeBulletParam(this, muzzle->matrix, shooterVelocity));
        PlayShotEffects(muzzle->matrix, second->matrix);
        AddFiredCount(1);
    }
    return 0.1f;
}

float AutoRifle::Shoot(const Vector3 &shooterVelocity, const Vector3 &target) {
    if (!m_player.expired()) {
        Player::PlayerMotionNode *muzzle = m_player.lock()->m_motion->GetNode(kMuzzleNode);
        Player::PlayerMotionNode *second = m_player.lock()->m_motion->GetNode(kRifleSecondNode);
        g_autoRifleBulletDescription.create(
            Weapon::MakeBulletParam(this, muzzle->matrix, shooterVelocity, target));
        PlayShotEffects(muzzle->matrix, second->matrix);
        AddFiredCount(1);
    }
    return 0.1f;
}

void AutoRifle::PlayShotEffects(Matrix34 *muzzle, Matrix34 *second) {
    Vector3 position = GetTranslation(muzzle);
    AudioManager::Instance()->Play(SE_WV10_AUTORIFLE, &position, 0, SE_OPTION_POSITION);
    Weapon::PlayEffect(muzzle, COMMON_EFFECT_GUN_GUN02, m_owner);
    Weapon::PlayEffect(second, COMMON_EFFECT_GUN_CARTRIDGE_B, m_owner);
}

} // namespace EmbeddedGun

namespace EmbeddedBazooka {

Bazooka::Bazooka(const boost::weak_ptr<CharInfo> &owner,
                 const boost::weak_ptr<Player::PlayerBase> &player)
    : WeaponCannonBase(owner, Weapon::Kind::EmbeddedBazooka, 0), m_player(player) {}

Bazooka::~Bazooka() {}

float Bazooka::GetRange() {
    return g_bazookaBulletDescription.range;
}

Vector3 Bazooka::GetGripOffset() {
    return Vector3(0.0f, 0.0f, -3.1875f);
}

float Bazooka::Shoot() {
    if (!m_player.expired()) {
        Player::PlayerMotionNode *muzzle = m_player.lock()->m_motion->GetNode(kMuzzleNode);
        g_bazookaBulletDescription.create(Weapon::MakeBulletParam(this, muzzle->matrix));
        PlayShotEffects(muzzle->matrix);
        m_firedCount += 1;
    }
    return 0.5f;
}

Weapon::Bullet::BulletHit Bazooka::EstimateHit() {
    if (!m_player.expired()) {
        Player::PlayerMotionNode *muzzle = m_player.lock()->m_motion->GetNode(kMuzzleNode);
        if (muzzle->matrix) {
            return g_bazookaBulletDescription.estimateHit(
                Weapon::MakeBulletParam(this, muzzle->matrix), 2.0f);
        }
    }
    return Weapon::Bullet::BulletHit(false);
}

void Bazooka::PlayShotEffects() {}

void Bazooka::PlayShotEffects(Matrix34 *muzzle) {
    Vector3 position = GetTranslation(muzzle);
    AudioManager::Instance()->Play(SE_WV21_BAZOOKA, &position, 0, SE_OPTION_POSITION);
    Weapon::PlayEffect(muzzle, COMMON_EFFECT_GUN_BAZOOKA, m_owner);
}

} // namespace EmbeddedBazooka

boost::shared_ptr<Weapon::WeaponGunBase>
CreateEmbeddedAutoRifle(const boost::weak_ptr<CharInfo> &owner,
                        const boost::weak_ptr<Player::PlayerBase> &player) {
    return boost::shared_ptr<Weapon::WeaponGunBase>(new EmbeddedGun::AutoRifle(owner, player));
}

boost::shared_ptr<Weapon::WeaponCannonBase>
CreateEmbeddedBazooka(const boost::weak_ptr<CharInfo> &owner,
                      const boost::weak_ptr<Player::PlayerBase> &player) {
    return boost::shared_ptr<Weapon::WeaponCannonBase>(new EmbeddedBazooka::Bazooka(owner, player));
}

namespace EmbeddedBazooka {

float Bazooka::GetShootBrake() {
    return 1.0f;
}

float Bazooka::GetShootReaction() {
    return 1.0f;
}

} // namespace EmbeddedBazooka
