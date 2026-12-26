/* EmbeddedGun::AutoRifle and EmbeddedBazooka::Bazooka (class names and bases from RTTI): the
 * weapons built into the player character that CreateEmbeddedAutoRifle and CreateEmbeddedBazooka
 * create (USA (GUPE8P) 0x8034FD04-0x80350870). They fire from the owning player's motion nodes
 * instead of a weapon model. File name inferred from the two classes. Names of the factories and
 * non-virtual methods are inferred. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/EffectElement.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerShadow.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkResult_80051B58.h"
#include "Game/AudioManager.h"
#include "Game/WeaponCannonBase.h"
#include "Game/WeaponGunBase.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The nodes of the player's motion that the weapons fire from: the shots start at the muzzle, and
 * the rifle's second effect plays at the other node (names inferred). */
static const Player::PlayerMotion::Node kMuzzleNode = Player::PlayerMotion::NODE_EXTRA_1;
static const Player::PlayerMotion::Node kRifleSecondNode = Player::PlayerMotion::NODE_EXTRA_2;

namespace EmbeddedGun {

/* The weapon kind of the rifle (passed to WeaponGunBase). */
static const int kAutoRifleKind = 0x45;

class AutoRifle : public Weapon::WeaponGunBase {
  public:
    AutoRifle(const boost::weak_ptr<CharInfo> &owner,
              const boost::weak_ptr<Player::PlayerBase> &player);
    virtual ~AutoRifle();
    /* Returns the rifle bullet factory's float. */
    virtual float fn_8005CF14();
    virtual Vector3 fn_8005CEF8();
    virtual float fn_8005CED4() {
        return 0.5f;
    }
    virtual float fn_8005CEB0() {
        return 0.0f;
    }
    /* Both shoot from the player's muzzle node when the player still exists, play the shot
     * effects, count the shot and return 0.1 (the muzzle node's matrix must be valid). */
    virtual float Shoot(const Vector3 &arg);
    virtual float ShootAt(const Vector3 &arg, const Vector3 &target);

    /* Plays sound 0x200A and effect 0x152 at muzzle and effect 0xD0 at second. */
    void PlayShotEffects(Matrix34 *muzzle, Matrix34 *second);

    /* 0x3C */ boost::weak_ptr<Player::PlayerBase> m_player;
};
CHECK_SIZEOF(EmbeddedGun::AutoRifle, 0x44);

} // namespace EmbeddedGun

namespace EmbeddedBazooka {

/* The weapon kind of the bazooka (passed to WeaponCannonBase). */
static const int kBazookaKind = 0x46;

class Bazooka : public Weapon::WeaponCannonBase {
  public:
    Bazooka(const boost::weak_ptr<CharInfo> &owner,
            const boost::weak_ptr<Player::PlayerBase> &player);
    virtual ~Bazooka();
    /* Returns the bazooka bullet factory's float. */
    virtual float fn_8005CF14();
    virtual Vector3 fn_8005CEF8();
    virtual float fn_8005CED4();
    virtual float fn_8005CEB0();
    /* Fires from the player's muzzle node when the player still exists (the node's matrix must
     * be valid), plays the shot effects, counts the shot and returns 0.5. */
    virtual float fn_8005E07C();
    /* As WeaponCannonBase's, from the player's muzzle node; returns UnkResult_80051B58(false)
     * when the player is gone or the node has no matrix. */
    virtual UnkResult_80051B58 fn_8005E014();
    /* Empty: fn_8005E07C plays the effects itself. */
    virtual void PlayShotEffects();

    /* Plays sound 0x2015 and effect 0xF7 at muzzle. */
    void PlayShotEffects(Matrix34 *muzzle);

    /* 0x3C */ boost::weak_ptr<Player::PlayerBase> m_player;
};
CHECK_SIZEOF(EmbeddedBazooka::Bazooka, 0x44);

} // namespace EmbeddedBazooka

