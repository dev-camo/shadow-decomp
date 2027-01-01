/* Laser (class name from RTTI, with Weapon::Bullet::BulletBase as its only direct base): the shot
 * of the laser weapons. The file name and unnamed namespace come from the RTTI name
 * "@unnamed@BulletLaser_cpp@::Laser". The shot flies along its motion with an attack object and an
 * effect, plays a hit effect where it hits and, for hits that reflect it, either passes the hit to
 * the parameters' motion callback or reflects its velocity off the hit's normal. Member names and
 * the names of the methods other than the destructor and Update are inferred. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first).
 *
 * The attack object's two callbacks are boost::function objects built with
 * boost::bind(&Laser::OnHitBefore, this, _1) and the same for OnHitAfter; their manager, invoker
 * and copy functions come from the boost headers. */
#include "Game/Weapon/Bullet/BulletBase.h"
#include "Game/Weapon/Bullet/BulletMark.h"
#include "Game/Weapon/Bullet/BulletUtility.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Player/LaserReflectEventArgs.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Weapon/Bullet/BulletHit.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Effect::System::EffectElement;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

static Weapon::Bullet::BulletPosition AdvanceMotion(const Weapon::Bullet::BulletPosition &motion,
                                                    float dt);

namespace {

/* The kinds of the lasers: the index into s_laserParams. An enumeration in the original too: the
 * value is a word in the GameCube releases (USA (GUPE8P) 0x8022104C) and a single byte in the PS2
 * release (SLUS-21261, 0x4E8698), as the enumerations of the two compilers are. The names are
 * inferred. */
namespace LaserKind {
enum Id {
    LaserRifle = 0,
    Splitter,
    Reflector,
    OmochaoGun01,
    OmochaoGun02,

    Count
};
} // namespace LaserKind

/* The parameters of a kind (names inferred from their uses). */
struct LaserParams {
    /* What a hit takes from the health. */
    /* 0x00 */ float damage;
    /* The speed of the motion, also stored in m_speed of the attack callback's parameter. */
    /* 0x04 */ float speed;
    /* The distance after which the shot destroys itself. */
    /* 0x08 */ float range;
    /* The number of reflecting hits that destroys the shot. */
    /* 0x0C */ int maxReflections;
    /* The effect that follows the shot. */
    /* 0x10 */ int effectId;
    /* The effect requested at a hit; none when negative. */
    /* 0x14 */ int hitEffectId;
    /* The mark that a hit leaves. */
    /* 0x18 */ Weapon::Bullet::MarkKind::Id markKind;
};
CHECK_SIZEOF(LaserParams, 0x1C);

class Laser : public Weapon::Bullet::BulletBase {
  public:
    Laser(const Weapon::Bullet::BulletParam &params, LaserKind::Id kind);
    virtual ~Laser();
    /* Moves the motion by velocity * dt, adds the step's length to m_distance and tests the attack
     * along the step with TestLaserHit, which stops at the first hit. At any hit it requests the
     * hit effects and takes the previous motion moved to the hit's position. A hit on a surface
     * (m_isSurface) counts against maxReflections and destroys the shot when that is reached. For
     * every hit that remains, the new motion comes from the motion callback when it is set;
     * otherwise the velocity is reflected off the hit's normal. The effect is then restarted along
     * the new velocity, and only after a hit on a surface is the attack object recreated. The shot
     * is destroyed once m_distance reaches m_range. */
    virtual void Update(float dt);

    /* Requests the kind's hit effect, when it has one, at the hit's position along its normal, and
     * leaves the kind's mark (PlayMark). */
    void PlayHitEffect(const Weapon::Bullet::BulletHit &hit);
    /* Creates the attack object with the two callbacks and the kind's damage. The callbacks hold
     * this raw Laser pointer: the shot must stay alive while the attack object can run them. */
    void StartAttack();
    /* Stops the current effect and plays effect id at the motion's position along its velocity. */
    void StartEffect(int id);
    /* When the effect has not expired, requests its stop and releases it. */
    void StopEffect();
    /* While the effect locks: when it is no longer active, releases it; otherwise moves it to the
     * motion's position and rotation. */
    void UpdateEffect();
    /* The two callbacks that Weapon::Bullet::CreateAttack gives the attack object. OnHitBefore
     * stores the normalised velocity in the parameter's m_direction and the kind's speed in
     * m_speed. OnHitAfter passes m_defender to AddHit of the attack object when there is one,
     * copies m_result to m_attackResult of the payload and, when it is ATTACK_RESULT_DAMAGED,
     * ATTACK_RESULT_DESTROYED or ATTACK_RESULT_BLOCKED, sets its m_isHit. */
    void OnHitBefore(AttackCallbackParam &param);
    void OnHitAfter(AttackCallbackParam &param);

