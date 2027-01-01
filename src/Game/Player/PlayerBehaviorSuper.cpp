/* Player::Behavior::Super (class name from RTTI): a player behaviour (behaviour in the class
 * comment). The file name is inferred from the class and the names of the other behaviours: the
 * North American Xbox release links most files of this folder in alphabetical order, and this one
 * (0x7C630) stands between PlayerBehaviorStream.cpp and PlayerBehaviorThrow.cpp there. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorSuper.h"
#include "Game/Common/CharCommand.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerResourceManager.h"
#include "Game/Math/Geometry.h"
#include <cmath>

namespace Player {
namespace Behavior {

/* The CharacterResourceManager entry that Super adds a ref to (AddRef), releases (Release) and
 * waits for (IsLoaded); placeholder name (character/supershadow.one). */
static const CharacterResourceManager::Kind kSuperManagerEntry =
    CharacterResourceManager::KIND_SUPER_SHADOW;

const char *Super::s_name = "Super";

/* The length of the player's velocity at which UpdateAccel's factor reaches 1, and the length of
 * the part along the vector at 0x1C8 of the offset of the player's vector at 0xDC from its
 * position, beyond which UpdateActive adds that part to the acceleration (names inferred). */
static const float s_fullSpeed = MetersToUnits(75.0f);
static const float s_offsetLimit = MetersToUnits(1.0f);

Super::Super(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, Type::Super) {}

Super::~Super() {}

bool Super::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void Super::Initialize(Type::Id, const InitializeArgs &) {
    CharacterResourceManagerSingleton::Instance()->AddRef(kSuperManagerEntry);
    m_player->m_abilities.Set(PlayerAbility::HomingAttack);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    m_player->m_abilities.Set(PlayerAbility::WaitTalking);
    m_accel = 0.0f;
    m_turnRate = 0.0f;
    SetState(STATE_WAIT_LOADED);
}

void Super::Finalize(Type::Id) {
    CharacterResourceManagerSingleton::Instance()->Release(kSuperManagerEntry);
    m_player->m_abilities.Reset(PlayerAbility::HomingAttack);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_abilities.Reset(PlayerAbility::WaitTalking);
}

void Super::OnCommand(CharCommand *command) {
    if (m_state == STATE_WAIT_LOADED) {
        command->m_flags |= CharCommand::FLAG_RECEIVED;
    }
}

void Super::Update(float dt) {
    switch (m_state) {
    case STATE_WAIT_LOADED:
        UpdateWaitLoaded();
        break;
    case STATE_ACTIVE:
        UpdateActive(dt);
        break;
    }
}

void Super::EnterActive() {
    SetState(STATE_ACTIVE);
    m_subState = 0;
}

void Super::UpdateWaitLoaded() {
    if (CharacterResourceManagerSingleton::Instance()->IsLoaded(kSuperManagerEntry)) {
        EnterActive();
    }
}

/* In order:
 * - Only while m_subState is 0 (EnterActive clears it): changes the motion to STATE_SUPER within 10
 *   frames and increments m_subState.
 * - m_accel: UpdateAccel while the status bit HasInput is clear; otherwise 250 when ParallelMove is
 *   set or when the squared length of the vector at 0xB8 is below 0.9 * 0.9; otherwise 250 + 150 *
 *   (dot - 0.766) / (1 - 0.766), where dot is the dot product of the player's facing direction
 *   (PlayerBase::GetForward) and that vector normalised, or 250 when dot is below 0.766.
 * - Adds the vector at 0xB8 times m_accel to the player's acceleration. When the part of the offset
 *   of the vector at 0xDC from the player's position along the vector at 0x1C8 is longer than
 *   s_offsetLimit (compared squared), also adds that part, normalised, times 25.
 * - Calls PlayerBase::UpdatePosition, clears the status bit OnGround and calls MoveWithCollision
 *   with 0.
 * - When ParallelMove is set: sets m_turnRate to 15 and passes GetCameraForward's vector and
 *   m_turnRate * dt to TurnToDirection. Otherwise m_turnRate is 4 while the squared length of the
 *   velocity is at most 150 * 150, 2 when it is above 300 * 300, and in between 2 + 2 *
 *   (length - 300) / -150; then, only when HasInput is set, it passes m_turnRate * dt to
 *   TurnToMoveDirection. */
void Super::UpdateActive(float dt) {
    /* The original compares m_subState with beq and b, which a switch with one case produces
     * (an if gives a single bne). */
    switch (m_subState) {
    case 0:
        m_player->m_motion->SetMotion(PlayerMotion::STATE_SUPER, 10.0f);
        m_subState++;
        break;
    }

    Vector3 vectorB8(m_player->m_inputVector);
    if (!m_player->m_status.Test(PlayerStatus::HasInput)) {
        UpdateAccel();
    } else if (m_player->m_status.Test(PlayerStatus::ParallelMove)) {
        m_accel = 250.0f;
    } else if (m_player->m_inputVector.LengthSquared() < 0.9f * 0.9f) {
        m_accel = 250.0f;
    } else {
        float dot = Dot(m_player->GetForward(), vectorB8.Normalized());
        float factor;
        if (dot < 0.766f) {
            factor = 0.0f;
        } else {
            factor = (dot - 0.766f) / (1.0f - 0.766f);
        }
        m_accel = 150.0f * factor + 250.0f;
    }

    m_player->m_acceleration += vectorB8 * m_accel;

    Vector3 offset = m_player->m_lastSetPosition - m_player->m_position;
    Vector3 along;
    SplitVector(&along, 0, offset, m_player->m_normal);
    if (along.LengthSquared() > s_offsetLimit * s_offsetLimit) {
        m_player->m_acceleration += along.Normalized() * 25.0f;
    }

    m_player->UpdatePosition();
    m_player->m_status.Reset(PlayerStatus::OnGround);
    MoveWithCollision(m_player, 0);

    if (m_player->m_status.Test(PlayerStatus::ParallelMove)) {
        m_turnRate = 15.0f;
        TurnToDirection(m_player, GetCameraForward(m_player), m_turnRate * dt);
    } else {
        float speedSquared = m_player->m_velocity.LengthSquared();
        if (speedSquared <= 22500.0f) {
            m_turnRate = 4.0f;
        } else if (speedSquared > 90000.0f) {
            m_turnRate = 2.0f;
        } else {
            float speed = std::sqrt(speedSquared);
            m_turnRate = 2.0f * ((speed - 300.0f) / -150.0f) + 2.0f;
        }

        if (m_player->m_status.Test(PlayerStatus::HasInput)) {
            TurnToMoveDirection(m_player, m_turnRate * dt);
        }
    }
}

void Super::UpdateAccel() {
    float factor = m_player->m_velocity.Length() / s_fullSpeed;
    factor = Min(factor, 1.0f);
    m_accel = 150.0f * factor + 250.0f;
}

Behavior *Super::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Super(player);
}

void Super::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_superBehaviorDesc = {Super::Create, Super::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
