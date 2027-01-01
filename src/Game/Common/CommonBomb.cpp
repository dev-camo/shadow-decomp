/* CommonBomb.cpp (file name from the type name of its task class,
 * "@unnamed@CommonBomb_cpp@::Bomb"): the blast task that CreateCommonBomb creates. The task class
 * name comes from RTTI; the names of its methods, members and table are inferred from their use.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The two callbacks of the attack object are boost::function objects built with
 * boost::bind(&Bomb::..., this, _1); their manager, invoker and copy functions come from the boost
 * headers. */
#include "Game/Common/CommonBomb.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/System/Task.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;

namespace {

/* One type of blast (names inferred from their use): the collision radius that the blast reaches at
 * the end of its duration, the duration in the units of the update's dt, and the common effect that
 * the task starts at its position. */
struct BombTypeData {
    /* 0x0 */ float radius;
    /* 0x4 */ float duration;
    /* 0x8 */ int effect;
};
CHECK_SIZEOF(BombTypeData, 0xC);

/* The blast types, by CommonBombType. The task's m_type indexes the table without a range check
 * (USA (GUPE8P) loads it at 0x801DDC5C in the constructor, 0x801DDB04 in Update and 0x801DD3A8 in
 * UpdateColliSize). */
const BombTypeData s_types[COMMON_BOMB_TYPE_COUNT] = {
    {MetersToUnits(2.5f), 0.5f, COMMON_EFFECT_BOMB_SMALL},
    {MetersToUnits(5.0f), 0.5f, COMMON_EFFECT_BOMB},
    {MetersToUnits(10.0f), 0.5f, COMMON_EFFECT_BOMB_BIG},
    {MetersToUnits(20.0f), 0.5f, COMMON_EFFECT_BOMB_SUPER},
};

/* @unnamed@CommonBomb_cpp@::Bomb (class name from RTTI, with Task as its only base): a collision
 * sphere (with an attack object) whose radius grows in proportion to m_time, reaching the type's
 * radius when m_time reaches the type's duration, without a clamp; every update with m_time at or
 * past the duration finishes the task. Behaviour inferred. */
class Bomb : public Task {
  public:
    /* Builds the task under parent with the name "CommonBomb", copies *position into m_position,
     * stores type and hitFlags, clears m_time, starts the type's effect at m_position with the zero
     * vector as its direction (LaunchEffectAtDirection; the effect is not kept), then calls
     * CreateColli with m_position, damage and a copy of owner. */
    Bomb(Task *parent, const boost::weak_ptr<CharInfo> &owner, const Vector3 *position,
         CommonBombType type, int hitFlags, float damage);
    /* Calls ReleaseColli before the members are destroyed. */
    virtual ~Bomb();
    /* Adds dt to m_time and finishes the task when m_time is then greater than or equal to the
     * type's duration; then, in either case, calls UpdateColliSize. */
    virtual void Update(float dt);

    /* Releases the collision object when m_colli is not null (through ReleaseColli), creates a
     * collision sphere at the zero vector with a radius of 0 for owner (CreateSphere with 0x100000,
     * CULLING_GROUP_EXPLOSION and 0; its center is the zero vector too) and stores it in m_colli,
     * asks CreateAttack for its attack object and keeps it in m_attack. When that locks, makes it
     * an explosion with the strength 4, damage and the callbacks OnHitBefore and OnHitAfter
     * (SetAttack). Then, in either case, moves the collision object to *position and calls
     * UpdateColliSize. m_colli is not tested for null before that move (USA (GUPE8P) 0x801DD93C):
     * this relies on CreateSphere returning an object. */
    void CreateColli(const Vector3 *position, float damage, boost::weak_ptr<CharInfo> owner);
    /* Resets m_colli when it is not null. */
    void ReleaseColli();
    /* When m_colli is not null, passes m_time * radius / duration of the type to the collision
     * object's SetSize (with 0, 0 and -2). The duration is not tested for zero (the division at USA
     * (GUPE8P) 0x801DD3E0); every entry of s_types has 0.5. */
    void UpdateColliSize();
    /* The attack's callback before a hit (see CreateColli). When param.m_defender and that attack's
     * m_owner still exist, stores the owner's position minus m_position in m_direction and 100 in
     * m_speed. Then it cancels the hit (m_isCancelled) unless m_hitFlags has the flag for the
     * owner's category. */
    void OnHitBefore(AttackCallbackParam &param);
    /* The attack's callback after a hit (see CreateColli): when the result is ATTACK_RESULT_DAMAGED
     * and m_attack locks, passes param.m_defender to the attack object's AddHit. */
    void OnHitAfter(AttackCallbackParam &param);

