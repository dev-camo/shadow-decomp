/* The fly-type NPC control. The file name and the class's unnamed namespace come from the RTTI
 * name "@unnamed@NpcControlFlyType_cpp@::NpcFlyType". Method names marked "(name inferred)" are
 * not original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Player/Npc/NpcControlFlyType.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerHistory.h"
#include "Game/Player/Npc/HideDistantNpc.h"
#include "Game/Player/PlayerKind.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <math.h>

using Player::PlayerBase;
using Player::Control::ControlBase;
using Player::Control::InitializeArgs;
using Player::Npc::Npc;

namespace {

/* NpcFlyType (class name from RTTI, with Player::Control::ControlBase as its only base): the
 * control Npc of the flying NPCs, 0x34 bytes. Each update moves a point near the player that the
 * NPC follows (UpdateTargetPoint) and, while the NPC is active, sends the NPC an AccelerateCommand
 * derived from that player's movement and an AccelerateInputCommand towards the point
 * (SendMoveCommands). Member and helper names are inferred.
 *
 * The control tests none of the following:
 * - The constructor indexes the 20-record table at USA (GUPE8P) 0x804F1834 with the player's
 *   character, so it must be 0 to 19.
 * - Whenever Update gets past HideDistantNpc, the player must be a Player::Npc::Npc.
 * - When SendMoveCommands sends the AccelerateCommand, the followed player's m_history must be
 *   live. */
class NpcFlyType : public ControlBase {
  public:
    NpcFlyType(const boost::shared_ptr<PlayerBase> &player);
    virtual ~NpcFlyType();
    /* Starts the point at the player's position. Neither argument is read. */
    virtual void Initialize(Player::Control::Type::Id previousId, const InitializeArgs &args);
    /* Empty. */
    virtual void Finalize(Player::Control::Type::Id nextId);
    /* Unless HideDistantNpc returns true for the player, moves the point and then sends the
     * commands. The argument is not read. */
    virtual void Update(float dt);

    void UpdateTargetPoint();
    void SendMoveCommands();

    /* "NpcFlyType", which the constructor passes to the base (name inferred). */
    static const char *s_name;

    /* The player as a Player::Npc::Npc (null when it is not one). */
    /* 0x14 */ boost::shared_ptr<Npc> m_npc;
    /* The point that the NPC is steered to (see UpdateTargetPoint). */
    /* 0x1C */ Vector3 m_point;
    /* The three floats at 0xC of the player's record in the character table: the longest distance
     * of the point from the goal, which is also the distance to the followed player below which
     * the steering is slowed; the height of the goal above that player; and the goal's distance
     * to the side (see UpdateTargetPoint and SendMoveCommands). */
    /* 0x28 */ float m_radius;
    /* 0x2C */ float m_height;
    /* 0x30 */ float m_sideDistance;
};
CHECK_SIZEOF_GC(NpcFlyType, 0x34);
CHECK_SIZEOF_PS2(NpcFlyType, 0x40);

const char *NpcFlyType::s_name = "NpcFlyType";

NpcFlyType::NpcFlyType(const boost::shared_ptr<PlayerBase> &player)
    : ControlBase(player, s_name, Player::Control::Type::Npc) {
    m_npc = boost::dynamic_pointer_cast<Npc>(m_player);
    m_radius = g_characterTable[m_player->GetCharacter()].flyRadius;
    m_height = g_characterTable[m_player->GetCharacter()].flyHeight;
    m_sideDistance = g_characterTable[m_player->GetCharacter()].flySideDistance;
}

NpcFlyType::~NpcFlyType() {}

void NpcFlyType::Initialize(Player::Control::Type::Id, const InitializeArgs &) {
    m_point = m_player->m_position;
}

void NpcFlyType::Finalize(Player::Control::Type::Id) {}

void NpcFlyType::Update(float) {
    if (HideDistantNpc(m_player->m_self, m_player->m_position)) {
        return;
    }

    UpdateTargetPoint();
    SendMoveCommands();
}

/* Moves the point (name inferred). With the followed player's vectors from PlayerBase::GetUp (its
 * up direction, inferred) and PlayerBase::GetForward (its forward direction) and the normalised
 * cross product of the second with the first, the goal is the followed player's position plus
 * m_height along the up direction, plus or minus m_sideDistance along the cross product: plus when
 * the NPC is on that side (dot product not below 0). The point's offset from the goal keeps its
 * part along the up direction between 0 and one metre: a negative part is removed and a larger one
 * cut to that height. When the offset was longer than m_radius before that, it becomes its
 * direction times m_radius. The point becomes the goal plus the offset. */
void NpcFlyType::UpdateTargetPoint() {
    boost::shared_ptr<PlayerBase> followed = m_npc->GetFollowTarget().lock();
    if (followed) {
        Vector3 up = followed->GetUp();
        Vector3 forward = followed->GetForward();
        Vector3 side = Cross(forward, up).Normalized();
        Vector3 goal = followed->m_position + up * m_height;
        if (Dot(side, m_player->m_position - followed->m_position) >= 0.0f) {
            goal += side * m_sideDistance;
        } else {
            goal -= side * m_sideDistance;
        }

        Vector3 offset = m_point - goal;
        float distance = offset.Length();
        float height = Dot(offset, up);
        if (height < 0.0f) {
            offset -= up * height;
        } else if (height > MetersToUnits(1.0f)) {
            offset -= up * (height - MetersToUnits(1.0f));
        }
        if (distance > m_radius) {
            offset = offset.Normalized() * m_radius;
        }
        m_point = goal + offset;
    }
}

/* Sends the commands (name inferred). When the dot product of the followed player's forward
 * direction (PlayerBase::GetForward) with the normalised direction from the NPC to that player is
 * above 0.26, it sends an AccelerateCommand with the acceleration in the followed player's newest
 * history record minus the followed player's m_gravity, scaled by the fourth root of (dot - 0.26) /
 * 0.74 clamped to [0, 1]. Then it sends an AccelerateInputCommand with the normalised direction
 * from the NPC to the point, scaled by the distance over 20 when the distance is below 20, and by
 * 0.25 when the followed player is nearer to the NPC than m_radius. Both commands are sent with 4
 * and are null when their allocation fails. */
void NpcFlyType::SendMoveCommands() {
    if (m_npc->IsActive()) {
        boost::shared_ptr<PlayerBase> followed = m_npc->GetFollowTarget().lock();
        if (followed) {
            Vector3 toFollowed = followed->m_position - m_npc->m_position;
            float facing = Dot(followed->GetForward(), toFollowed.Normalized());
            if (facing > 0.26f) {
                float scale = (facing - 0.26f) / 0.74f;
                scale = Clamp(scale, 0.0f, 1.0f);
                scale = powf(scale, 0.25f);
                Player::PlayerHistoryRecord *record = followed->m_history->GetRecord(0);
                Vector3 delta = record->acceleration - followed->m_gravity;
                m_player->ReceiveCommand(new AccelerateCommand(delta * scale, 4));
            }

            Vector3 direction = m_point - m_npc->m_position;
            float distance = direction.Length();
            direction.Normalize();
            if (distance < 20.0f) {
                direction *= distance / 20.0f;
            }
            if (toFollowed.Length() < m_radius) {
                direction *= 0.25f;
            }
            m_player->ReceiveCommand(new AccelerateInputCommand(direction, 4));
        }
    }
}

} // namespace

namespace Player {
namespace Npc {
namespace FlyType {

Control::ControlBase *CreateControl(const boost::shared_ptr<PlayerBase> &player) {
    return new NpcFlyType(player);
}

} // namespace FlyType
} // namespace Npc
} // namespace Player