    /* The kind's range, copied by the constructor. */
    /* 0x3C */ float m_range;
    /* Only the create functions construct a Laser, and nothing checks the index. */
    /* 0x40 */ LaserKind::Id m_kind;
    /* The number of reflecting hits so far. */
    /* 0x44 */ int m_reflections;
    /* 0x48 */ boost::shared_ptr<CharaColliAttack> m_attack;
    /* 0x50 */ boost::weak_ptr<EffectElement> m_effect;
    /* A copy of the parameters' m_reflectCallback. */
    /* 0x58 */ LaserReflectCallbackHolder m_reflectCallback;
};
CHECK_SIZEOF_GC(Laser, 0x64);
CHECK_SIZEOF_PS2(Laser, 0x90);

/* The speeds (names inferred). */
const float s_laserRifleSpeed = MetersToUnits(100.0f);
const float s_splitterSpeed = MetersToUnits(50.0f);
const float s_reflectorSpeed = MetersToUnits(100.0f);
const float s_omochaoGunSpeed = MetersToUnits(30.0f);

const LaserParams s_laserParams[LaserKind::Count] = {
    {3.0f, s_laserRifleSpeed, MetersToUnits(30.0f), 0, COMMON_EFFECT_GUN_BULLET_LASER,
     COMMON_EFFECT_GUN_HIT_LASER, Weapon::Bullet::MarkKind::GunLaser},
    {4.0f, s_splitterSpeed, MetersToUnits(40.0f), 0, COMMON_EFFECT_BK_BL_SPLITTER,
     COMMON_EFFECT_BK_HIT_SPLITTER, Weapon::Bullet::MarkKind::BkSplit},
    {5.0f, s_reflectorSpeed, MetersToUnits(80.0f), 2, COMMON_EFFECT_BK_BL_REFRACTOR,
     COMMON_EFFECT_BK_HIT_REFRACTOR, Weapon::Bullet::MarkKind::BkRefract},
    {6.0f, s_omochaoGunSpeed, MetersToUnits(80.0f), 10, COMMON_EFFECT_SPCL_BL_CHAO,
     COMMON_EFFECT_SPCL_HIT_CHAO, Weapon::Bullet::MarkKind::None},
    {10.0f, s_omochaoGunSpeed, MetersToUnits(80.0f), 10, COMMON_EFFECT_SPCL_BL_CHAO,
     COMMON_EFFECT_SPCL_HIT_CHAO_LV2, Weapon::Bullet::MarkKind::None},
};

} // namespace

namespace {

Laser::Laser(const Weapon::Bullet::BulletParam &params, LaserKind::Id kind)
    : BulletBase(params), m_kind(kind) {
    const LaserParams &info = s_laserParams[m_kind];

    m_range = info.range;
    m_motion = Weapon::Bullet::InitMotion(params, info.speed);
    m_reflectCallback = params.m_reflectCallback;
    m_reflections = 0;

    StartEffect(info.effectId);
    StartAttack();

    /* TestMuzzleHit tests the segment that begins at the line's point nearest to the owner and ends
     * at the muzzle; it finds nothing when the owner has expired. A hit there destroys the shot at
     * once. */
    Weapon::Bullet::BulletHit hit = Weapon::Bullet::TestMuzzleHit(params, m_cullingGroup, m_attack);

    if (hit.m_isHit) {
        PlayHitEffect(hit);
        /* Nothing holds the shot yet: the create functions discard the pointer that new returns, so
         * the constructor may destroy it. */
        delete this;
        return;
    }
}

Laser::~Laser() {
    StopEffect();
}

void Laser::Update(float dt) {
    Weapon::Bullet::BulletPosition next = AdvanceMotion(m_motion, dt);

    m_distance += Distance(next.position, m_motion.position);

    {
        Weapon::Bullet::BulletHit hit = Weapon::Bullet::TestLaserHit(
            m_cullingGroup, &m_motion.position, &next.position, m_attack, true);

        if (hit.m_isHit) {
            PlayHitEffect(hit);
            next = m_motion;
            next.position = hit.m_position;

            if (hit.m_isSurface) {
                m_reflections++;
                if (m_reflections >= s_laserParams[m_kind].maxReflections) {
                    delete this;
                    return;
                }
            }

            if (m_reflectCallback) {
                Weapon::Bullet::LaserReflectEventArgs args(hit, m_motion, next);
                next = m_reflectCallback(args);
            } else {
                /* The reflection is exact only for a unit normal; nothing normalises the hit's
                 * normal here. */
                const Vector3 &normal = hit.m_normal;
                next.velocity = m_motion.velocity - normal * Dot(m_motion.velocity, normal) * 2.0f;
            }

            m_motion = next;
            UpdateEffect();

            next.rotation = AnglesToRotation(ForwardToAngles(-next.velocity));
            StartEffect(s_laserParams[m_kind].effectId);

            if (hit.m_isSurface) {
                StartAttack();
            }
        }
    }

    m_motion = next;
    UpdateEffect();

    if (m_distance >= m_range) {
        delete this;
    }
}

} // namespace

