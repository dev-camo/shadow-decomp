/* Game/CommonBomb.cpp (file name from the type name of its task class,
 * "@unnamed@CommonBomb_cpp@::Bomb"): the blast task that fn_801DD0BC and fn_801DD040 create. The
 * task class name comes from RTTI; the names of its methods, members and table are inferred from
 * their use. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The two callbacks of the attack object are boost::function objects built with
 * boost::bind(&Bomb::..., this, _1); their manager, invoker and copy functions come from the boost
 * headers. */
#include "Game/CommonBomb.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/EffectLauncher.h"
#include "Game/MetersToUnits.h"
#include "Game/Task.h"
#include "Game/CharaColliManager.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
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

/* One blast type (placeholder name; member names inferred from their use): the probe radius that
 * the blast reaches at the end of its duration, the duration in the units of the update's dt, and
 * the effect id that the task starts at its position. */
struct UnkBombType_8053D570 {
    /* 0x0 */ float radius;
    /* 0x4 */ float duration;
    /* 0x8 */ int effect;
};
CHECK_SIZEOF(UnkBombType_8053D570, 0xC);

/* The blast types, indexed by the task's m_type without a range check: valid types are 0 through 3
 * (read in USA (GUPE8P) at 0x801DDC5C by the constructor, 0x801DDB04 by Update and 0x801DD3A8 by
 * UpdateProbeSize). */
UnkBombType_8053D570 s_types[4] = {
    {MetersToUnits(2.5f), 0.5f, 15},
    {MetersToUnits(5.0f), 0.5f, 25},
    {MetersToUnits(10.0f), 0.5f, 0},
    {MetersToUnits(20.0f), 0.5f, 789},
};

/* @unnamed@CommonBomb_cpp@::Bomb (class name from RTTI, with Task as its only base): a probe
 * sphere (with an attack object) whose radius grows in proportion to m_time, reaching the type's
 * radius when m_time reaches the type's duration, without a clamp; every update with m_time at or
 * past the duration sets the task's flag 0x01 (finished, inferred). Behaviour inferred. */
class Bomb : public Task {
  public:
    /* Builds the task under parent with the name "CommonBomb", copies *position into m_position,
     * stores type and mask, clears m_time, starts the type's effect at m_position with the zero
     * vector as its direction (LaunchEffectAtDirection; the effect is not kept), then calls
     * CreateProbe with m_position, a copy of owner and damage. */
    Bomb(Task *parent, const boost::weak_ptr<CharInfo> &owner, const Vector3 *position, int type,
         int mask, float damage);
    /* Calls ReleaseProbe before the members are destroyed. */
    virtual ~Bomb();
    /* Adds dt to m_time and sets the task's flag 0x01 (finished, inferred) when m_time is then
     * greater than or equal to the type's duration; then, in either case, calls UpdateProbeSize. */
    virtual void Update(float dt);

    /* Releases the probe when m_probe is not null (through ReleaseProbe), creates a probe sphere at
     * the zero vector with a radius of 0 for owner (CreateSphere with 0x100000,
     * CULLING_GROUP_EXPLOSION and 0; its center is the zero vector too) and stores it in m_probe,
     * asks CreateAttack for its attack object and keeps it in m_attack. When that locks, makes it
     * an explosion with the strength 4, damage and the callbacks fn_801DD1FC and fn_801DD158
     * (SetAttack). Then, in either case, moves the probe to *position and calls UpdateProbeSize.
     * The probe pointer is not tested for null before that move (USA (GUPE8P) 0x801DD93C): this
     * relies on CreateSphere returning a probe. */
    void CreateProbe(const Vector3 *position, boost::weak_ptr<CharInfo> owner, float damage);
    /* Resets m_probe when it is not null. */
    void ReleaseProbe();
    /* When m_probe is not null, passes m_time * radius / duration of the type to the probe's
     * SetSize (with -2, 0 and 0). The duration is not tested for zero (the division at USA
     * (GUPE8P) 0x801DD3E0); every entry of s_types has 0.5. */
    void UpdateProbeSize();
    /* The attack object's first callback (see CreateProbe). When param.m_defender and that attack's
     * m_owner still exist, stores the owner's position minus m_position in m_direction and 100 in
     * m_speed. Then it returns without further change when bit 2 of m_mask is set and the owner's
     * category is CATEGORY_GADGET, when bit 1 is set and it is CATEGORY_ENEMY, or when bit 0 is set
     * and it is CATEGORY_PLAYER or CATEGORY_VEHICLE; otherwise it sets m_isCancelled. */
    void fn_801DD1FC(AttackCallbackParam &param);
    /* The attack object's second callback (see CreateProbe): when the result is
     * ATTACK_RESULT_DAMAGED and m_attack locks, passes param.m_defender to the attack object's
     * AddHit. */
    void fn_801DD158(AttackCallbackParam &param);

