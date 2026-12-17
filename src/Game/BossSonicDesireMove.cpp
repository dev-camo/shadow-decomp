/* Player::Npc::BossSonic::Desire::Move (class name from RTTI). The file name is inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/BossSonicDesireBase.h"
#include "Game/BossSonicControlRestart.h"
#include "Game/CharInfo.h"
#include "Game/Diablon.h"
#include "Game/Npc.h"
#include "Game/PlayerBase.h"
#include "Game/SharedConstants.h"
#include "Game/fn_8040_vector_types.h"
#include <cmath>

namespace Player {
namespace Npc {
namespace BossSonic {
namespace Desire {

/* Chooses a point for Boss Sonic (BossSonicWork::field_0x30; role as a movement goal inferred)
 * and fills while the work's state value at field_0x4.field_0x4 is 1 (behaviour from Update; the
 * method names are placeholders, the roles in their comments are inferred). "partner" is the
 * character at field_0x20 (the one that BossSonic's creator receives) and "target" the one at
 * m_target. Unchecked contract: m_work and its parameter table (field_0x2C) are never null; the
 * characters are used only while both weak pointers are live, and the work's Npc pointer is then
 * assumed live too. */
class Move : public BossSonicDesireBase {
  public:
    explicit Move(const boost::shared_ptr<BossSonicWork> &work)
        : BossSonicDesireBase(work, "Move", 0) {}
    virtual ~Move();
    virtual void Update(float dt);
    virtual void OnSelect();

    /* Updates field_0x30 with fn_80338560 while bit 0 of the work's field_0x0 is set, otherwise
     * with fn_80338818. */
    void fn_80338B04();
    /* When the partner faces the target (within 90 degrees) and is closer to it than the table's
     * field_0xC4, picks the point 50 units in front of the partner. Otherwise picks the best of a
     * point 10 units from the target towards Boss Sonic and two points to either side of the
     * partner-target midpoint (fn_80338C74). */
    void fn_80338818();
    /* Picks the best (fn_80338C74) of two points to either side of the point 50 units in front of
     * the partner and, when Boss Sonic is in front of the partner, a point 10 units from the target
     * towards Boss Sonic. */
    void fn_80338560();
};
CHECK_SIZEOF(Move, 0x1C);

/* Returns whether `to` lies within angle radians of the direction `from` faces, measured in the
 * horizontal plane (behaviour inferred). */
static bool fn_80338DF8(const boost::shared_ptr<CharInfo> &from,
                        const boost::shared_ptr<CharInfo> &to, float angle) {
    Fn8040Vector3 forward(0.0f, 0.0f, -1.0f);
    forward = fn_8040D0AC(forward, from->m_rotation.y);
    Fn8040Vector3 direction(to->m_position - from->m_position);
    direction.y = 0.0f;
    fn_8040CE74(&direction);
    float dot = fn_8040CF90(forward, direction);
    return dot > std::cos(angle);
}

/* Returns the horizontal distance between a and b (behaviour inferred). */
static float fn_80338DAC(const boost::shared_ptr<CharInfo> &a,
                         const boost::shared_ptr<CharInfo> &b) {
    Fn8040Vector3 offset(a->m_position - b->m_position);
    offset.y = 0.0f;
    return fn_8040CF50(offset);
}

/* Returns offset turned by base's y rotation and moved to base's position, at height 0 (behaviour
 * inferred). */
static Fn8040Vector3 fn_80338D38(const boost::shared_ptr<CharInfo> &base,
                                 const Fn8040Vector3 &offset) {
    Fn8040Vector3 position(fn_8040D0AC(offset, base->m_rotation.y));
    position += base->m_position;
    position.y = 0.0f;
    return position;
}

/* Returns the candidate that lies furthest along the Npc's facing direction (fn_800796DC), or the
 * zero vector when none beats a dot product of -2 (behaviour inferred). count must be at least 1:
 * the loop tests it only after the first candidate. */
static Fn8040Vector3 fn_80338C74(const boost::shared_ptr<Npc> &npc, const Fn8040Vector3 *candidates,
                                 int count) {
    Fn8040Vector3 forward(fn_800796DC(npc.get()));
    const Fn8040Vector3 *best = 0;
    float bestDot = -2.0f;
    do {
        float dot = fn_8040CF90(forward, *candidates - npc->m_position);
        if (bestDot < dot) {
            bestDot = dot;
            best = candidates;
        }
        count--;
        candidates++;
    } while (count > 0);
    if (best) {
        return *best;
    }
    return Fn8040Vector3(0.0f, 0.0f, 0.0f);
}

