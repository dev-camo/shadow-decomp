/* Magnet barrier effect task (USA (GUPE8P) 0x8034064C..0x80340B58; file name and anonymous
 * MagnetEffect class name from RTTI at 0x80510DD0). */
#include "Game/Player/PlayerBarrierMagnetEffect.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Common/Target.h"
#include "Game/Common/TargetManageTask.h"
#include "Game/System/Task.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

/* The search radius for Targets (name inferred). */
static const float s_vacuumRadius = MetersToUnits(4.0f);

/* MagnetEffect (class name from RTTI): a 0x38-byte Task subclass that searches for the nearest
 * Target with Status::Magnet within s_vacuumRadius of m_player->m_position when m_cooldown <= 0.0f,
 * sends its CharInfo a VacuumCommand if still alive, and resets m_cooldown to 0.0625f whenever a
 * non-expired Target is found (even if its CharInfo has expired). */
class MagnetEffect : public Task {
  public:
    /* Requires player and player->m_frameTime to be non-null whenever Update() runs (both are
     * dereferenced without null checks). */
    MagnetEffect(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
    virtual ~MagnetEffect();

    /* Ignores the Task::Update dt parameter and steps m_cooldown by the time of the player's
     * m_frameTime. Requires m_player and m_player->m_frameTime to be non-null; when m_cooldown <=
     * 0.0f, also requires TargetManager::Instance() and its CreateSearchList() result to be
     * non-null, requires registered targets to be live when CreateSearchList() builds the list and
     * entries inspected by KeepInRange/KeepFlags/FindNearest to stay live through filtering, and
     * assumes any non-expired Target returned by FindTarget() locks to a non-null pointer. Passes
     * the new VacuumCommand (or null if CharCommand::operator new fails) directly to
     * info->ReceiveCommand. */
    virtual void Update(float /*dt*/);

  private:
    /* Searches for the nearest Target with Status::Magnet within s_vacuumRadius of
     * m_player->m_position (method name inferred). Registered targets must be live when
     * CreateSearchList() builds the list, and entries inspected by KeepInRange/KeepFlags/
     * FindNearest must remain live through filtering. */
    boost::weak_ptr<Target> FindTarget() const;

    /* 0x28 */ boost::shared_ptr<Player::PlayerBase> m_player;
    /* 0x30 */ float m_cooldown;
};
CHECK_SIZEOF(MagnetEffect, 0x38);

MagnetEffect::MagnetEffect(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player)
    : Task(parent), m_player(player) {
    m_name = "MagnetEffect";
    m_cooldown = 0.0f;
}

MagnetEffect::~MagnetEffect() {}

void MagnetEffect::Update(float /*dt*/) {
    float dt = m_player->GetFrameTime()->time;
    if (m_cooldown > 0.0f) {
        m_cooldown = Max(m_cooldown - dt, 0.0f);
    }
    if (m_cooldown <= 0.0f) {
        boost::weak_ptr<Target> targetWeak = FindTarget();
        if (!targetWeak.expired()) {
            boost::shared_ptr<Target> target = targetWeak.lock();
            boost::shared_ptr<CharInfo> info = target->GetInfo().lock();
            if (info) {
                boost::weak_ptr<CharInfo> playerWeak(m_player);
                info->ReceiveCommand(new VacuumCommand(target, playerWeak));
            }
            m_cooldown = 0.0625f;
        }
    }
}

boost::weak_ptr<Target> MagnetEffect::FindTarget() const {
    boost::shared_ptr<TargetSearchList> list;
    list.reset(TargetManager::Instance()->CreateSearchList());
    list->KeepInRange(m_player->m_position, s_vacuumRadius);
    list->KeepFlags(Target::Status::Magnet);
    return list->FindNearest(m_player->m_position);
}

} // namespace

/* Factory for MagnetEffect (name inferred; USA (GUPE8P) 0x8034064C). Allocates and attaches a new
 * MagnetEffect task under parent; caller owns the task via the Task tree (returns null on
 * allocation failure). Requires player and player->m_frameTime to be non-null before the task is
 * updated. */
namespace Player {
Task *CreateBarrierMagnetEffect(Task *parent, const boost::shared_ptr<PlayerBase> &player) {
    return new MagnetEffect(parent, player);
}
} // namespace Player
