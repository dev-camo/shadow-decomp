/* Player::Behavior::LightDash (class name from RTTI): light-dash behaviour. File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorLightDash.h"
#include "Game/CharaColliBaseCharInfo.h"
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
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_800979E8.h"
#include <cmath>

namespace Player {
namespace Behavior {

static const char *s_name = "LightDash";

/* Matching workaround: UnkStartupFloat_800E2570 produces the dynamic startup float initializer(s)
 * in __sinit_PlayerBehaviorLightDash_cpp (USA (GUPE8P) 0x8008A600) and .ctors entry (0x804A9CC0),
 * placing s_searchRange (80.0f) (and s_stuckDist = 1.0f in Japan (GUPJ8P) and PAL (GUPP8P)) in
 * .sbss instead of folding them into .sdata2. Revisit when the original startup initializer
 * expression is identified. */
static const float s_searchRange = UnkStartupFloat_800E2570(80.0f).value;
#if !defined(VERSION_GUPE8P)
static const float s_stuckDist = UnkStartupFloat_800E2570(1.0f).value;
#endif

/* Matching workaround: inline wrapper of fn_8040CE38 so that m_player-> stays an out-of-line
 * boost::shared_ptr<PlayerBase>::operator->() call in fn_802EB454 (same pattern as AddVector in
 * fn_8040_vector_types.h). Revisit when the original vector-scaling helper is identified. */
static inline void ScaleVector(Fn8040Vector3 *v, float s) {
    fn_8040CE38(v, s);
}

/* Collision-kind helpers; the compiler keeps IsPassableColli (USA (GUPE8P) 0x80089884) and
 * GetColliKind (0x800898C8) out of line as local functions (names inferred). */
static inline u16 GetColliKind(const SonicteamUSA::System::CharaColli::CharaColliBase *colli) {
    return colli->field_0x4;
}

static inline bool IsKind4Or5(u32 kind) {
    return kind == 4 || kind == 5;
}

static inline bool IsPassableColli(const SonicteamUSA::System::CharaColli::CharaColliBase *colli) {
    return IsKind4Or5(GetColliKind(colli));
}

LightDash::LightDash(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, 0x14) {}

LightDash::~LightDash() {}

bool LightDash::fn_802EB530(int, const InitializeArgs &) {
    if (!m_player->field_0xA0.Test(3)) {
        return false;
    }
    boost::shared_ptr<Target> target = m_player->field_0x24C->UnkSlot8().lock();
    if (target.get() != 0 && target->TestFlags(8)) {
        return true;
    }
    return false;
}

void LightDash::fn_802EB4B8(int, const InitializeArgs &) {
    fn_80076CC8(m_player->field_0xA8.field_0x0, 2);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x38);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x32);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x36);
    m_player->field_0x1C8 = m_player->field_0xE8;
    m_player->field_0x230->fn_8006CB7C(6, 0.0f);
    fn_800A2D54(m_player->field_0x23C, 5.0f);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x35);
    fn_80077950(m_player->field_0x234, 5);
    m_target = m_player->field_0x24C->UnkSlot8();
    m_targetPos = m_target.lock()->fn_801E73EC(&m_player->m_position);
    m_dir = fn_8040CEE8(m_targetPos - m_player->m_position);
    m_dist = 0.0f;
#if !defined(VERSION_GUPE8P)
    m_stuckTimer = 0.0f;
#endif
    m_sound = m_player->field_0x240->fn_80305C50(0xE, this);
}

void LightDash::fn_802EB454(int) {
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x38);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x36);
    fn_800A2D30(m_player->field_0x23C);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x35);
    fn_8007792C(m_player->field_0x234);
    float scale = 0.5f * (m_dist / s_searchRange) + 0.5f;
    ScaleVector(&m_player->field_0x18, scale);
    m_sound.fn_801D455C();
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

    Fn8040Vector3 toTarget = fn_8040CEE8(m_targetPos - m_player->m_position);
    AddVector(&m_player->field_0x24, toTarget * 5000.0f);
    m_player->field_0x18 = toTarget * fn_8040CF50(m_player->field_0x18);

    if (!fn_80089764()) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        return;
    }

    fn_80079720(m_player.get());
    Fn8040Vector3 pos = m_player->field_0xD0;
    float step = fn_8040D1B4(&m_player->m_position, &pos);
    Fn8040Vector3 dir = fn_8040CEE8(m_targetPos - m_player->m_position);

    if (fn_8040CF90(dir, fn_800796DC(m_player.get())) < 0.0f) {
        do {
            if (target.get() != 0) {
                boost::shared_ptr<CharInfo> owner = target->m_info.lock();
                if (owner.get() != 0) {
                    owner->fn_801DC980(new UseCommand(m_player, target));
                }
            }
            step -= fn_8040D1B4(&m_targetPos, &pos);
            pos = m_targetPos;
            m_target = fn_80089A4C(pos, m_dir);
            if (m_target.expired()) {
                dir = m_dir;
                m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
                break;
            }
            target = m_target.lock();
            Fn8040Vector3 nextPos = target->fn_801E73EC(&pos);
            dir = m_dir = fn_8040CEE8(nextPos - pos);
            m_dist = fn_8040D1B4(&nextPos, &pos);
            m_targetPos = nextPos;
        } while (m_dist < step);
    } else {
        dir = fn_8040CEE8(m_targetPos - pos);
    }

    m_player->m_position = pos + dir * step;
    Fn8040Vector3 side = fn_8040CEE8(fn_8040CFB8(dir, m_player->field_0x1C8));
    Fn8040Vector3 up = fn_8040CEE8(fn_8040CFB8(side, dir));
    m_player->m_rotation = fn_80093D34(m_player, dir, up);
    fn_8009728C(m_player, 0);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 2);

#if !defined(VERSION_GUPE8P)
    if (fn_8040D180(&m_player->m_position, &m_player->field_0xD0) < s_stuckDist * s_stuckDist) {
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

boost::weak_ptr<Target> LightDash::fn_80089A4C(const Fn8040Vector3 &pos, const Fn8040Vector3 &dir) {
    float coneLimit = std::cos(45.0f * (lbl_805FAD38 / 180.0f));
    Fn8040Vector3 origin;
    origin = pos + dir * 1.0f;
    boost::weak_ptr<Target> found = m_player->field_0x24C->fn_802065D8(origin, dir, 8, coneLimit);
    boost::shared_ptr<Target> target = found.lock();
    if (target.get() != 0 && target->TestFlags(1)) {
        Fn8040Vector3 targetPos = target->fn_801E73EC(&origin);
        if (fn_8040D1B4(&targetPos, &origin) < s_searchRange) {
            return target;
        }
    }
    return boost::weak_ptr<Target>();
}

bool LightDash::fn_80089764() {
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo> colli;
    UnkSegment_80020A20 seg(m_player->m_position, m_targetPos);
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