namespace EmbeddedGun {

AutoRifle::AutoRifle(const boost::weak_ptr<CharInfo> &owner,
                     const boost::weak_ptr<Player::PlayerBase> &player)
    : WeaponGunBase(owner, kAutoRifleKind), m_player(player) {}

AutoRifle::~AutoRifle() {}

float AutoRifle::fn_8005CF14() {
    return g_bulletGunFactory2.field_0x10;
}

Vector3 AutoRifle::fn_8005CEF8() {
    return Vector3(0.0f, 0.0f, -3.1875f);
}

float AutoRifle::Shoot(const Vector3 &arg) {
    if (!m_player.expired()) {
        Player::PlayerMotionNode *muzzle = m_player.lock()->m_motion->GetNode(kMuzzleNode);
        Player::PlayerMotionNode *second = m_player.lock()->m_motion->GetNode(kRifleSecondNode);
        {
            const UnkParams_80051D10 &params = fn_80069424(this, muzzle->matrix, arg);
            g_bulletGunFactory2.create(&params);
        }
        PlayShotEffects(muzzle->matrix, second->matrix);
        fn_8005EB94(1);
    }
    return 0.1f;
}

float AutoRifle::ShootAt(const Vector3 &arg, const Vector3 &target) {
    if (!m_player.expired()) {
        Player::PlayerMotionNode *muzzle = m_player.lock()->m_motion->GetNode(kMuzzleNode);
        Player::PlayerMotionNode *second = m_player.lock()->m_motion->GetNode(kRifleSecondNode);
        {
            const UnkParams_80051D10 &params = fn_80069298(this, muzzle->matrix, arg, target);
            g_bulletGunFactory2.create(&params);
        }
        PlayShotEffects(muzzle->matrix, second->matrix);
        fn_8005EB94(1);
    }
    return 0.1f;
}

void AutoRifle::PlayShotEffects(Matrix34 *muzzle, Matrix34 *second) {
    Vector3 position = GetTranslation(muzzle);
    AudioManager::Instance()->Play(0x200A, &position, 0, SE_OPTION_POSITION);
    fn_8005E418(muzzle, 0x152, m_owner);
    fn_8005E418(second, 0xD0, m_owner);
}

} // namespace EmbeddedGun

namespace EmbeddedBazooka {

Bazooka::Bazooka(const boost::weak_ptr<CharInfo> &owner,
                 const boost::weak_ptr<Player::PlayerBase> &player)
    : WeaponCannonBase(owner, kBazookaKind, 0), m_player(player) {}

Bazooka::~Bazooka() {}

float Bazooka::fn_8005CF14() {
    return g_bulletCannonFactory1.field_0x10;
}

Vector3 Bazooka::fn_8005CEF8() {
    return Vector3(0.0f, 0.0f, -3.1875f);
}

float Bazooka::fn_8005E07C() {
    if (!m_player.expired()) {
        Player::PlayerMotionNode *muzzle = m_player.lock()->m_motion->GetNode(kMuzzleNode);
        {
            const UnkParams_80051D10 &params = fn_80069540(this, muzzle->matrix);
            g_bulletCannonFactory1.create(&params);
        }
        PlayShotEffects(muzzle->matrix);
        field_0x38 += 1;
    }
    return 0.5f;
}

UnkResult_80051B58 Bazooka::fn_8005E014() {
    if (!m_player.expired()) {
        Player::PlayerMotionNode *muzzle = m_player.lock()->m_motion->GetNode(kMuzzleNode);
        if (muzzle->matrix != 0) {
            return g_bulletCannonFactory1.field_0xC(fn_80069540(this, muzzle->matrix), 2.0f);
        }
    }
    return UnkResult_80051B58(false);
}

void Bazooka::PlayShotEffects() {}

void Bazooka::PlayShotEffects(Matrix34 *muzzle) {
    Vector3 position = GetTranslation(muzzle);
    AudioManager::Instance()->Play(0x2015, &position, 0, SE_OPTION_POSITION);
    fn_8005E418(muzzle, 0xF7, m_owner);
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

float Bazooka::fn_8005CEB0() {
    return 1.0f;
}

float Bazooka::fn_8005CED4() {
    return 1.0f;
}

} // namespace EmbeddedBazooka