    /* 0x28 */ boost::shared_ptr<CharaColliBase> m_probe;
    /* 0x30 */ boost::weak_ptr<CharaColliAttack> m_attack;
    /* 0x38 */ Vector3 m_position;
    /* 0x44 */ float m_time; /* the sum of the dt values of the updates */
    /* 0x48 */ int m_type;   /* an index into s_types */
    /* Tested against the category of the owner of the attack object in the callback parameter's
     * m_defender. */
    /* 0x4C */ int m_mask;

  private:
    /* Reconstruction safeguard: the attack object keeps callbacks bound to this object's address,
     * and Task's constructor links the task into its parent's children; a member-wise copy would
     * keep both. */
    Bomb(const Bomb &);
    Bomb &operator=(const Bomb &);
};
CHECK_SIZEOF(Bomb, 0x50);

Bomb::Bomb(Task *parent, const boost::weak_ptr<CharInfo> &owner, const Vector3 *position, int type,
           int mask, float damage)
    : Task(parent), m_position(*position), m_type(type), m_mask(mask) {
    m_name = "CommonBomb";
    m_time = 0.0f;

    Vector3 vector(0.0f, 0.0f, 0.0f);

    LaunchEffectAtDirection(EFFECT_LAUNCHER_COMMON, m_position, &vector, s_types[m_type].effect, 0);
    CreateProbe(&m_position, owner, damage);
}

Bomb::~Bomb() {
    ReleaseProbe();
}

void Bomb::Update(float dt) {
    m_time += dt;
    if (m_time >= s_types[m_type].duration) {
        Finish();
    }
    UpdateProbeSize();
}

void Bomb::CreateProbe(const Vector3 *position, boost::weak_ptr<CharInfo> owner, float damage) {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();

    if (m_probe.get() != 0) {
        ReleaseProbe();
    }

    m_probe = manager->CreateSphere(g_zeroVector, 0.0f, 0x100000, CULLING_GROUP_EXPLOSION, 0, owner,
                                    g_zeroVector);
    m_attack = manager->CreateAttack(m_probe);

    boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());

    if (attack.get() != 0) {
        attack->SetAttack(4, damage, ATTACK_KIND_EXPLOSION,
                          AttackCallback(boost::bind(&Bomb::fn_801DD1FC, this, _1)),
                          AttackCallback(boost::bind(&Bomb::fn_801DD158, this, _1)));
    }

    m_probe->SetPosition(*position);
    UpdateProbeSize();
}

void Bomb::ReleaseProbe() {
    if (m_probe.get() != 0) {
        m_probe.reset();
    }
}

void Bomb::UpdateProbeSize() {
    if (m_probe.get() != 0) {
        m_probe->SetSize(m_time * s_types[m_type].radius / s_types[m_type].duration, -2, 0.0f,
                         0.0f);
    }
}

void Bomb::fn_801DD1FC(AttackCallbackParam &param) {
    if (!param.m_defender.expired()) {
        boost::shared_ptr<CharaColliAttack> attack;

        attack = param.m_defender.lock();
        if (attack.get() != 0 && !attack->m_owner.expired()) {
            boost::shared_ptr<CharInfo> owner(attack->m_owner.lock());

            if (owner.get() != 0) {
                param.m_direction = owner->m_position - m_position;
                param.m_speed = 100.0f;

                CharInfo::Category category = owner->GetCategory();

                if ((m_mask & 4) && category == CharInfo::CATEGORY_GADGET) {
                    return;
                }
                if ((m_mask & 2) && category == CharInfo::CATEGORY_ENEMY) {
                    return;
                }
                if ((m_mask & 1) && (category == CharInfo::CATEGORY_PLAYER ||
                                     category == CharInfo::CATEGORY_VEHICLE)) {
                    return;
                }
                param.m_isCancelled = true;
            }
        }
    }
}

void Bomb::fn_801DD158(AttackCallbackParam &param) {
    boost::shared_ptr<CharaColliAttack> attack;

    switch (param.m_result) {
    case ATTACK_RESULT_DAMAGED:
        attack = m_attack.lock();
        if (attack.get() != 0) {
            attack->AddHit(param.m_defender);
        }
        break;
    }
}

} // namespace

void fn_801DD0BC(const Vector3 *position, int type, int mask, float damage) {
    new Bomb(TaskManager::Instance()->GetTaskRoot(11), boost::weak_ptr<CharInfo>(), position, type,
             mask, damage);
}

void fn_801DD040(const boost::weak_ptr<CharInfo> &owner, const Vector3 *position, int type,
                 int mask, float damage) {
    new Bomb(TaskManager::Instance()->GetTaskRoot(11), owner, position, type, mask, damage);
}
