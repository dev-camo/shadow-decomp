/* Weapon::WeaponStickBase and Weapon::WeaponStickBaseImpl (class names from RTTI): the base of the
 * melee weapons that strike along a line. The stick keeps the line between two updates and, while
 * it attacks, tests an attack object along segments interpolated from the previous line to the
 * current one; hits are counted through the callbacks the attack object calls, and the model
 * stretches while the attack lasts. File name inferred from the class. Method and member names
 * marked inferred are not original. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first).
 *
 * The callbacks are boost::function objects built with boost::bind(&WeaponStickBaseImpl::method,
 * this, _1); their manager, invoker and copy functions come from the boost headers. */
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/System/BitSet.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CollisionResultList.h"
#include "Game/Weapon/WeaponStickBase.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Math/Geometry.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::Collision::CollisionResultList;

namespace Weapon {

/* Weapon::WeaponStickBaseImpl (class name from RTTI): the state of a weapon stick. */
class WeaponStickBaseImpl {
  public:
    /* The bit numbers of m_flags. */
    enum Flag {
        FLAG_ATTACKING = 0 /* the attack object exists */
    };

    WeaponStickBaseImpl(const boost::weak_ptr<CharInfo> &owner, float damage);
    ~WeaponStickBaseImpl();

    /* The stick's methods of the same names forward to these four (names inferred). */
    void Update(float dt);
    void StartAttack();
    void EndAttack();
    void SetLine(const Vector3 &start, const Vector3 &end);
    /* Tests the attack along segments interpolated from the previous line to the current one, a
     * sweep step apart (name inferred). */
    void SweepAttack();
    /* Creates the attack object, binds the callbacks and marks the stick attacking (name
     * inferred). */
    void CreateAttack();
    /* Releases the attack object and clears the mark (name inferred). */
    void ReleaseAttack();

    /* The two callbacks the attack object calls. OnHitBefore sets m_direction to the way from the
     * owner to m_point, only when the owner's character info still exists. OnHitAfter does nothing
     * unless the result has ATTACK_RESULT_FLAG_HIT; then it passes m_defender to AddHit of the
     * attack object when that exists, and counts the hit either way (behaviour inferred). */
    void OnHitBefore(AttackCallbackParam &param);
    void OnHitAfter(AttackCallbackParam &param);

    /* Records the stick that holds this implementation (name inferred). */
    void SetStick(WeaponStickBase *stick) {
        m_stick = stick;
    }

    /* The number of hits counted since the last update (name inferred). */
    int GetHitCount() const {
        return m_hitCount;
    }

    /* Whether the attack object exists (name inferred). */
    bool IsAttacking() const {
        return m_flags.Test(FLAG_ATTACKING);
    }

