/* Magnet barrier effect task (USA (GUPE8P) 0x8034064C..0x80340B58; file name and anonymous
 * MagnetEffect class name from RTTI at 0x80510DD0). */
#include "Game/PlayerBarrierMagnetEffect.h"
#include "Game/CharInfo.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCommands.h"
#include "Game/Target.h"
#include "Game/TargetManageTask.h"
#include "Game/Task.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the original startup float
 * initializer expression (unknown) that stores 40.0f into s_vacuumRadius in __sinit (same pattern
 * as WeaponVacuumPod.cpp and WeaponSpecialVacuumEgg.cpp). Revisit when the original initializer is
 * identified. */
static float s_vacuumRadius = UnkStartupFloat_800E2570(40.0f).value;

/* MagnetEffect (class name from RTTI): a 0x38-byte Task subclass that searches for the nearest
 * Target with flag 0x100 within s_vacuumRadius of m_player->m_position when m_cooldown <= 0.0f,
 * sends its CharInfo a VacuumCommand if still alive, and resets m_cooldown to 0.0625f whenever a
 * non-expired Target is found (even if its CharInfo has expired). */
class MagnetEffect : public Task {
  public:
    /* Requires player and player->field_0x60 to be non-null whenever Update() runs (both are
     * dereferenced without null checks). */
    MagnetEffect(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
    virtual ~MagnetEffect();

    /* Ignores the Task::Update dt parameter and steps m_cooldown using *m_player->field_0x60.
     * Requires m_player and m_player->field_0x60 to be non-null; when m_cooldown <= 0.0f, also
     * requires fn_80060058() and its CreateSearchList() result to be non-null, requires registered
     * targets to be live when CreateSearchList() builds the list and entries inspected by
     * KeepInRange/KeepFlags/FindNearest to stay live through filtering, and assumes any
     * non-expired Target returned by FindTarget() locks to a non-null pointer. Passes the new
     * VacuumCommand (or null if CharCommand::operator new fails) directly to info->fn_801DC980. */
    virtual void Update(float /*dt*/);

  private:
    /* Searches for the nearest Target with flag 0x100 within s_vacuumRadius of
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
    float dt = *m_player->field_0x60;
    if (m_cooldown > 0.0f) {
        m_cooldown = fn_80070494(m_cooldown - dt, 0.0f);
    }
    if (m_cooldown <= 0.0f) {
        boost::weak_ptr<Target> targetWeak = FindTarget();
        if (!targetWeak.expired()) {
            boost::shared_ptr<Target> target = targetWeak.lock();
            boost::shared_ptr<CharInfo> info = target->m_info.lock();
            if (info.get() != 0) {
                boost::weak_ptr<CharInfo> playerWeak(m_player);
                info->fn_801DC980(new VacuumCommand(target, playerWeak));
            }
            m_cooldown = 0.0625f;
        }
    }
}

boost::weak_ptr<Target> MagnetEffect::FindTarget() const {
    boost::shared_ptr<TargetSearchList> list;
    list.reset(UnkTargetManagerSingleton_80060058::Instance()->CreateSearchList());
    list->KeepInRange(m_player->m_position, s_vacuumRadius);
    list->KeepFlags(0x100);
    return list->FindNearest(m_player->m_position);
}

} // namespace

/* Factory for MagnetEffect (USA (GUPE8P) 0x8034064C). Allocates and attaches a new MagnetEffect
 * task under parent; caller owns the task via the Task tree (returns null on allocation failure).
 * Requires player and player->field_0x60 to be non-null before the task is updated. */
extern "C" Task *fn_8034064C(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player) {
    return new MagnetEffect(parent, player);
}
