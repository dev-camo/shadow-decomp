/* Player::Behavior::Ottotto (class name from RTTI): the player sways at the edge of a cliff. File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/PlayerBehaviorOttotto.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/SoundBase.h"

namespace Player {
namespace Behavior {

Ottotto::Ottotto(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, "Ottotto", Type::Ottotto) {}

Ottotto::~Ottotto() {}

bool Ottotto::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void Ottotto::Initialize(Type::Id, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_status.Set(PlayerStatus::OnGround);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_OTTOTTO, 0.0f);
    m_mode = 0;
}

void Ottotto::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
}

void Ottotto::Update(float) {
    switch (m_mode) {
    case 0:
        m_player->m_sound->PlaySound(0x15);
        m_mode++;
        break;
    }

    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
    if (IsMotionEnd(m_player)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
    }
}

Behavior *Ottotto::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Ottotto(player);
}

const BehaviorDesc g_ottottoBehaviorDesc = {Ottotto::Create, 0, 0};

} // namespace Behavior
} // namespace Player