    /* The member names are inferred. */
    /* 0x00 */ boost::shared_ptr<CharaColliAttack> m_attack;
    /* 0x08 */ WeaponStickBase *m_stick; /* the stick that holds this implementation */
    /* 0x0C */ Line m_lines[2];          /* the current line, then the previous one */
    /* 0x3C */ BitSet32 m_flags;
    /* 0x40 */ int m_hitCount;
    /* 0x44 */ float m_scale;          /* the model stretch: 1 at rest, 1.5 while attacking */
    /* 0x48 */ float m_damage;         /* of the attack object */
    /* 0x4C */ int m_cullingGroup;     /* passed to FindHits */
    /* 0x50 */ AttackLevel m_strength; /* of the attack object: 3 for a player's stick, else 4 */
};
CHECK_SIZEOF_GC(Weapon::WeaponStickBaseImpl, 0x54);
CHECK_SIZEOF_PS2(Weapon::WeaponStickBaseImpl, 0x70);

/* The distance between two tested segments of a sweep (name inferred). */
static const float s_sweepStep = MetersToUnits(0.5f);

WeaponStickBaseImpl::WeaponStickBaseImpl(const boost::weak_ptr<CharInfo> &owner, float damage) {
    m_damage = damage;

    boost::shared_ptr<CharInfo> charInfo(owner.lock());

    if (charInfo && charInfo->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        m_cullingGroup = CULLING_GROUP_PLAYER_ATTACK;
        m_strength = ATTACK_LEVEL_3;
    } else {
        m_cullingGroup = CULLING_GROUP_ENEMY_ATTACK;
        m_strength = ATTACK_LEVEL_4;
    }

    m_lines[0].start.Clear();
    m_lines[0].end.Clear();
    m_lines[1].start.Clear();
    m_lines[1].end.Clear();
    m_scale = 1.0f;
    m_flags.Clear();
}

WeaponStickBaseImpl::~WeaponStickBaseImpl() {
    ReleaseAttack();
}

void WeaponStickBaseImpl::Update(float dt) {
    bool attacked = false;

    m_hitCount = 0;

    if (IsAttacking() && m_attack) {
        SweepAttack();
        attacked = true;
    }

    boost::shared_ptr<CharInfo> charInfo(m_stick->GetOwner().lock());

    if (charInfo && charInfo->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        if (attacked) {
            if (m_scale < 1.5f) {
                m_scale += 0.5f * dt / 0.1f;
                if (m_scale > 1.5f) {
                    m_scale = 1.5f;
                }
            }
        } else {
            if (m_scale > 1.0f) {
                m_scale += -0.5f * dt / 0.1f;
                if (m_scale < 1.0f) {
                    m_scale = 1.0f;
                }
            }
        }

        WeaponModel *model = m_stick->m_model;

        if (model) {
            Vector3 scale(1.0f, m_scale, 1.0f);

            model->SetPartScale(0, &scale);
        }
    }
}

void WeaponStickBaseImpl::StartAttack() {
    if (!IsAttacking()) {
        CreateAttack();
    }
}

void WeaponStickBaseImpl::EndAttack() {
    if (IsAttacking()) {
        ReleaseAttack();
    }
}

void WeaponStickBaseImpl::SetLine(const Vector3 &start, const Vector3 &end) {
    m_lines[1] = m_lines[0];
    m_lines[0].start = start;
    m_lines[0].end = end;
}

void WeaponStickBaseImpl::SweepAttack() {
    Vector3 startMove = m_lines[0].start - m_lines[1].start;
    Vector3 endMove = m_lines[0].end - m_lines[1].end;

    /* The whole movements are scaled in place to one step's movement once the count is known. */
    int count = (int)(endMove.Length() / s_sweepStep) + 1;
    float fraction = 1.0f / (float)count;

    startMove *= fraction;
    endMove *= fraction;

    float length = Distance(m_lines[0].end, m_lines[0].start);
    /* Each segment's length, from the previous line's length towards the current one's. */
    float segmentLength = Distance(m_lines[1].end, m_lines[1].start);
    float lengthStep = fraction * (length - segmentLength);

    Vector3 start = m_lines[1].start;
    Vector3 end = m_lines[1].end;

    for (int i = 0; i < count; i++) {
        Line segment;

        segment.start = start;
        segment.end = (end - start).Normalized() * segmentLength + start;

        CollisionResultList *hits = CharaColliManagerSingleton::Instance()->FindHits(
            &segment, m_cullingGroup, true, 0, 0, 0, m_attack);

        /* The list is deleted without being read. */
        if (hits) {
            delete hits;
        }

        start += startMove;
        end += endMove;
        segmentLength += lengthStep;
    }
}

void WeaponStickBaseImpl::CreateAttack() {
    m_attack = boost::shared_ptr<CharaColliAttack>(new CharaColliAttack());

    if (m_attack) {
        m_attack->SetAttack(
            m_strength, m_damage, ATTACK_KIND_STICK,
            AttackCallback(boost::bind(&WeaponStickBaseImpl::OnHitBefore, this, _1)),
            AttackCallback(boost::bind(&WeaponStickBaseImpl::OnHitAfter, this, _1)));
        m_attack->m_owner = m_stick->GetOwner();
        m_flags.Set(FLAG_ATTACKING);
    }
}

void WeaponStickBaseImpl::ReleaseAttack() {
    if (m_attack) {
        m_attack.reset();
        m_flags.Reset(FLAG_ATTACKING);
    }
}

void WeaponStickBaseImpl::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> charInfo(param.m_attacker.lock()->m_owner.lock());

    if (charInfo) {
        param.m_direction = param.m_point - charInfo->m_position;
    }
}

void WeaponStickBaseImpl::OnHitAfter(AttackCallbackParam &param) {
    if (param.m_result & ATTACK_RESULT_FLAG_HIT) {
        if (m_attack) {
            m_attack->AddHit(param.m_defender);
        }
        m_hitCount++;
    }
}

WeaponStickBase::WeaponStickBase(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind,
                                 float damage)
    : WeaponBase(owner, kind, Type::Stick), m_impl(new WeaponStickBaseImpl(owner, damage)) {
    m_impl->SetStick(this);
}

WeaponStickBase::~WeaponStickBase() {}

void WeaponStickBase::Update(float dt) {
    m_impl->Update(dt);
}

void WeaponStickBase::StartAttack() {
    m_impl->StartAttack();
}

void WeaponStickBase::EndAttack() {
    m_impl->EndAttack();
}

bool WeaponStickBase::IsAttacking() const {
    return m_impl->IsAttacking();
}

float WeaponStickBase::GetScale() const {
    return m_impl->m_scale;
}

void WeaponStickBase::PlaySound(int index) {
    AudioManager::Instance()->Play(index + SE_WV05_SWISH1, &m_position, 0, SE_OPTION_POSITION);
}

int WeaponStickBase::GetHitCount() const {
    return m_impl->GetHitCount();
}

void WeaponStickBase::SetLine(const Vector3 &start, const Vector3 &end) {
    m_impl->SetLine(start, end);
}

} // namespace Weapon
