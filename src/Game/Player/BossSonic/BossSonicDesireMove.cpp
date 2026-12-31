/* Player::Npc::BossSonic::Desire::Move (class name from RTTI). The file name is inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Player/BossSonic/BossSonicDesireBase.h"
#include "Game/Player/BossSonic/BossSonicControlRestart.h"
#include "Game/Common/CharInfo.h"
#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Math/Geometry.h"
#include <cmath>

namespace Player {
namespace Npc {
namespace BossSonic {
namespace Desire {

/* Chooses a movement goal for Boss Sonic (BossSonicWork::m_moveGoal) and fills while m_state is
 * ACTION_IDLE (behaviour from Update; method and helper names inferred). Unchecked contract:
 * m_work and m_work->m_params are never null; the characters are used only while both weak
 * pointers are live, and m_work->m_npc is then assumed live too. */
class Move : public BossSonicDesireBase {
  public:
    explicit Move(const boost::shared_ptr<BossSonicWork> &work)
        : BossSonicDesireBase(work, "Move", 0) {}
    virtual ~Move();
    virtual void Update(float dt);
    virtual void OnSelect();

    /* Updates m_moveGoal with SelectUnderGoal while BossSonicWork::FLAG_TO_UNDER (ToUnderCommand)
     * is set, otherwise with SelectNormalGoal (names inferred). */
    void UpdateGoal();
    /* When the partner faces the target (within 90 degrees) and is closer to it than
     * m_params->sonicMoveNearPartnerDist, picks the point 50 units in front of the partner.
     * Otherwise picks the best of a point 10 units from the target towards Boss Sonic and two
     * points to either side of the partner-target midpoint (SelectForwardCandidate; name
     * inferred). */
    void SelectNormalGoal();
    /* Picks the best (SelectForwardCandidate) of two points to either side of the point 50 units
     * in front of the partner and, when Boss Sonic is in front of the partner, a point 10 units
     * from the target towards Boss Sonic (name inferred). */
    void SelectUnderGoal();
};
CHECK_SIZEOF(Move, 0x1C);

/* Returns whether `to` lies within angle radians of the direction `from` faces, measured in the
 * horizontal plane (name and behaviour inferred). */
static bool IsWithinAngleXZ(const boost::shared_ptr<CharInfo> &from,
                            const boost::shared_ptr<CharInfo> &to, float angle) {
    Vector3 forward(0.0f, 0.0f, -1.0f);
    forward = RotateY(forward, from->m_rotation.y);
    Vector3 direction(to->m_position - from->m_position);
    direction.y = 0.0f;
    direction.Normalize();
    float dot = Dot(forward, direction);
    return dot > std::cos(angle);
}

/* Returns the horizontal distance between a and b (name and behaviour inferred). */
static float DistanceXZ(const boost::shared_ptr<CharInfo> &a,
                        const boost::shared_ptr<CharInfo> &b) {
    Vector3 offset(a->m_position - b->m_position);
    offset.y = 0.0f;
    return offset.Length();
}

/* Returns offset turned by base's y rotation and moved to base's position, at height 0 (name and
 * behaviour inferred). */
static Vector3 TransformOffsetXZ(const boost::shared_ptr<CharInfo> &base, const Vector3 &offset) {
    Vector3 position(RotateY(offset, base->m_rotation.y));
    position += base->m_position;
    position.y = 0.0f;
    return position;
}

/* Returns the candidate that lies furthest along the Npc's facing direction
 * (PlayerBase::GetForward), or the zero vector when none beats a dot product of -2 (name and
 * behaviour inferred). count must be at least 1: the loop tests it only after the first
 * candidate. */
