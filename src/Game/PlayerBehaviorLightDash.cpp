/* Player::Behavior::LightDash (class name from RTTI): light-dash behaviour. File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorLightDash.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerTargetBase.h"
#include "Game/SharedConstants.h"
#include "Game/SoundBase.h"
#include "Game/Target.h"
#include "Game/fn_800979E8.h"
#include <cmath>

using Sonicteam::System::Geometry::Line;

namespace Player {
namespace Behavior {

static const char *s_name = "LightDash";

/* The distance within which a Target is dashed to, and the movement per update below which the
 * player counts as stuck (names inferred). */
static const float s_searchRange = MetersToUnits(8.0f);
#if !defined(VERSION_GUPE8P)
static const float s_stuckDist = MetersToUnits(0.1f);
#endif

/* Collision-kind helpers (names inferred); the compiler keeps IsPassableColli (USA (GUPE8P)
 * 0x80089884) out of line as a local function. */
static inline bool IsKind4Or5(u32 kind) {
    return kind == 4 || kind == 5;
}

static inline bool IsPassableColli(const SonicteamUSA::System::CharaColli::CharaColliBase *colli) {
    return IsKind4Or5(colli->GetKind());
}

LightDash::LightDash(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, 0x14) {}

LightDash::~LightDash() {}

bool LightDash::fn_802EB530(int, const InitializeArgs &) {
    if (!m_player->m_abilities.Test(PlayerAbility::LightDash)) {
        return false;
    }
    boost::shared_ptr<Target> target = m_player->field_0x24C->GetNearestTarget().lock();
    if (target.get() != 0 && target->TestFlags(8)) {
        return true;
    }
    return false;
}

void LightDash::Initialize(int, const InitializeArgs &) {
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::IgnoreSearchPathUntilLeft);
    m_player->m_status.Set(PlayerStatus::KeepGroundNormal);
    m_player->field_0x1C8 = m_player->field_0xE8;
    m_player->field_0x230->fn_8006CB7C(6, 0.0f);
    fn_800A2D54(m_player->field_0x23C, 5.0f);
    m_player->m_status.Set(PlayerStatus::BehaviorAttack);
    fn_80077950(m_player->field_0x234, 5);
    m_target = m_player->field_0x24C->GetNearestTarget();
    m_targetPos = m_target.lock()->fn_801E73EC(&m_player->m_position);
    m_dir = (m_targetPos - m_player->m_position).Normalized();
    m_dist = 0.0f;
#if !defined(VERSION_GUPE8P)
    m_stuckTimer = 0.0f;
#endif
    m_sound = m_player->field_0x240->PlayLoopSound(0xE, this);
}

void LightDash::fn_802EB454(int) {
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::KeepGroundNormal);
    fn_800A2D30(m_player->field_0x23C);
    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    fn_8007792C(m_player->field_0x234);
    float scale = 0.5f * (m_dist / s_searchRange) + 0.5f;
    m_player->field_0x18 *= scale;
    m_sound.Stop();
}

void LightDash::fn_80072420(CharCommand *) {}

void LightDash::Update(float dt) {
    boost::shared_ptr<Target> target = m_target.lock();
    if (target.get() != 0 && !target->TestFlags(1)) {
        target.reset();
    }
    if (target.get() != 0) {
        m_targetPos = target->fn_801E73EC(&m_player->m_position);
    }

    Vector3 toTarget = (m_targetPos - m_player->m_position).Normalized();
    m_player->field_0x24 += toTarget * 5000.0f;
    m_player->field_0x18 = toTarget * m_player->field_0x18.Length();

    if (!fn_80089764()) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        return;
    }

    m_player->fn_80079720();
    Vector3 pos = m_player->field_0xD0;
    float step = Distance(m_player->m_position, pos);
    Vector3 dir = (m_targetPos - m_player->m_position).Normalized();

    if (Dot(dir, m_player->fn_800796DC()) < 0.0f) {
        do {
            if (target.get() != 0) {
                boost::shared_ptr<CharInfo> owner = target->m_info.lock();
                if (owner.get() != 0) {
                    owner->ReceiveCommand(new UseCommand(m_player, target));
                }
            }
            step -= Distance(m_targetPos, pos);
            pos = m_targetPos;
            m_target = fn_80089A4C(pos, m_dir);
            if (m_target.expired()) {
                dir = m_dir;
                m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
                break;
            }
            target = m_target.lock();
            Vector3 nextPos = target->fn_801E73EC(&pos);
            dir = m_dir = (nextPos - pos).Normalized();
            m_dist = Distance(nextPos, pos);
            m_targetPos = nextPos;
        } while (m_dist < step);
    } else {
        dir = (m_targetPos - pos).Normalized();
    }

    m_player->m_position = pos + dir * step;
    Vector3 side = Cross(dir, m_player->field_0x1C8).Normalized();
    Vector3 up = Cross(side, dir).Normalized();
    m_player->m_rotation = fn_80093D34(m_player, dir, up);
    fn_8009728C(m_player, 0);
    m_player->m_status.Reset(PlayerStatus::OnGround);

#if !defined(VERSION_GUPE8P)
    if (DistanceSquared(m_player->m_position, m_player->field_0xD0) < s_stuckDist * s_stuckDist) {
        m_stuckTimer += dt;
        if (m_stuckTimer > 1.0f) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
            return;
        }
    } else {
        m_stuckTimer = 0.0f;
    }
#endif
}

boost::weak_ptr<Target> LightDash::fn_80089A4C(const Vector3 &pos, const Vector3 &dir) {
    float coneLimit = std::cos(45.0f * (lbl_805FAD38 / 180.0f));
    Vector3 origin;
    origin = pos + dir * MetersToUnits(0.1f);
    boost::weak_ptr<Target> found =
        m_player->field_0x24C->FindTargetInCone(origin, dir, 8, coneLimit);
    boost::shared_ptr<Target> target = found.lock();
    if (target.get() != 0 && target->TestFlags(1)) {
        Vector3 targetPos = target->fn_801E73EC(&origin);
        if (Distance(targetPos, origin) < s_searchRange) {
            return target;
        }
    }
    return boost::weak_ptr<Target>();
}

bool LightDash::fn_80089764() {
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo> colli;
    Line seg(m_player->m_position, m_targetPos);
    if (fn_800979E8(m_player, 0, 0, &colli, 0, 0, &seg, 0, 0x1A93, 0x40000, 2) <= 0.0f) {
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

void LightDash::fn_80076CA4() {}

Behavior *LightDash::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new LightDash(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_80089714(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B08F4 = {
    Player::Behavior::LightDash::Create, fn_80089714, 0};
