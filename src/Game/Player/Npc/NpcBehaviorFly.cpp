/* Player::Behavior::Fly (class name from RTTI): an NPC flies. The file name is inferred from the
 * class, with the prefix Npc (see NpcBehaviorFirstMeet.cpp). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Player/Npc/NpcBehaviorFly.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Math/Geometry.h"

namespace Player {
namespace Behavior {

const char *Fly::s_name = "Fly";

Fly::Fly(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, Type::Idle) {
    m_npc = boost::dynamic_pointer_cast<Npc::Npc>(m_player);
}

Fly::~Fly() {}

bool Fly::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void Fly::Initialize(Type::Id, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_IDLE, 5.0f);
}

void Fly::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
}

void Fly::OnCommand(CharCommand *) {}

void Fly::Update(float dt) {
    m_player->m_acceleration += m_player->m_inputVector * 1200.0f;
    m_player->m_status.Set(PlayerStatus::OnGround);
    m_player->UpdatePosition();
    m_player->m_status.Reset(PlayerStatus::OnGround);
    MoveWithCollision(m_player, 0);

    Angle3 rot = m_player->m_rotation;
    if (m_player->m_velocity.LengthSquared() >= 40000.0f) {
        rot = ForwardUpToRotationZXY(m_player->m_velocity, m_player->m_worldUp);
    } else if (m_npc) {
        boost::shared_ptr<PlayerBase> target = m_npc->GetFollowTarget().lock();
        if (target) {
            Vector3 diff(target->m_position - m_npc->m_position);
            SplitVector(0, &diff, diff, target->m_worldUp);
            if (diff.LengthSquared() > 25.0f) {
                Vector3 up(target->m_worldUp);
                rot = ForwardUpToRotationZXY(diff.Normalized(), up);
            }
        }
    }

    m_player->m_rotation = SlerpRotation(&m_player->m_rotation, &rot, ROTATE_ORDER_ZXY, 4.0f * dt);

    float speed = m_player->m_velocity.Length();
    float rate;
    if (speed < 20.0f) {
        rate = speed / 20.0f;
    } else if (speed < 40.0f) {
        rate = (speed - 20.0f) / 20.0f;
        rate += 1.0f;
    } else if (speed < 100.0f) {
        rate = (speed - 40.0f) / 60.0f;
        rate += 2.0f;
    } else {
        rate = 3.0f;
    }
    m_player->m_motion->SetMotionParameter(rate);
}

Behavior *Fly::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Fly(player);
}

void Fly::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_flyBehaviorDesc = {Fly::Create, Fly::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
