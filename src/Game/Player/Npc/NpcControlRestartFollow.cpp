/* NpcControlRestartFollow.cpp (filename from RTTI
 * "@unnamed@NpcControlRestartFollow_cpp@::NpcRestartFollow"). The control Restart of the NPCs. The
 * names of the functions are inferred. */
#include "Game/Player/Npc/NpcControlRestartFollow.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CharInfo.h"
#include "Game/Player/GroundRecord.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerController.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/Player/PlayerUtility.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Player::PlayerBase;
using Player::Control::ControlBase;
using Player::Control::InitializeArgs;
using Player::Npc::Npc;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionResult;

namespace {

/* The filter for what may stand between a player and the position beside it: true for everything
 * solid except the players and the NPCs themselves. */
bool IsObstacle(const CollisionFilterRecord *record) {
    if (record->flags & 0x40000) {
        return false;
    }
    if (record->target) {
        CharaColliBaseCharInfo *charColli = dynamic_cast<CharaColliBaseCharInfo *>(record->target);
        if (charColli) {
            boost::shared_ptr<CharInfo> info = charColli->GetOwner().lock();
            if (info) {
                if (info->GetCategory() == CharInfo::CATEGORY_PLAYER) {
                    return false;
                }
                if (info->GetCategory() == CharInfo::CATEGORY_NPC) {
                    return false;
                }
            }
        }
    }
    return (record->flags & 0x1A93) != 0;
}

/* Returns one of the four positions that the control tries. They are 20 units above the player that
 * the NPC follows, 15 units to its right or left, and 20 units behind it (0 and 1) or in front of
 * it (2 and 3). Without such a player the NPC's own position is returned. */
Vector3 GetRestartPosition(const boost::weak_ptr<PlayerBase> &character, int index) {
    RwV3d offsets[4] = {};
    offsets[0].x = 15.0f;
    offsets[0].y = 20.0f;
    offsets[0].z = 20.0f;
    offsets[1].x = -15.0f;
    offsets[1].y = 20.0f;
    offsets[1].z = 20.0f;
    offsets[2].x = 15.0f;
    offsets[2].y = 20.0f;
    offsets[2].z = -20.0f;
    offsets[3].x = -15.0f;
    offsets[3].y = 20.0f;
    offsets[3].z = -20.0f;

    boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(character.lock());
    if (npc) {
        boost::shared_ptr<PlayerBase> target = npc->GetFollowTarget().lock();
        if (target) {
            Vector3 offset;
            offset = target->TransformDirection(
                Vector3(offsets[index].x, offsets[index].y, offsets[index].z));
            return target->m_position + offset;
        }
        return npc->m_position;
    }
    return g_zeroVector;
}

/* NpcRestartFollow (class name from RTTI, with Player::Control::ControlBase as its only base): lets
 * the NPC disappear, moves it beside the player that it follows and lets it appear there. */
class NpcRestartFollow : public ControlBase {
  public:
    NpcRestartFollow(const boost::shared_ptr<PlayerBase> &player);
    virtual ~NpcRestartFollow();
    virtual void Initialize(Player::Control::Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Player::Control::Type::Id nextId);
    virtual void Update(float dt);

    /* Looks for a position beside target: one of the four of GetRestartPosition that has ground
     * within 50 units below it and no obstacle between it and target. Finds none unless target is
     * on the ground, and none while target has the status bits IgnoreSearchPath or Drive. */
    bool FindRestartPosition(const boost::shared_ptr<PlayerBase> &target, Vector3 *position);
    /* Changes back to the control Npc. The NPC does not appear again. */
    void Cancel();
    /* Lets the NPC appear and changes back to the control Npc. */
    void Finish();

    /* "NpcRestartFollow", passed to ControlBase (name inferred). */
    static const char *s_name;

    /* 0x14 */ boost::shared_ptr<Npc> m_npc;
};
CHECK_SIZEOF(NpcRestartFollow, 0x1C);

const char *NpcRestartFollow::s_name = "NpcRestartFollow";

NpcRestartFollow::NpcRestartFollow(const boost::shared_ptr<PlayerBase> &player)
    : ControlBase(player, s_name, Player::Control::Type::Restart) {
    m_npc = boost::dynamic_pointer_cast<Npc>(m_player);
}

NpcRestartFollow::~NpcRestartFollow() {}

void NpcRestartFollow::Initialize(Player::Control::Type::Id, const InitializeArgs &) {
    m_npc->Disappear();
}

void NpcRestartFollow::Finalize(Player::Control::Type::Id) {}

void NpcRestartFollow::Update(float) {
    if (m_npc->GetDisappearRatio() >= 1.0f) {
        boost::shared_ptr<PlayerBase> target = m_npc->GetFollowTarget().lock();
        if (!target) {
            Cancel();
            return;
        }
        Mission::Type::Id selected = MissionManager::Instance()->m_selected;
        if (selected != m_npc->GetMissionType()) {
            Cancel();
            return;
        }
        Vector3 position;
        if (FindRestartPosition(target, &position)) {
            WarpCharacter(boost::weak_ptr<CharInfo>(m_player->m_self), position,
                          target->m_rotation);
            m_npc->m_worldUp = target->m_worldUp;
            Finish();
        }
    }
}

bool NpcRestartFollow::FindRestartPosition(const boost::shared_ptr<PlayerBase> &target,
                                           Vector3 *position) {
    if (!target->m_status.Test(Player::PlayerStatus::OnGround)) {
        return false;
    }
    if (target->m_status.Test(Player::PlayerStatus::IgnoreSearchPath)) {
        return false;
    }
    if (target->m_status.Test(Player::PlayerStatus::Drive)) {
        return false;
    }
    for (int i = 0; i < 4; i++) {
        Vector3 candidate = GetRestartPosition(m_player->m_self, i);
        GroundRecord ground;
        ground.Find(candidate, m_npc->m_worldUp * -50.0f, NULL);
        if (ground.isFound != 0) {
            Line line(target->m_position, candidate);
            CollisionResult *hit = CollisionManagerSingleton::Instance()->FindNearestHit(
                &line, COLLISION_QUERY_ALL, CULLING_GROUP_PLAYER, IsObstacle, 0);
            if (hit) {
                delete hit;
            } else {
                *position = candidate;
                return true;
            }
        }
    }
    return false;
}

void NpcRestartFollow::Cancel() {
    m_npc->m_controller->ChangeControl(InitializeArgs(Player::Control::Type::Npc));
}

void NpcRestartFollow::Finish() {
    m_npc->Appear();
    m_npc->m_controller->ChangeControl(InitializeArgs(Player::Control::Type::Npc));
}

} // namespace

namespace Player {
namespace Npc {

Control::ControlBase *CreateRestartFollow(const boost::shared_ptr<PlayerBase> &player) {
    return new NpcRestartFollow(player);
}

} // namespace Npc
} // namespace Player
