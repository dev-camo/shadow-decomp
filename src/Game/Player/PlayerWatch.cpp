/* PlayerWatch.cpp (file name from the type names of its two classes,
 * "@unnamed@PlayerWatch_cpp@::WaitTask" and "@unnamed@PlayerWatch_cpp@::Watch"). Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerWatch.h"
#include "Game/Common/CharInfo.h"
#include "Game/System/InitManager.h"
#include "Game/Player/PlayerManager.h"
#include "layout_check.h"

namespace {

/* Its constructor asks the table of InitManager for a record, passing "Player" as the name
 * argument, and ignores the result (the request fails when the table is full); its destructor
 * requests the record's removal, which does nothing when no record was taken. It marks itself
 * finished once the player no longer exists or has both status bits Loaded1 and Loaded2 set. */
class WaitTask : public Task {
  public:
    WaitTask(Task *parent, const boost::weak_ptr<Player::PlayerBase> &player);
    virtual ~WaitTask();
    virtual void Update(float dt);

    /* 0x28 */ boost::weak_ptr<Player::PlayerBase> m_player; /* name inferred */
};
CHECK_SIZEOF(WaitTask, 0x30);

/* Holds the player and, when destroyed, takes it out of the list of PlayerManager. It does not
 * override Task's Update. */
class Watch : public Task {
  public:
    Watch(Task *parent, const boost::shared_ptr<Player::Player> &player);
    virtual ~Watch();

    /* 0x28 */ boost::shared_ptr<Player::Player> m_player; /* name inferred */
};
CHECK_SIZEOF(Watch, 0x30);

Watch::Watch(Task *parent, const boost::shared_ptr<Player::Player> &player)
    : Task(parent), m_player(player) {
    m_name = "Player::Watch";
}

Watch::~Watch() {
    if (m_player) {
        PlayerManager::Instance()->Unregister(m_player);
    }
}

WaitTask::WaitTask(Task *parent, const boost::weak_ptr<Player::PlayerBase> &player)
    : Task(parent), m_player(player) {
    m_name = "Wait";
    InitManagerSingleton::Instance()->Register(this, InitManager::KIND_0, "Player");
}

WaitTask::~WaitTask() {
    InitManagerSingleton::Instance()->Unregister(this);
}

void WaitTask::Update(float) {
    boost::shared_ptr<Player::PlayerBase> player = m_player.lock();
    if (!player) {
        Finish();
        return;
    }
    if (player->m_status.Test(Player::PlayerStatus::Loaded1) &&
        player->m_status.Test(Player::PlayerStatus::Loaded2)) {
        Finish();
    }
}

} // namespace

Task *CreatePlayerWatch(Task *parent, const boost::shared_ptr<Player::Player> &player) {
    return new Watch(parent, player);
}

Task *CreatePlayerWaitTask(Task *parent, const boost::weak_ptr<Player::PlayerBase> &player) {
    return new WaitTask(parent, player);
}