Move::~Move() {}

/* Refreshes the chosen point, then while the work's state value is 1 adds dt divided by the table's
 * field_0xC0, or 1 when that time is 0 or less. */
void Move::Update(float dt) {
    fn_80338B04();
    if (m_work->field_0x4.GetField0x4() == 1) {
        float fillTime = m_work->field_0x2C->field_0xC0;
        m_value += fillTime <= 0.0f ? 1.0f : dt / fillTime;
    }
}

/* Passes 2 to the state at the work's field_0x4, then empties the desire. */
void Move::OnSelect() {
    BossSonicDesireBase::OnSelect();
    m_work->field_0x4.fn_8033A8DC(2);
    m_value = 0.0f;
}

void Move::fn_80338B04() {
    if (m_work->TestFlag(0)) {
        fn_80338560();
    } else {
        fn_80338818();
    }
}

void Move::fn_80338818() {
    if (!m_work->m_target.expired() && !m_work->field_0x20.expired()) {
        boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
        boost::shared_ptr<CharInfo> partner = m_work->field_0x20.lock();
        boost::shared_ptr<CharInfo> target = m_work->m_target.lock();
        if (fn_80338DF8(partner, target, 90.0f * (lbl_805FAD38 / 180.0f)) &&
            fn_80338DAC(partner, target) < m_work->field_0x2C->field_0xC4) {
            m_work->field_0x30 = fn_80338D38(partner, Fn8040Vector3(0.0f, 0.0f, -50.0f));
        } else {
            Fn8040Vector3 candidates[3];
            int count = 0;
            Fn8040Vector3 midpoint;
            midpoint = (partner->m_position + target->m_position) * 0.5f;
            candidates[count++] =
                target->m_position + fn_8040CEE8(npc->m_position - target->m_position) * 10.0f;
            Fn8040Vector3 side(fn_8040CFB8(fn_8040CEE8(candidates[0] - midpoint),
                                           Fn8040Vector3(0.0f, 1.0f, 0.0f)));
            side = fn_8040CEE8(side) * m_work->field_0x2C->field_0xC8;
            candidates[count++] = midpoint + side;
            candidates[count++] = midpoint - side;
            m_work->field_0x30 = fn_80338C74(npc, candidates, count);
        }
    }
}

void Move::fn_80338560() {
    if (!m_work->m_target.expired() && !m_work->field_0x20.expired()) {
        boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
        boost::shared_ptr<CharInfo> partner = m_work->field_0x20.lock();
        boost::shared_ptr<CharInfo> target = m_work->m_target.lock();
        Fn8040Vector3 candidates[3];
        int count = 0;
        Fn8040Vector3 center;
        center = fn_80338D38(partner, Fn8040Vector3(0.0f, 0.0f, -50.0f));
        Fn8040Vector3 forward;
        forward = Fn8040Vector3(0.0f, 0.0f, -1.0f);
        forward = fn_8040D0AC(forward, partner->m_rotation.y);
        Fn8040Vector3 side(fn_8040CFB8(forward, Fn8040Vector3(0.0f, 1.0f, 0.0f)));
        fn_8040CE74(&forward);
        candidates[count++] = center + side * m_work->field_0x2C->field_0xCC;
        candidates[count++] = center - side * m_work->field_0x2C->field_0xCC;
        if (fn_8040CF90(npc->m_position - partner->m_position, forward) > 0.0f) {
            candidates[count++] =
                target->m_position + fn_8040CEE8(npc->m_position - target->m_position) * 10.0f;
        }
        m_work->field_0x30 = fn_80338C74(npc, candidates, count);
    }
}

} // namespace Desire
} // namespace BossSonic
} // namespace Npc
} // namespace Player

boost::shared_ptr<Player::Npc::BossSonic::Desire::BossSonicDesireBase>
fn_80338394(const boost::shared_ptr<Player::Npc::BossSonic::BossSonicWork> &work) {
    return boost::shared_ptr<Player::Npc::BossSonic::Desire::BossSonicDesireBase>(
        new Player::Npc::BossSonic::Desire::Move(work));
}