    /* 0x28 */ boost::shared_ptr<CharaColliBase> m_colli;
    /* 0x30 */ boost::weak_ptr<CharaColliAttack> m_attack;
    /* 0x38 */ Vector3 m_position;
    /* 0x44 */ float m_time; /* the sum of the dt values of the updates */
    /* 0x48 */ CommonBombType m_type;
    /* 0x4C */ int m_hitFlags; /* CommonBombHitFlag bits */

  private:
    /* Reconstruction safeguard: the attack object keeps callbacks bound to this object's address,
     * and Task's constructor links the task into its parent's children; a member-wise copy would
     * keep both. */
    Bomb(const Bomb &);
    Bomb &operator=(const Bomb &);
};
CHECK_SIZEOF_GC(Bomb, 0x50);
CHECK_SIZEOF_PS2(Bomb, 0x60);

Bomb::Bomb(Task *parent, const boost::weak_ptr<CharInfo> &owner, const Vector3 *position,
           CommonBombType type, int hitFlags, float damage)
    : Task(parent), m_position(*position), m_type(type), m_hitFlags(hitFlags) {
    m_name = "CommonBomb";
    m_time = 0.0f;

    Vector3 vector(0.0f, 0.0f, 0.0f);

    LaunchEffectAtDirection(EFFECT_LAUNCHER_COMMON, m_position, &vector, s_types[m_type].effect, 0);
    CreateColli(&m_position, damage, owner);
}

Bomb::~Bomb() {
    ReleaseColli();
}

void Bomb::Update(float dt) {
    m_time += dt;
    if (m_time >= s_types[m_type].duration) {
        Finish();
    }
    UpdateColliSize();
}

void Bomb::CreateColli(const Vector3 *position, float damage, boost::weak_ptr<CharInfo> owner) {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();

    if (m_colli) {
        ReleaseColli();
    }

    m_colli = manager->CreateSphere(g_zeroVector, 0.0f, 0x100000, CULLING_GROUP_EXPLOSION, 0, owner,
                                    g_zeroVector);
    m_attack = manager->CreateAttack(m_colli);

    boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());

    if (attack) {
        attack->SetAttack(ATTACK_LEVEL_4, damage, ATTACK_KIND_EXPLOSION,
                          AttackCallback(boost::bind(&Bomb::OnHitBefore, this, _1)),
                          AttackCallback(boost::bind(&Bomb::OnHitAfter, this, _1)));
    }

    m_colli->SetPosition(*position);
    UpdateColliSize();
}

void Bomb::ReleaseColli() {
    if (m_colli) {
        m_colli.reset();
    }
}

void Bomb::UpdateColliSize() {
    if (m_colli) {
        m_colli->SetSize(m_time * s_types[m_type].radius / s_types[m_type].duration, 0.0f, 0.0f,
                         -2);
    }
}

void Bomb::OnHitBefore(AttackCallbackParam &param) {
    if (!param.m_defender.expired()) {
        boost::shared_ptr<CharaColliAttack> attack;

        attack = param.m_defender.lock();
        if (attack && !attack->m_owner.expired()) {
            boost::shared_ptr<CharInfo> owner(attack->m_owner.lock());

            if (owner) {
                param.m_direction = owner->m_position - m_position;
                param.m_speed = 100.0f;

                CharInfo::Category category = owner->GetCategory();

                if ((m_hitFlags & COMMON_BOMB_HIT_GADGET) &&
                    category == CharInfo::CATEGORY_GADGET) {
                    return;
                }
                if ((m_hitFlags & COMMON_BOMB_HIT_ENEMY) && category == CharInfo::CATEGORY_ENEMY) {
                    return;
                }
                if ((m_hitFlags & COMMON_BOMB_HIT_PLAYER) &&
                    (category == CharInfo::CATEGORY_PLAYER ||
                     category == CharInfo::CATEGORY_VEHICLE)) {
                    return;
                }
                param.m_isCancelled = true;
            }
        }
    }
}

void Bomb::OnHitAfter(AttackCallbackParam &param) {
    boost::shared_ptr<CharaColliAttack> attack;

    switch (param.m_result) {
    case ATTACK_RESULT_DAMAGED:
        attack = m_attack.lock();
        if (attack) {
            attack->AddHit(param.m_defender);
        }
        break;
    }
}

} // namespace

void CreateCommonBomb(const Vector3 *position, CommonBombType type, int hitFlags, float damage) {
    new Bomb(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), boost::weak_ptr<CharInfo>(),
             position, type, hitFlags, damage);
}

void CreateCommonBomb(const boost::weak_ptr<CharInfo> &owner, const Vector3 *position,
                      CommonBombType type, int hitFlags, float damage) {
    new Bomb(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner, position, type,
             hitFlags, damage);
}
