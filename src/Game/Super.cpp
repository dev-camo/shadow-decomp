/* Player::Behavior::Super (class name from RTTI): a player behaviour (behaviour in the class
 * comment). File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Super.h"
#include "Game/CharCommand.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/Player.h"
#include "Game/PlayerMotion.h"
#include "Game/CharacterResourceManager.h"
#include "Game/fn_8040_vector_types.h"
#include <cmath>

/* The length of the player's vector at 0x18 at which UpdateAccel's factor reaches 1, and the
 * length of the part along the vector at 0x1C8 of the offset of the player's vector at 0xDC from
 * its position, beyond which UpdateActive adds that part to the vector at 0x24 (names inferred). */
static const float s_fullSpeed = MetersToUnits(75.0f);
static const float s_offsetLimit = MetersToUnits(1.0f);

namespace Player {
namespace Behavior {

/* The CharacterResourceManager entry that Super adds a ref to (AddRef), releases (Release) and
 * waits for (IsLoaded); placeholder name (character/supershadow.one). */
static const CharacterResourceManager::Kind kSuperManagerEntry =
    CharacterResourceManager::KIND_SUPER_SHADOW;

const char *Super::s_name = "Super";

Super::Super(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x22) {}

Super::~Super() {}

bool Super::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void Super::Initialize(int, const InitializeArgs &) {
    CharacterResourceManagerSingleton::Instance()->AddRef(kSuperManagerEntry);
    m_player->m_abilities.Set(PlayerAbility::HomingAttack);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    m_player->m_abilities.Set(PlayerAbility::WaitTalking);
    m_accel = 0.0f;
    field_0x28 = 0.0f;
    SetState(STATE_WAIT_LOADED);
}

void Super::fn_802EB454(int) {
    CharacterResourceManagerSingleton::Instance()->Release(kSuperManagerEntry);
    m_player->m_abilities.Reset(PlayerAbility::HomingAttack);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_abilities.Reset(PlayerAbility::WaitTalking);
}

void Super::fn_80072420(CharCommand *command) {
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
 * - Only while m_subState is 0 (EnterActive clears it): calls the motion's fn_8006CB7C with 0x2B
 *   and 10.0f and increments m_subState.
 * - m_accel: UpdateAccel while the status bit HasInput is clear; otherwise 250 when ParallelMove is
 *   set or when the squared length of the vector at 0xB8 is below 0.9 * 0.9; otherwise 250 + 150 *
 *   (dot - 0.766) / (1 - 0.766), where dot is the dot product of the player's facing direction
 *   (PlayerBase::GetForward) and that vector normalised, or 250 when dot is below 0.766.
 * - Adds the vector at 0xB8 times m_accel to the player's vector at 0x24. When the part of the
 *   offset of the vector at 0xDC from the player's position along the vector at 0x1C8 is longer
 *   than s_offsetLimit (compared squared), also adds that part, normalised, times 25.
 * - Calls PlayerBase::UpdatePosition, clears the status bit OnGround and calls fn_8009728C with 0.
 * - When ParallelMove is set: sets field_0x28 to 15 and passes fn_80093FC0's vector and field_0x28
 *   * dt to fn_80093BA0. Otherwise field_0x28 is 4 while the squared length of the vector at 0x18
 *   is at most 150 * 150, 2 when it is above 300 * 300, and in between 2 + 2 * (length - 300) /
 *   -150; then, only when HasInput is set, it passes field_0x28 * dt to fn_80093AF8. */
void Super::UpdateActive(float dt) {
    /* The original compares m_subState with beq and b, which a switch with one case produces
     * (an if gives a single bne). */
    switch (m_subState) {
    case 0:
        m_player->m_motion->fn_8006CB7C(0x2B, 10.0f);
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

    m_player->field_0x24 += vectorB8 * m_accel;

    Vector3 offset = m_player->m_lastSetPosition - m_player->m_position;
    Vector3 along;
    fn_8040F990(&along, 0, offset, m_player->m_normal);
    if (along.LengthSquared() > s_offsetLimit * s_offsetLimit) {
        m_player->field_0x24 += along.Normalized() * 25.0f;
    }

    m_player->UpdatePosition();
    m_player->m_status.Reset(PlayerStatus::OnGround);
    fn_8009728C(m_player, 0);

    if (m_player->m_status.Test(PlayerStatus::ParallelMove)) {
        field_0x28 = 15.0f;
        fn_80093BA0(m_player, fn_80093FC0(m_player), field_0x28 * dt);
    } else {
        float speedSquared = m_player->field_0x18.LengthSquared();
        if (speedSquared <= 22500.0f) {
            field_0x28 = 4.0f;
        } else if (speedSquared > 90000.0f) {
            field_0x28 = 2.0f;
        } else {
            float speed = std::sqrt(speedSquared);
            field_0x28 = 2.0f * ((speed - 300.0f) / -150.0f) + 2.0f;
        }

        if (m_player->m_status.Test(PlayerStatus::HasInput)) {
            fn_80093AF8(m_player, field_0x28 * dt);
        }
    }
}

void Super::UpdateAccel() {
    float factor = m_player->field_0x18.Length() / s_fullSpeed;
    factor = Min(factor, 1.0f);
    m_accel = 150.0f * factor + 250.0f;
}

Behavior *Super::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Super(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). The parameter is the one that
 * Player::Shadow::ShadowBehavior's constructor passes to each record's second function when it is
 * not null; the void result is inferred (that caller ignores it). */
extern "C" void fn_802EB014(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_80507B50 = {Player::Behavior::Super::Create,
                                                                   fn_802EB014, 0};
