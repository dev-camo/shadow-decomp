/* EmbeddedGun::AutoRifle and EmbeddedBazooka::Bazooka (class names and bases from RTTI): the
 * weapons built into the player character that fn_8034FED4 and fn_8034FD14 create (USA (GUPE8P)
 * 0x8034FD04-0x80350870). They fire from the owning player's motion nodes instead of a weapon
 * model. File name inferred from the two classes. Names of the non-virtual methods are inferred.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/EffectElement.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerShadow.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkResult_80051B58.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/WeaponCannonBase.h"
#include "Game/WeaponGunBase.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The player's motion nodes the weapons fire from: the shots start at the muzzle node, and the
 * rifle's second effect plays at the next node (indices from the bytes; names inferred). */
static const int kMuzzleNode = 0xC;
static const int kRifleSecondNode = 0xD;

namespace EmbeddedGun {

/* The weapon type of the rifle (passed to WeaponGunBase). */
static const int kAutoRifleType = 0x45;

class AutoRifle : public Weapon::WeaponGunBase {
  public:
    AutoRifle(const boost::weak_ptr<CharInfo> &owner,
              const boost::weak_ptr<Player::PlayerBase> &player);
    virtual ~AutoRifle();
    /* Returns the rifle bullet factory's float. */
    virtual float fn_8005CF14();
    virtual Fn8040Vector3 fn_8005CEF8();
    virtual float fn_8005CED4() {
        return 0.5f;
    }
    virtual float fn_8005CEB0() {
        return 0.0f;
    }
    /* Both shoot from the player's muzzle node when the player still exists, play the shot
     * effects, count the shot and return 0.1 (the muzzle node's matrix must be valid). */
    virtual float Shoot(const Fn8040Vector3 &arg);
    virtual float ShootAt(const Fn8040Vector3 &arg, const Fn8040Vector3 &target);

    /* Plays sound 0x200A and effect 0x152 at muzzle and effect 0xD0 at second. */
    void PlayShotEffects(Fn8040Matrix34 *muzzle, Fn8040Matrix34 *second);

    /* 0x3C */ boost::weak_ptr<Player::PlayerBase> m_player;
};
CHECK_SIZEOF(EmbeddedGun::AutoRifle, 0x44);

} // namespace EmbeddedGun

namespace EmbeddedBazooka {

/* The weapon type of the bazooka (passed to WeaponCannonBase). */
static const int kBazookaType = 0x46;

class Bazooka : public Weapon::WeaponCannonBase {
  public:
    Bazooka(const boost::weak_ptr<CharInfo> &owner,
            const boost::weak_ptr<Player::PlayerBase> &player);
    virtual ~Bazooka();
    /* Returns the bazooka bullet factory's float. */
    virtual float fn_8005CF14();
    virtual Fn8040Vector3 fn_8005CEF8();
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
    void PlayShotEffects(Fn8040Matrix34 *muzzle);

    /* 0x3C */ boost::weak_ptr<Player::PlayerBase> m_player;
};
CHECK_SIZEOF(EmbeddedBazooka::Bazooka, 0x44);

} // namespace EmbeddedBazooka

