/* Scripted/acting player input tasks (original filename from RTTI
 * "@unnamed@PlayerActingInput_cpp@::AccelerateInput"). */
#include "Game/Player/PlayerActingInput.h"

#include "Game/Player/PlayerBase.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace {

/* Task that overrides player input with an AccelerateInputCommand(direction, 4) for up to duration
 * seconds (or until IsPlayerOnGround changes from its state on update step 1). Until it finishes or
 * is destroyed, the player ignores the direction of its own input (IgnoreInputCommand with
 * KIND_ACCELERATION). Class name from RTTI ("@unnamed@PlayerActingInput_cpp@::AccelerateInput");
 * member and method names inferred. */
class AccelerateInput : public Task {
  public:
    AccelerateInput(Task *parent, const boost::weak_ptr<Player::PlayerBase> &player,
                    const Vector3 &direction, float duration);
    virtual ~AccelerateInput();
    virtual void Update(float dt);

    void ReleaseIgnoreInput();

  private:
    /* 0x28 */ boost::weak_ptr<Player::PlayerBase> m_player;
    /* 0x30 */ Vector3 m_direction;
    /* 0x3C */ float m_timer;
    /* 0x40 */ int m_step;
    /* 0x44 */ u32 field_0x44;
    /* 0x48 */ BitSet32 m_stateFlags;
};
CHECK_SIZEOF(AccelerateInput, 0x50);

AccelerateInput::AccelerateInput(Task *parent, const boost::weak_ptr<Player::PlayerBase> &player,
                                 const Vector3 &direction, float duration)
    : Task(parent), m_player(player), m_direction(direction), m_timer(duration), m_stateFlags() {
    m_name = "AccelerateInput";
    boost::shared_ptr<Player::PlayerBase> p = m_player.lock();
    if (p) {
        p->ReceiveCommand(new Player::IgnoreInputCommand(
            Player::IgnoreInputCommand::MODE_START, Player::IgnoreInputCommand::KIND_ACCELERATION));
        m_stateFlags.Set(1);
    } else {
        Finish();
    }
    m_step = 0;
}

AccelerateInput::~AccelerateInput() {
    ReleaseIgnoreInput();
}

void AccelerateInput::Update(float dt) {
    bool finished = false;
    if (m_player.expired()) {
        Finish();
        return;
    }

    boost::shared_ptr<Player::PlayerBase> player = m_player.lock();
    player->ReceiveCommand(new AccelerateInputCommand(m_direction, 4));

    switch (m_step) {
    case 0:
        m_step++;
        break;
    case 1:
        if (IsPlayerOnGround(player)) {
            m_stateFlags.Set(0);
        }
        m_step++;
        /* fallthrough */
    default:
        if (m_stateFlags.Test(0)) {
            if (!IsPlayerOnGround(player)) {
                finished = true;
            }
        } else {
            if (IsPlayerOnGround(player)) {
                finished = true;
            }
        }
        break;
    }

    m_timer -= player->GetFrameTime()->time;
    if (m_timer <= 0.0f) {
        finished = true;
    }
    if (finished) {
        ReleaseIgnoreInput();
        Finish();
    }
}

void AccelerateInput::ReleaseIgnoreInput() {
    if (m_stateFlags.Test(1)) {
        boost::shared_ptr<Player::PlayerBase> player = m_player.lock();
        if (player) {
            player->ReceiveCommand(
                new Player::IgnoreInputCommand(Player::IgnoreInputCommand::MODE_END,
                                               Player::IgnoreInputCommand::KIND_ACCELERATION));
            m_stateFlags.Reset(1);
        }
    }
}

} // namespace

namespace Player {

Task *CreateAccelerateInput(Task *parent, const boost::weak_ptr<PlayerBase> &player,
                            const Vector3 &direction, float duration) {
    return new AccelerateInput(parent, player, direction, duration);
}

void CancelAccelerateInput(Task *task) {
    if (AccelerateInput *input = dynamic_cast<AccelerateInput *>(task)) {
        input->Finish();
    }
}

} // namespace Player
