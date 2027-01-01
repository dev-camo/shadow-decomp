/* PlayerOption.cpp (the file name is not known: it follows the names of the file's two
 * classes, Player::ExternalOption and Player::InternalOption). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerOption.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerExecuter.h"
#include "layout_check.h"

namespace Player {

/* A character info that holds a shared pointer to a player (class name from RTTI). Its constructor
 * copies the player's category, name and character. It passes the commands that it is sent on to
 * the player. IsPlayerOrNpc, CanGetItem and IsPlayerOrNpcCharacter are true, IsPlayerCharacter and
 * IsPlayer when the player's category is CATEGORY_PLAYER. */
class InternalOption : public PlayerObject {
  public:
    InternalOption(const boost::shared_ptr<PlayerBase> &player, Id id);
    virtual ~InternalOption();
    virtual void ReceiveCommand(CharCommand *command);
    virtual void ExecuteCommand(CharCommand *command);
    virtual bool IsPlayerOrNpc() {
        return true;
    }
    virtual bool CanGetItem() {
        return true;
    }
    virtual bool IsPlayerOrNpcCharacter() {
        return true;
    }
    virtual bool IsPlayerCharacter() {
        return m_player->GetCategory() == CharInfo::CATEGORY_PLAYER;
    }
    virtual bool IsPlayer() {
        return m_player->GetCategory() == CharInfo::CATEGORY_PLAYER;
    }

    /* 0x68 */ boost::shared_ptr<PlayerBase> m_player; /* name inferred */
};
CHECK_SIZEOF_GC(InternalOption, 0x70);
CHECK_SIZEOF_PS2(InternalOption, 0xA0);

/* A second character info of the same shape (class name from RTTI). It differs from InternalOption
 * in ExecuteCommand, which executes the command on the player where InternalOption passes it on,
 * and in the queries of CharInfo: only CanGetItem is true. */
class ExternalOption : public PlayerObject {
  public:
    ExternalOption(const boost::shared_ptr<PlayerBase> &player, Id id);
    virtual ~ExternalOption();
    virtual void ReceiveCommand(CharCommand *command);
    virtual void ExecuteCommand(CharCommand *command);
    virtual bool IsPlayerOrNpc() {
        return false;
    }
    virtual bool CanGetItem() {
        return true;
    }
    virtual bool IsPlayerOrNpcCharacter() {
        return false;
    }
    virtual bool IsPlayerCharacter() {
        return false;
    }
    virtual bool IsPlayer() {
        return false;
    }

    /* 0x68 */ boost::shared_ptr<PlayerBase> m_player; /* name inferred */
};
CHECK_SIZEOF_GC(ExternalOption, 0x70);
CHECK_SIZEOF_PS2(ExternalOption, 0xA0);

InternalOption::InternalOption(const boost::shared_ptr<PlayerBase> &player, Id id)
    : PlayerObject(id), m_player(player) {
    SetCategory(m_player->GetCategory());
    SetName(m_player->m_name);
    SetCharacter(m_player->GetCharacter());
}

InternalOption::~InternalOption() {}

void InternalOption::ReceiveCommand(CharCommand *command) {
    m_player->ReceiveCommand(command);
}

/* When the player has an executer, a ScoreCommand goes to Executer::OnCommand first, and a command
 * that is marked as received goes no further. */
void InternalOption::ExecuteCommand(CharCommand *command) {
    if (m_player->m_executer) {
        if (command->m_type == CharCommand::TYPE_SCORE) {
            m_player->m_executer->OnCommand(command);
        }
        if (command->m_flags & CharCommand::FLAG_RECEIVED) {
            return;
        }
    }
    m_player->ExecuteCommand(command);
}

ExternalOption::ExternalOption(const boost::shared_ptr<PlayerBase> &player, Id id)
    : PlayerObject(id), m_player(player) {
    SetCategory(m_player->GetCategory());
    SetName(m_player->m_name);
    SetCharacter(m_player->GetCharacter());
}

ExternalOption::~ExternalOption() {}

void ExternalOption::ReceiveCommand(CharCommand *command) {
    m_player->ReceiveCommand(command);
}

/* As InternalOption's, up to the last call. */
void ExternalOption::ExecuteCommand(CharCommand *command) {
    if (m_player->m_executer) {
        if (command->m_type == CharCommand::TYPE_SCORE) {
            m_player->m_executer->OnCommand(command);
        }
        if (command->m_flags & CharCommand::FLAG_RECEIVED) {
            return;
        }
    }
    command->Execute(m_player);
}

PlayerOptions::PlayerOptions(const boost::shared_ptr<PlayerBase> &player) : m_player(player) {
    m_options[OPTION_INTERNAL] =
        boost::shared_ptr<CharInfo>(new InternalOption(m_player, CharInfo::ID_INTERNAL_OPTION));
    m_options[OPTION_EXTERNAL] =
        boost::shared_ptr<CharInfo>(new ExternalOption(m_player, CharInfo::ID_EXTERNAL_OPTION));
}

PlayerOptions::~PlayerOptions() {}

void PlayerOptions::Update() {
    for (int i = 0; i < 2; i++) {
        boost::shared_ptr<CharInfo> option(m_options[i]);
        option->m_position = m_player->m_position;
        option->m_rotation = m_player->m_rotation;
        option->m_velocity = m_player->m_velocity;
        option->m_acceleration = m_player->m_acceleration;
        option->m_rotateOrder = m_player->m_rotateOrder;
        option->SetFrameTime(m_player->GetFrameTime());
    }
}

boost::weak_ptr<CharInfo> PlayerOptions::GetOption(Index index) {
    return m_options[index];
}

void PlayerOptions::SetUserID(int userID) {
    for (int i = 0; i < 2; i++) {
        m_options[i]->SetUserID(userID);
    }
}

} // namespace Player