namespace EmbeddedGun {

AutoRifle::AutoRifle(const boost::weak_ptr<CharInfo> &owner,
                     const boost::weak_ptr<Player::PlayerBase> &player)
    : WeaponGunBase(owner, kAutoRifleType), m_player(player) {}

AutoRifle::~AutoRifle() {}

float AutoRifle::fn_8005CF14() {
    return g_bulletGunFactory2.field_0x10;
}

Fn8040Vector3 AutoRifle::fn_8005CEF8() {
    return Fn8040Vector3(0.0f, 0.0f, -3.1875f);
}

float AutoRifle::Shoot(const Fn8040Vector3 &arg) {
    if (!m_player.expired()) {
        Player::UnkMotionRecord_800AAB74 *muzzle =
            m_player.lock()->field_0x230->fn_800AA760(kMuzzleNode);
        Player::UnkMotionRecord_800AAB74 *second =
            m_player.lock()->field_0x230->fn_800AA760(kRifleSecondNode);
        {
            const UnkParams_80051D10 &params = fn_80069424(this, muzzle->field_0x0, arg);
            g_bulletGunFactory2.create(&params);
        }
        PlayShotEffects(muzzle->field_0x0, second->field_0x0);
        fn_8005EB94(1);
    }
    return 0.1f;
}

float AutoRifle::ShootAt(const Fn8040Vector3 &arg, const Fn8040Vector3 &target) {
    if (!m_player.expired()) {
        Player::UnkMotionRecord_800AAB74 *muzzle =
            m_player.lock()->field_0x230->fn_800AA760(kMuzzleNode);
        Player::UnkMotionRecord_800AAB74 *second =
            m_player.lock()->field_0x230->fn_800AA760(kRifleSecondNode);
        {
            const UnkParams_80051D10 &params = fn_80069298(this, muzzle->field_0x0, arg, target);
            g_bulletGunFactory2.create(&params);
        }
        PlayShotEffects(muzzle->field_0x0, second->field_0x0);
        fn_8005EB94(1);
    }
    return 0.1f;
}

void AutoRifle::PlayShotEffects(Fn8040Matrix34 *muzzle, Fn8040Matrix34 *second) {
    Fn8040Vector3 position = fn_8040FB08(muzzle);
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x200A, &position, 0, 1);
    fn_8005E418(muzzle, 0x152, m_owner);
    fn_8005E418(second, 0xD0, m_owner);
}

} // namespace EmbeddedGun

namespace EmbeddedBazooka {

Bazooka::Bazooka(const boost::weak_ptr<CharInfo> &owner,
                 const boost::weak_ptr<Player::PlayerBase> &player)
    : WeaponCannonBase(owner, kBazookaType, 0), m_player(player) {}

Bazooka::~Bazooka() {}

float Bazooka::fn_8005CF14() {
    return g_bulletCannonFactory1.field_0x10;
}

Fn8040Vector3 Bazooka::fn_8005CEF8() {
    return Fn8040Vector3(0.0f, 0.0f, -3.1875f);
}

float Bazooka::fn_8005E07C() {
    if (!m_player.expired()) {
        Player::UnkMotionRecord_800AAB74 *muzzle =
            m_player.lock()->field_0x230->fn_800AA760(kMuzzleNode);
        {
            const UnkParams_80051D10 &params = fn_80069540(this, muzzle->field_0x0);
            g_bulletCannonFactory1.create(&params);
        }
        PlayShotEffects(muzzle->field_0x0);
        field_0x38 += 1;
    }
    return 0.5f;
}

UnkResult_80051B58 Bazooka::fn_8005E014() {
    if (!m_player.expired()) {
        Player::UnkMotionRecord_800AAB74 *muzzle =
            m_player.lock()->field_0x230->fn_800AA760(kMuzzleNode);
        if (muzzle->field_0x0 != 0) {
            return g_bulletCannonFactory1.field_0xC(fn_80069540(this, muzzle->field_0x0), 2.0f);
        }
    }
    return UnkResult_80051B58(false);
}

void Bazooka::PlayShotEffects() {}

void Bazooka::PlayShotEffects(Fn8040Matrix34 *muzzle) {
    Fn8040Vector3 position = fn_8040FB08(muzzle);
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x2015, &position, 0, 1);
    fn_8005E418(muzzle, 0xF7, m_owner);
}

} // namespace EmbeddedBazooka

boost::shared_ptr<Weapon::WeaponGunBase>
fn_8034FED4(const boost::weak_ptr<CharInfo> &owner,
            const boost::weak_ptr<Player::PlayerBase> &player) {
    return boost::shared_ptr<Weapon::WeaponGunBase>(new EmbeddedGun::AutoRifle(owner, player));
}

boost::shared_ptr<Weapon::WeaponCannonBase>
fn_8034FD14(const boost::weak_ptr<CharInfo> &owner,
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
