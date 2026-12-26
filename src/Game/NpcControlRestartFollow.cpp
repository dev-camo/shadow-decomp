/* Game/NpcControlRestartFollow.cpp (filename from RTTI
 * "@unnamed@NpcControlRestartFollow_cpp@::NpcRestartFollow"). Teleports an NPC near the followed
 * player when a clear ground position is found and changes back to the control Npc. */
#include "Game/NpcControlRestartFollow.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharInfo.h"
#include "Game/GroundRecord.h"
#include "Game/Npc.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerController.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/MissionManager.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/fn_800B8000.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Player::PlayerBase;
using Player::Control::ControlBase;
using Player::Control::InitializeArgs;
using Player::Npc::Npc;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionResult;

namespace {

bool fn_8006DC80(const UnkProbeFilterRecord *record) {
    if (record->flags & 0x40000) {
        return false;
    }
    if (record->target != NULL) {
        CharaColliBaseCharInfo *charColli = dynamic_cast<CharaColliBaseCharInfo *>(record->target);
        if (charColli != NULL) {
            boost::shared_ptr<CharInfo> info = charColli->GetOwner().lock();
            if (info) {
                if (info->field_0x5C == 1) {
                    return false;
                }
                if (info->field_0x5C == 2) {
                    return false;
                }
            }
        }
    }
    return (record->flags & 0x1A93) != 0;
}

Vector3 fn_8006DA60(const boost::weak_ptr<PlayerBase> &weakPlayer, int index) {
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

    boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(weakPlayer.lock());
    if (npc) {
        boost::shared_ptr<PlayerBase> target = npc->fn_8007363C().lock();
        if (target) {
            Vector3 offset;
            offset = target->TransformDirection(
                Vector3(offsets[index].x, offsets[index].y, offsets[index].z));
            return target->m_position + offset;
        }
        return npc->m_position;
    }
    return lbl_805E07A0;
}

class NpcRestartFollow : public ControlBase {
  public:
    NpcRestartFollow(const boost::shared_ptr<PlayerBase> &player);
    virtual ~NpcRestartFollow();
    virtual void Initialize(Player::Control::Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Player::Control::Type::Id nextId);
    virtual void Update(float dt);

    bool fn_8006D3B4(const boost::shared_ptr<PlayerBase> &target, Vector3 *outPos);
    void fn_8006D360();
    void fn_8006D2B0();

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
    m_npc->fn_80073964();
}

void NpcRestartFollow::Finalize(Player::Control::Type::Id) {}

void NpcRestartFollow::Update(float) {
    if (m_npc->fn_80073908() >= 1.0f) {
        boost::shared_ptr<PlayerBase> target = m_npc->fn_8007363C().lock();
        if (!target) {
            fn_8006D360();
            return;
        }
        MissionType selected = MissionManager::Instance()->m_selected;
        if (selected != m_npc->fn_80073A08()) {
            fn_8006D360();
            return;
        }
        Vector3 pos;
        if (fn_8006D3B4(target, &pos)) {
            fn_800B8000(boost::weak_ptr<CharInfo>(m_player->m_self), pos, target->m_rotation);
            m_npc->m_worldUp = target->m_worldUp;
            fn_8006D2B0();
        }
    }
}

bool NpcRestartFollow::fn_8006D3B4(const boost::shared_ptr<PlayerBase> &target, Vector3 *outPos) {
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
        Vector3 cand = fn_8006DA60(m_player->m_self, i);
        GroundRecord rec;
        FindGround(&rec, cand, m_npc->m_worldUp * -50.0f, NULL);
        if (rec.isFound != 0) {
            Line seg(target->m_position, cand);
            CollisionResult *hit =
                ProbeWorldSingleton::Instance()->fn_80021E24(&seg, 3, 2, fn_8006DC80, 0);
            if (hit != NULL) {
                delete hit;
            } else {
                *outPos = cand;
                return true;
            }
        }
    }
    return false;
}

void NpcRestartFollow::fn_8006D360() {
    m_npc->m_controller->ChangeControl(InitializeArgs(Player::Control::Type::Npc));
}

void NpcRestartFollow::fn_8006D2B0() {
    m_npc->fn_8007393C();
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
