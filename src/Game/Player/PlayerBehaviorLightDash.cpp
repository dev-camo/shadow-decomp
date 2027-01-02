/* Player::Behavior::LightDash (class name from RTTI): the player dashes along a row of rings. File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/PlayerBehaviorLightDash.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerAttack.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerTargetBase.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Player/SoundBase.h"
#include "Game/Common/Target.h"
#include <cmath>

using Sonicteam::System::Geometry::Line;

namespace Player {
namespace Behavior {

static const char *s_name = "LightDash";

/* The distance within which the next target has to be, and the movement in one update below which
 * the player counts as stuck (names inferred). */
static const float s_searchRange = MetersToUnits(8.0f);
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
static const float s_stuckDist = MetersToUnits(0.1f);
#endif

/* Whether a culling group is one of the two that the bodies of enemies and bosses have. The PS2
 * release (SLUS-21261) keeps this function (0x3927A0; name inferred). */
static bool IsEnemyGroup(u32 group) {
    return group == CULLING_GROUP_BOSS || group == CULLING_GROUP_ENEMY;
}

/* The light dash goes through enemies and bosses. The compiler keeps this function (0x80089884 in
 * USA (GUPE8P); name inferred). */
static inline bool IsPassableColli(const SonicteamUSA::System::CharaColli::CharaColliBase *colli) {
    return IsEnemyGroup(colli->GetGroup());
}

LightDash::LightDash(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::LightDash) {}

LightDash::~LightDash() {}

bool LightDash::CanInitialize(Type::Id, const InitializeArgs &) {
    if (!m_player->m_abilities.Test(PlayerAbility::LightDash)) {
        return false;
    }
    boost::shared_ptr<Target> target = m_player->m_target->GetNearestTarget().lock();
    if (target && target->TestFlags(Target::Status::LightDash)) {
        return true;
    }
    return false;
}

void LightDash::Initialize(Type::Id, const InitializeArgs &) {
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::IgnoreSearchPathUntilLeft);
    m_player->m_status.Set(PlayerStatus::KeepGroundNormal);
    m_player->m_normal = m_player->m_worldUp;
    m_player->m_motion->SetMotion(PlayerMotion::STATE_JUMP_DASH, 0.0f);
    m_player->m_effect->StartBelt(5.0f);
    m_player->m_status.Set(PlayerStatus::BehaviorAttack);
    m_player->m_attack->Start(Attack::KIND_DASH);
    m_target = m_player->m_target->GetNearestTarget();
    m_targetPos = m_target.lock()->GetClosestPoint(&m_player->m_position);
    m_dir = (m_targetPos - m_player->m_position).Normalized();
    m_lastDistance = 0.0f;
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    m_stuckTimer = 0.0f;
#endif
    m_sound = m_player->m_sound->PlayLoopSound(0xE, this);
}

void LightDash::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::KeepGroundNormal);
    m_player->m_effect->StopBelt();
    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    m_player->m_attack->End();
    float scale = 0.5f * (m_lastDistance / s_searchRange) + 0.5f;
    m_player->m_velocity *= scale;
    m_sound.Stop();
}

void LightDash::OnCommand(CharCommand *) {}

void LightDash::Update(float dt) {
    boost::shared_ptr<Target> target = m_target.lock();
    if (target && !target->IsEnabled()) {
        target.reset();
    }
    if (target) {
        m_targetPos = target->GetClosestPoint(&m_player->m_position);
    }

    Vector3 toTarget = (m_targetPos - m_player->m_position).Normalized();
    m_player->m_acceleration += toTarget * 5000.0f;
    m_player->m_velocity = toTarget * m_player->m_velocity.Length();

    if (!IsPathClear()) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }

    m_player->UpdatePosition();
    Vector3 pos = m_player->m_previousPosition;
    float step = Distance(m_player->m_position, pos);
    Vector3 dir = (m_targetPos - m_player->m_position).Normalized();

    if (Dot(dir, m_player->GetForward()) < 0.0f) {
        do {
            if (target) {
                boost::shared_ptr<CharInfo> owner = target->GetInfo().lock();
                if (owner) {
                    owner->ReceiveCommand(new UseCommand(m_player, target));
                }
            }
            step -= Distance(m_targetPos, pos);
            pos = m_targetPos;
            m_target = FindNextTarget(pos, m_dir);
            if (m_target.expired()) {
                dir = m_dir;
                m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
                break;
            }
            target = m_target.lock();
            Vector3 nextPos = target->GetClosestPoint(&pos);
            dir = m_dir = (nextPos - pos).Normalized();
            m_lastDistance = Distance(nextPos, pos);
            m_targetPos = nextPos;
        } while (m_lastDistance < step);
    } else {
        dir = (m_targetPos - pos).Normalized();
    }

    m_player->m_position = pos + dir * step;
    Vector3 side = Cross(dir, m_player->m_normal).Normalized();
    Vector3 up = Cross(side, dir).Normalized();
    m_player->m_rotation = GetFacingRotation(m_player, dir, up);
    MoveWithCollision(m_player, 0);
    m_player->m_status.Reset(PlayerStatus::OnGround);

#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    if (DistanceSquared(m_player->m_position, m_player->m_previousPosition) <
        s_stuckDist * s_stuckDist) {
        m_stuckTimer += dt;
        if (m_stuckTimer > 1.0f) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
            return;
        }
    } else {
        m_stuckTimer = 0.0f;
    }
#endif
}

boost::weak_ptr<Target> LightDash::FindNextTarget(const Vector3 &position,
                                                  const Vector3 &direction) {
    float coneLimit = std::cos(45.0f * (g_pi / 180.0f));
    Vector3 origin;
    origin = position + direction * MetersToUnits(0.1f);
    boost::weak_ptr<Target> found = m_player->m_target->FindTargetInCone(
        origin, direction, coneLimit, Target::Status::LightDash);
    boost::shared_ptr<Target> target = found.lock();
    if (target && target->IsEnabled()) {
        Vector3 targetPos = target->GetClosestPoint(&origin);
        if (Distance(targetPos, origin) < s_searchRange) {
            return target;
        }
    }
    return boost::weak_ptr<Target>();
}

bool LightDash::IsPathClear() {
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo> colli;
    Line seg(m_player->m_position, m_targetPos);
    if (FindLineHit(m_player, 0, 0, &colli, 0, 0, seg, 0, 0x1A93, 0x40000, CULLING_GROUP_PLAYER) <=
        0.0f) {
        return true;
    }
    if (!colli.expired()) {
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo> locked =
            colli.lock();
        if (IsPassableColli(locked.get())) {
            return true;
        }
    }
    return false;
}

void LightDash::PrintDebug() {}

Behavior *LightDash::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new LightDash(player);
}

void LightDash::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_lightDashBehaviorDesc = {LightDash::Create, LightDash::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