/* Returns motion with its position moved by velocity * dt (name inferred). The original has local
 * copies of the same function in three other files (USA (GUPE8P) 0x800561E4, 0x80059F5C and
 * 0x802F1F48, the last in BulletChaosSpear.cpp). As there, it is defined between Update and
 * PlayHitEffect, which places it between them in the object, and its symbol is at global scope,
 * so the namespace is closed around it. */
static Weapon::Bullet::BulletPosition AdvanceMotion(const Weapon::Bullet::BulletPosition &motion,
                                                    float dt) {
    return Weapon::Bullet::BulletPosition(motion.position + motion.velocity * dt, motion.velocity,
                                          motion.rotation);
}

namespace {

void Laser::PlayHitEffect(const Weapon::Bullet::BulletHit &hit) {
    if (s_laserParams[m_kind].hitEffectId >= 0) {
        Weapon::PlayEffect(hit.m_position, hit.m_normal, s_laserParams[m_kind].hitEffectId,
                           m_owner);
    }
    Weapon::Bullet::PlayMark(s_laserParams[m_kind].markKind, hit);
}

void Laser::StartAttack() {
    const LaserParams &info = s_laserParams[m_kind];

    m_attack = Weapon::Bullet::CreateAttack(
        m_side, m_owner, AttackCallback(boost::bind(&Laser::OnHitBefore, this, _1)),
        AttackCallback(boost::bind(&Laser::OnHitAfter, this, _1)), info.damage);
}

void Laser::StartEffect(int id) {
    StopEffect();
    m_effect = Weapon::PlayEffect(m_motion.position, m_motion.velocity, id, m_owner);
}

void Laser::StopEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
        m_effect.reset();
    }
}

void Laser::UpdateEffect() {
    boost::shared_ptr<EffectElement> effect(m_effect.lock());

    if (effect) {
        if (!effect->IsActive()) {
            m_effect.reset();
        } else {
            effect->SetBasePosition(m_motion.position);
            effect->SetBaseRotation(
                Vector3(m_motion.rotation.x, m_motion.rotation.y, m_motion.rotation.z));
        }
    }
}

void Laser::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = m_motion.velocity.Normalized();
    param.m_speed = s_laserParams[m_kind].speed;
}

void Laser::OnHitAfter(AttackCallbackParam &param) {
    if (m_attack) {
        m_attack->AddHit(param.m_defender);
    }

    /* The laser's test passes its BulletHit as the payload, used without a check. */
    Weapon::Bullet::BulletHit *result = static_cast<Weapon::Bullet::BulletHit *>(param.m_payload);

    result->m_attackResult = param.m_result;
    /* Nothing is set here for an object that ignores the attack, but the laser stops at it all the
     * same: Update calls TestLaserHit with stopAtHit, which sets m_isHit after the callbacks. */
    switch (param.m_result) {
    case ATTACK_RESULT_DAMAGED:
    case ATTACK_RESULT_DESTROYED:
    case ATTACK_RESULT_BLOCKED:
        result->m_isHit = true;
        break;
    case ATTACK_RESULT_IGNORED:
        break;
    }
}

void CreateLaserRifleBullet(const Weapon::Bullet::BulletParam &params) {
    new Laser(params, LaserKind::LaserRifle);
}

void CreateSplitterBullet(const Weapon::Bullet::BulletParam &params) {
    new Laser(params, LaserKind::Splitter);
}

void CreateReflectorBullet(const Weapon::Bullet::BulletParam &params) {
    new Laser(params, LaserKind::Reflector);
}

void CreateOmochaoGun01Bullet(const Weapon::Bullet::BulletParam &params) {
    new Laser(params, LaserKind::OmochaoGun01);
}

void CreateOmochaoGun02Bullet(const Weapon::Bullet::BulletParam &params) {
    new Laser(params, LaserKind::OmochaoGun02);
}

} // namespace

const Weapon::Bullet::Description g_laserRifleBulletDescription = {
    0, 0, CreateLaserRifleBullet, 0, MetersToUnits(30.0f),
};
const Weapon::Bullet::Description g_splitterBulletDescription = {
    0, 0, CreateSplitterBullet, 0, MetersToUnits(40.0f),
};
const Weapon::Bullet::Description g_reflectorBulletDescription = {
    0, 0, CreateReflectorBullet, 0, MetersToUnits(80.0f),
};
const Weapon::Bullet::Description g_omochaoGun01BulletDescription = {
    0, 0, CreateOmochaoGun01Bullet, 0, MetersToUnits(80.0f),
};
const Weapon::Bullet::Description g_omochaoGun02BulletDescription = {
    0, 0, CreateOmochaoGun02Bullet, 0, MetersToUnits(80.0f),
};