static Vector3 SelectForwardCandidate(const boost::shared_ptr<Npc> &npc, const Vector3 *candidates,
                                      int count) {
    Vector3 forward(npc->GetForward());
    const Vector3 *best = 0;
    float bestDot = -2.0f;
    do {
        float dot = Dot(forward, *candidates - npc->m_position);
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
    return Vector3(0.0f, 0.0f, 0.0f);
}

Move::~Move() {}

/* Refreshes the chosen point, then while m_state is ACTION_IDLE adds dt divided by
 * m_params->sonicMoveDesireFillTime, or 1 when that time is 0 or less. */
void Move::Update(float dt) {
    UpdateGoal();
    if (m_work->m_state.GetCurrent() == WorkState::ACTION_IDLE) {
        float fillTime = m_work->m_params->sonicMoveDesireFillTime;
        m_value += fillTime <= 0.0f ? 1.0f : dt / fillTime;
    }
}

/* Requests ACTION_MOVE in m_work->m_state, then empties the desire. */
void Move::OnSelect() {
    BossSonicDesireBase::OnSelect();
    m_work->m_state.Request(WorkState::ACTION_MOVE);
    m_value = 0.0f;
}

void Move::UpdateGoal() {
    if (m_work->TestFlag(BossSonicWork::FLAG_TO_UNDER)) {
        SelectUnderGoal();
    } else {
        SelectNormalGoal();
    }
}

void Move::SelectNormalGoal() {
    if (!m_work->m_target.expired() && !m_work->m_partner.expired()) {
        boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
        boost::shared_ptr<CharInfo> partner = m_work->m_partner.lock();
        boost::shared_ptr<CharInfo> target = m_work->m_target.lock();
        if (IsWithinAngleXZ(partner, target, 90.0f * (g_pi / 180.0f)) &&
            DistanceXZ(partner, target) < m_work->m_params->sonicMoveNearPartnerDist) {
            m_work->m_moveGoal =
                TransformOffsetXZ(partner, Vector3(0.0f, 0.0f, MetersToUnits(-5.0f)));
        } else {
            Vector3 candidates[3];
            int count = 0;
            Vector3 midpoint;
            midpoint = (partner->m_position + target->m_position) * 0.5f;
            candidates[count++] =
                target->m_position +
                (npc->m_position - target->m_position).Normalized() * MetersToUnits(1.0f);
            Vector3 side(Cross((candidates[0] - midpoint).Normalized(), Vector3(0.0f, 1.0f, 0.0f)));
            side = side.Normalized() * m_work->m_params->sonicMoveMidpointSideOffset;
            candidates[count++] = midpoint + side;
            candidates[count++] = midpoint - side;
            m_work->m_moveGoal = SelectForwardCandidate(npc, candidates, count);
        }
    }
}

void Move::SelectUnderGoal() {
    if (!m_work->m_target.expired() && !m_work->m_partner.expired()) {
        boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
        boost::shared_ptr<CharInfo> partner = m_work->m_partner.lock();
        boost::shared_ptr<CharInfo> target = m_work->m_target.lock();
        Vector3 candidates[3];
        int count = 0;
        Vector3 center;
        center = TransformOffsetXZ(partner, Vector3(0.0f, 0.0f, MetersToUnits(-5.0f)));
        Vector3 forward;
        forward = Vector3(0.0f, 0.0f, -1.0f);
        forward = RotateY(forward, partner->m_rotation.y);
        Vector3 side(Cross(forward, Vector3(0.0f, 1.0f, 0.0f)));
        forward.Normalize();
        candidates[count++] = center + side * m_work->m_params->sonicMoveUnderSideOffset;
        candidates[count++] = center - side * m_work->m_params->sonicMoveUnderSideOffset;
        if (Dot(npc->m_position - partner->m_position, forward) > 0.0f) {
            candidates[count++] =
                target->m_position +
                (npc->m_position - target->m_position).Normalized() * MetersToUnits(1.0f);
        }
        m_work->m_moveGoal = SelectForwardCandidate(npc, candidates, count);
    }
}

boost::shared_ptr<BossSonicDesireBase> CreateMove(const boost::shared_ptr<BossSonicWork> &work) {
    return boost::shared_ptr<BossSonicDesireBase>(new Move(work));
}

} // namespace Desire
} // namespace BossSonic
} // namespace Npc
} // namespace Player
