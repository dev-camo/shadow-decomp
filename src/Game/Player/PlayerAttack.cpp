/* Player::Attack and Player::AttackImpl (USA (GUPE8P) 0x800778B8..0x80078B2C). Class names from
 * RTTI (Player::Attack at 0x804AF648; Player::AttackImpl from the bound callback RTTI at
 * 0x804AF57C). Method names and the field names of AttackParam are inferred. */
#include "Game/Player/PlayerAttack.h"
#include "Game/System/Callback.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Common/AttackWeakList.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CharInfo.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerOption.h"
#include "Game/System/Task.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

using Player::PlayerMotion;
using Player::PlayerOptions;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::CharaColli::CharaColliManager;

namespace {

/* How the player attacks (names inferred). */
struct AttackParam {
    /* The node that the collision follows, and its radius. */
    /* 0x00 */ PlayerMotion::Node node;
    /* 0x04 */ float radius;
    /* What the attack counts as (CharaColliAttack::m_kindFlags), and its damage. */
    /* 0x08 */ int kindFlags;
    /* 0x0C */ float damage;
    /* Which of the player's options is the owner of the collision. */
    /* 0x10 */ PlayerOptions::Index optionIndex;
};
CHECK_SIZEOF(AttackParam, 0x14);

/* The attacks in the order of Player::Attack::Kind (name inferred). */
static const AttackParam s_attackParams[Player::Attack::KIND_MAX] = {
    {PlayerMotion::NODE_LEFT_HAND, MetersToUnits(0.5f), ATTACK_KIND_BODY, 1.0f,
     PlayerOptions::OPTION_INTERNAL},
    {PlayerMotion::NODE_RIGHT_HAND, MetersToUnits(0.5f), ATTACK_KIND_BODY, 1.0f,
     PlayerOptions::OPTION_INTERNAL},
    {PlayerMotion::NODE_LEFT_TOE, MetersToUnits(0.5f), ATTACK_KIND_BODY, 1.0f,
     PlayerOptions::OPTION_INTERNAL},
    {PlayerMotion::NODE_RIGHT_TOE, MetersToUnits(0.5f), ATTACK_KIND_BODY, 1.0f,
     PlayerOptions::OPTION_INTERNAL},
    {PlayerMotion::NODE_EFFECT, MetersToUnits(0.7f), ATTACK_KIND_JUMP, 2.0f,
     PlayerOptions::OPTION_INTERNAL},
    {PlayerMotion::NODE_BODY, MetersToUnits(0.7f), ATTACK_KIND_DASH, 2.0f,
     PlayerOptions::OPTION_INTERNAL},
    {PlayerMotion::NODE_BODY, MetersToUnits(0.8f), ATTACK_KIND_DASH, 2.0f,
     PlayerOptions::OPTION_INTERNAL},
    {PlayerMotion::NODE_BODY, MetersToUnits(0.8f), ATTACK_KIND_HOMING_ATTACK, 2.0f,
     PlayerOptions::OPTION_INTERNAL},
    {PlayerMotion::NODE_HEAD, MetersToUnits(1.5f), ATTACK_KIND_BODY, 1.0f,
     PlayerOptions::OPTION_INTERNAL},
    {PlayerMotion::NODE_EXTRA_1, MetersToUnits(0.8f), ATTACK_KIND_BODY, 1.0f,
     PlayerOptions::OPTION_INTERNAL},
    {PlayerMotion::NODE_BODY, MetersToUnits(0.8f), ATTACK_KIND_CHAOS_BLAST, 12.0f,
     PlayerOptions::OPTION_EXTERNAL},
    {PlayerMotion::NODE_BODY, MetersToUnits(10.0f), ATTACK_KIND_EXPLOSION, 2.0f,
     PlayerOptions::OPTION_EXTERNAL},
};

} // namespace

namespace Player {

/* Player::AttackImpl (class name from the RTTI of its bound callbacks): the attack that runs. An
 * attack runs as long as m_colli exists. */
class AttackImpl {
  public:
    explicit AttackImpl(const boost::shared_ptr<PlayerBase> &player);
    ~AttackImpl();
    void Update();
    void Start(Attack::Kind kind);
    void End();
    void SetRadius(float radius);
    void SetCallback(const AttackCallback &callback);
    void ClearCallback();
    void OnHitBefore(AttackCallbackParam &param);
    void OnHitAfter(AttackCallbackParam &param);
    void UpdateTransform();
    void CreateCollision();
    void DestroyCollision();
    void SetCollisionPosition(const Vector3 *position);

    /* Matching workaround: this inline setter keeps scoped_ptr<AttackImpl>'s operator-> (USA
     * (GUPE8P) 0x80077900) out of line in Attack::Start(Part, int, float); a direct store to
     * m_damage expands it in place. The name is inferred; revisit when the original interface is
     * identified. */
    void SetDamage(float damage) {
        m_damage = damage;
    }

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x08 */ boost::shared_ptr<CharaColliBase> m_colli;
    /* 0x10 */ boost::weak_ptr<CharaColliAttack> m_attack;
    /* 0x18 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
    /* 0x20 */ Attack::Kind m_kind;
    /* 0x24 */ CallbackHolder<void, AttackCallbackParam &> m_callback;
    /* 0x30 */ float m_damage;
};
CHECK_SIZEOF(AttackImpl, 0x34);

AttackImpl::AttackImpl(const boost::shared_ptr<PlayerBase> &player) : m_player(player) {}

AttackImpl::~AttackImpl() {
    DestroyCollision();
}

void AttackImpl::Update() {
    UpdateTransform();
}

void AttackImpl::Start(Attack::Kind kind) {
    if (m_colli && m_kind == kind) {
        return;
    }

    m_kind = kind;
    CreateCollision();
}

void AttackImpl::End() {
    if (m_colli) {
        DestroyCollision();
    }
}

void AttackImpl::SetRadius(float radius) {
    if (m_colli) {
        m_colli->SetSize(radius, 0.0f, 0.0f, -2);
    }
}

void AttackImpl::SetCallback(const AttackCallback &callback) {
    m_callback = callback;
}

void AttackImpl::ClearCallback() {
    m_callback.Clear();
}

void AttackImpl::OnHitBefore(AttackCallbackParam &param) {
    param.m_damage = m_damage;
    param.m_direction = (param.m_point - m_player->m_position).Normalized();
}

void AttackImpl::OnHitAfter(AttackCallbackParam &param) {
    if ((param.m_result & ATTACK_RESULT_FLAG_HIT) != 0) {
        boost::shared_ptr<CharaColliAttack> attack = m_attack.lock();
        if (attack) {
            attack->AddHit(param.m_defender);
        }
        if (s_attackParams[m_kind].optionIndex == PlayerOptions::OPTION_INTERNAL) {
            Vibration::Start(1, m_player->GetUserID());
        }
    }
    if (m_callback) {
        m_callback(param);
    }
}

void AttackImpl::UpdateTransform() {
    if (m_colli && m_player->m_motion) {
        PlayerMotionNode *node = m_player->m_motion->GetNode(s_attackParams[m_kind].node);
        SetCollisionPosition(&node->position);
        if (!m_effect.expired() && node->matrix) {
            m_effect.lock()->SetBaseMatrix(*node->matrix);
        }
    }
}

void AttackImpl::CreateCollision() {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    const AttackParam &param = s_attackParams[m_kind];
    boost::shared_ptr<CharaColliBase> prevColli(m_colli);
    if (m_colli) {
        DestroyCollision();
    }
    m_colli =
        manager->CreateSphere(g_zeroVector, param.radius, 0x40000, CULLING_GROUP_PLAYER_ATTACK, 0,
                              m_player->m_options->GetOption(param.optionIndex), g_zeroVector);
    m_colli->SetWantsHitInfo(true);
    m_attack = manager->CreateAttack(m_colli);
    boost::shared_ptr<CharaColliAttack> attack = m_attack.lock();
    if (attack) {
        if (prevColli) {
            boost::shared_ptr<CharaColliBaseCharInfo> prevCharInfo =
                boost::static_pointer_cast<CharaColliBaseCharInfo>(prevColli);
            attack->CopyHits(prevCharInfo->GetAttack());
        }
        attack->SetAttack(ATTACK_LEVEL_3, param.damage, param.kindFlags,
                          boost::bind(&AttackImpl::OnHitBefore, this, _1),
                          boost::bind(&AttackImpl::OnHitAfter, this, _1));
        m_damage = param.damage;
        attack->AddHit(m_player->m_charaColli->GetAttack());
    }
    m_player->m_charaColli->SetAttacking(true);
    m_player->m_status.Set(PlayerStatus::Attack);
    UpdateTransform();
}

void AttackImpl::DestroyCollision() {
    if (m_colli) {
        m_colli.reset();
    }
    if (m_player->m_charaColli) {
        m_player->m_charaColli->SetAttacking(false);
    }
    m_player->m_status.Reset(PlayerStatus::Attack);
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
        m_effect.reset();
    }
}

/* position must be non-null while a collision exists (it is forwarded by reference). */
void AttackImpl::SetCollisionPosition(const Vector3 *position) {
    if (m_colli) {
        m_colli->SetPosition(*position);
    }
}

Attack::Attack(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), m_impl(new AttackImpl(player)) {
    m_name = "Attack";
    m_impl->m_player->m_attack = this;
}

Attack::~Attack() {
    m_impl->m_player->m_attack = NULL;
}

void Attack::Update(float dt) {
    (void)dt;
    m_impl->Update();
}

void Attack::Start(Part part, int arg1, float damage) {
    (void)arg1;
    Kind kind;
    switch (part) {
    case PART_LEFT_HAND:
        kind = KIND_LEFT_HAND;
        break;
    case PART_RIGHT_HAND:
        kind = KIND_RIGHT_HAND;
        break;
    case PART_LEFT_FOOT:
        kind = KIND_LEFT_FOOT;
        break;
    case PART_RIGHT_FOOT:
        kind = KIND_RIGHT_FOOT;
        break;
    case PART_HEAD:
        kind = KIND_HEAD;
        break;
    case PART_EXTRA:
        kind = KIND_EXTRA_PART;
        break;
    default:
        kind = KIND_JUMP;
        break;
    }
    m_impl->Start(kind);
    m_impl->SetDamage(damage);
}

void Attack::Start(Kind kind) {
    m_impl->Start(kind);
}

void Attack::End() {
    m_impl->End();
}

void Attack::SetRadius(float radius) {
    m_impl->SetRadius(radius);
}

/* Matching workaround: stands in for a function that the linker removed. The copy of
 * scoped_ptr<AttackImpl>'s operator-> (USA (GUPE8P) 0x80077900) stands behind SetCallback, but the
 * first remaining function that calls it is Start(Part, int, float). The compiler puts such a copy
 * behind the first function that calls it, so there was one here; what else it did is not known.
 * The PS2 release (SLUS-21261) has the copy at the same place (0x3816C0). Revisit if a build that
 * keeps the function turns up. */
void UnkDeadStripped_80077900(Attack *attack, float damage) {
    attack->m_impl->SetDamage(damage);
}

void Attack::SetCallback(const AttackCallback &callback) {
    m_impl->SetCallback(callback);
}

void Attack::ClearCallback() {
    m_impl->ClearCallback();
}

} // namespace Player
