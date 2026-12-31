/* Player::Controller (class name from RTTI) and its implementation. The file name is inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Player/PlayerController.h"
#include "Game/Player/PlayerActingInput.h"
#include "Game/Common/CharInfo.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerControl.h"
#include "Game/Player/PlayerInput.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Player/PlayerWeaponBase.h"
#include "Game/Player/PlayerPath.h"
#include "Game/Weapon/WeaponBase.h"
#include "layout_check.h"

namespace Player {

/* The implementation of Player::Controller, which holds it by a scoped pointer. No RTTI names the
 * class; its name is inferred from the game's other classes of this kind (Player::PathImpl, for
 * example), and so are the names of its members and functions. */
class ControllerImpl {
  public:
    ControllerImpl(const boost::shared_ptr<PlayerBase> &player);
    ~ControllerImpl();
    void Update(float dt);
    void SetFactory(const boost::shared_ptr<Control::Factory> &factory);
    bool ChangeControl(const Control::InitializeArgs &args);
    bool SearchPath();
    bool HasShootingWeapon();
    void UpdateTimers(float delta);
    void UpdateDamage();
    void UpdateDeath();

    /* Returns m_path (name inferred).
     * Matching workaround: this inline member stands for an unknown original accessor.
     * Controller::GetPath calls the scoped pointer's operator-> out of line (USA (GUPE8P)
     * 0x8009EB60; its copy is at 0x8009EB78) and adds 0x10 to the result, which this compiler does
     * here when the operator supplies the object of an expanded inline call; `return
     * &m_impl->m_path` expands the operator in place (measured). Revisit when the original accessor
     * is identified. */
    Path *GetPath() {
        return &m_path;
    }

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x08 */ boost::shared_ptr<Control::ControlBase> m_control;
    /* 0x10 */ Path m_path;
    /* 0x18 */ boost::shared_ptr<Control::Factory> m_factory;
};
CHECK_SIZEOF(ControllerImpl, 0x20);

ControllerImpl::ControllerImpl(const boost::shared_ptr<PlayerBase> &player) : m_player(player) {}

ControllerImpl::~ControllerImpl() {}

/* Runs one frame: the player's input, its times, the damage and the death from what it touches, the
 * path that it touches, and the current control.
 *
 * The player gets a SetLoopPathCommand or a GrindCommand with the path when it touches a loop or a
 * rail, and a CancelUseWeaponCommand when it uses a shooting weapon (the status bit UseWeapon)
 * without the ability UseWeapon. The control is held by a second pointer during its Update, because
 * it can change the player's control. */
void ControllerImpl::Update(float dt) {
    float delta = m_player->GetFrameTime()->time;

    m_player->GetInput()->Update(dt);
    UpdateTimers(delta);
    UpdateDamage();
    UpdateDeath();

    if (SearchPath()) {
        switch (m_path.GetKind()) {
        case Path::KIND_LOOP:
            m_player->ReceiveCommand(new SetLoopPathCommand(m_path, 2));
            break;
        case Path::KIND_GRIND:
        case Path::KIND_GRIND_DAMAGE:
            m_player->ReceiveCommand(new GrindCommand(m_path, 2));
            break;
        }
    }

    if (!m_player->m_abilities.Test(PlayerAbility::UseWeapon) &&
        m_player->m_status.Test(PlayerStatus::UseWeapon) && HasShootingWeapon()) {
        m_player->ReceiveCommand(new CancelUseWeaponCommand(2));
    }

    if (m_control) {
        boost::shared_ptr<Control::ControlBase> control = m_control;
        control->Update(delta);
    }
}

void ControllerImpl::SetFactory(const boost::shared_ptr<Control::Factory> &factory) {
    m_factory = factory;
}

/* Makes the new control before it ends the current one. The new one is started when the current one
 * is gone. See ControlBase for what Finalize and Initialize are given. */
bool ControllerImpl::ChangeControl(const Control::InitializeArgs &args) {
    Control::Type::Id previousId = Control::Type::UserInput;
    boost::shared_ptr<Control::ControlBase> control = m_factory->Create(args.m_id);

    if (m_control) {
        previousId = m_control->m_id;
        m_control->Finalize(args.m_id);
        m_control.reset();
    }

    m_control = control;
    if (m_control) {
        m_control->Initialize(previousId, args);
    }

    return true;
}

/* Matching workaround: stands in for a function that the linker removed. The copy constructor of
 * the control's shared pointer (USA (GUPE8P) 0x8009F358) stands ahead of ChangeControl, which calls
 * it, and behind SearchPath, which does not. The compiler puts an inline function's copy behind the
 * first function that calls it, and it generates a file's last function first, so there was a
 * function here that called the copy constructor. It did not call the pointer's destructor, whose
 * copy (0x8009F524) stands behind ChangeControl, so it probably returned a shared pointer to a
 * control by value. The class has only one, so that is what this returns. Revisit if a build that
 * keeps the function turns up. */
boost::shared_ptr<Control::ControlBase> UnkDeadStripped_8009F358(ControllerImpl *impl) {
    return impl->m_control;
}

/* Searches for a path where the player is and returns whether it touches a loop, a rail or a Dark
 * Spin path. The answer is false while the status bit IgnoreSearchPath is set, and while
 * IgnoreSearchPathUntilLeft is, which ends here as soon as no path is near any more. */
bool ControllerImpl::SearchPath() {
    if (m_player->m_status.Test(PlayerStatus::IgnoreSearchPathUntilLeft)) {
        if (m_path.SearchAtPlayer(m_player) == Path::KIND_NONE) {
            m_player->m_status.Reset(PlayerStatus::IgnoreSearchPathUntilLeft);
        }
        return false;
    }

    if (m_player->m_status.Test(PlayerStatus::IgnoreSearchPath)) {
        m_path.Reset();
    } else {
        switch (m_path.SearchAtPlayer(m_player)) {
        case Path::KIND_LOOP:
        case Path::KIND_GRIND:
        case Path::KIND_GRIND_DAMAGE:
        case Path::KIND_DARK_SPIN:
            return true;
        }
    }

    return false;
}

bool ControllerImpl::HasShootingWeapon() {
    WeaponBase *weapon = m_player->m_weapon;

    if (weapon) {
        switch (weapon->GetType()) {
        case Weapon::Type::Gun:
        case Weapon::Type::Lockon:
        case Weapon::Type::Cannon:
        case Weapon::Type::Laser:
        case Weapon::Type::Vacuum:
            return true;
        }
    }

    return false;
}

/* Counts down the player's four times, and starts and ends what depends on them or on what the
 * player touches:
 * - The input is ignored for m_ignoreInputTime (the status bit IgnoreInputForTime), while the
 *   player touches an area without input (the touch flag NoInput, the status bit
 *   IgnoreInputInArea), and until it falls or stands on the ground (IgnoreInputUntilFall).
 * - The acceleration is ignored for m_ignoreAccelTime (IgnoreAccelForTime) and until the player
 *   falls or stands on the ground (IgnoreAccelUntilFall).
 * - m_pickupWaitTime stands still while the player touches a weapon that lies on the ground (id
 *   0x34). m_hangWaitTime always runs.
 *
 * PlayerBase's StartIgnoreInput and its sister functions count the reasons. */
void ControllerImpl::UpdateTimers(float delta) {
    if (m_player->m_ignoreInputTime > 0.0f) {
        m_player->m_ignoreInputTime -= delta;
        if (m_player->m_ignoreInputTime < 0.0f) {
            m_player->m_ignoreInputTime = 0.0f;
        }
    } else if (m_player->m_status.Test(PlayerStatus::IgnoreInputForTime)) {
        m_player->m_status.Reset(PlayerStatus::IgnoreInputForTime);
        m_player->EndIgnoreInput();
    }

    if (m_player->m_touchFlags.Test(PlayerTouch::NoInput)) {
        if (!m_player->m_status.Test(PlayerStatus::IgnoreInputInArea)) {
            m_player->m_status.Set(PlayerStatus::IgnoreInputInArea);
            m_player->StartIgnoreInput();
        }
    } else if (m_player->m_status.Test(PlayerStatus::IgnoreInputInArea)) {
        m_player->m_status.Reset(PlayerStatus::IgnoreInputInArea);
        m_player->EndIgnoreInput();
    }

    if (m_player->m_ignoreAccelTime > 0.0f) {
        m_player->m_ignoreAccelTime -= delta;
        if (m_player->m_ignoreAccelTime < 0.0f) {
            m_player->m_ignoreAccelTime = 0.0f;
        }
    } else if (m_player->m_status.Test(PlayerStatus::IgnoreAccelForTime)) {
        m_player->m_status.Reset(PlayerStatus::IgnoreAccelForTime);
        m_player->EndIgnoreAccel();
    }

    if (IsPlayerFalling(m_player) || m_player->m_status.Test(PlayerStatus::OnGround)) {
        if (m_player->m_status.Test(PlayerStatus::IgnoreInputUntilFall)) {
            m_player->m_status.Reset(PlayerStatus::IgnoreInputUntilFall);
            m_player->EndIgnoreInput();
        }
        if (m_player->m_status.Test(PlayerStatus::IgnoreAccelUntilFall)) {
            m_player->m_status.Reset(PlayerStatus::IgnoreAccelUntilFall);
            m_player->EndIgnoreAccel();
        }
    }

    {
        CharInfo::Id touchedId = CharInfo::ID_NONE;
        boost::shared_ptr<CharInfo> info = m_player->m_charaColli->GetTouchedCharInfo().lock();
        if (info) {
            touchedId = info->GetId();
        }

        if (touchedId != CharInfo::ID_WEAPON && m_player->m_pickupWaitTime > 0.0f) {
            m_player->m_pickupWaitTime -= delta;
            if (m_player->m_pickupWaitTime <= 0.0f) {
                m_player->m_pickupWaitTime = 0.0f;
            }
        }
    }

    if (m_player->m_hangWaitTime > 0.0f) {
        m_player->m_hangWaitTime -= delta;
        if (m_player->m_hangWaitTime <= 0.0f) {
            m_player->m_hangWaitTime = 0.0f;
        }
    }
}

/* Sends the player a DamageCommand when it has touched something that hurts it (the touch flag
 * Damage). */
void ControllerImpl::UpdateDamage() {
    bool damaged = false;

    if (m_player->m_touchFlags.Test(PlayerTouch::Damage)) {
        m_player->m_touchFlags.Reset(PlayerTouch::Damage);
        damaged = true;
    }

    if (damaged) {
        m_player->ReceiveCommand(new DamageCommand(10.0f, 4));
    }
}

/* Sends the player a DeadCommand when it has touched something that kills it (the touch flags Dead
 * and FallDead). The status bit FallDead tells which of the two it was; it is set when both
 * were. */
void ControllerImpl::UpdateDeath() {
    bool changed = false;

    if (m_player->m_touchFlags.Test(PlayerTouch::Dead)) {
        m_player->m_touchFlags.Reset(PlayerTouch::Dead);
        m_player->m_status.Reset(PlayerStatus::FallDead);
        changed = true;
    }

    if (m_player->m_touchFlags.Test(PlayerTouch::FallDead)) {
        m_player->m_touchFlags.Reset(PlayerTouch::FallDead);
        m_player->m_status.Set(PlayerStatus::FallDead);
        changed = true;
    }

    if (changed) {
        m_player->ReceiveCommand(new DeadCommand(4));
    }
}

Controller::Controller(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), m_impl(new ControllerImpl(player)) {
    m_name = "Controller";
    m_impl->m_player->m_controller = this;
}

Controller::~Controller() {
    m_impl->m_player->m_controller = 0;
}

void Controller::Update(float dt) {
    m_impl->Update(dt);
}

void Controller::CancelActing() {
    for (Task *task = m_child; task; task = task->m_next) {
        CancelAccelerateInput(task);
    }
}

void Controller::SetFactory(const boost::shared_ptr<Control::Factory> &factory) {
    m_impl->SetFactory(factory);
}

bool Controller::ChangeControl(const Control::InitializeArgs &args) {
    return m_impl->ChangeControl(args);
}

bool Controller::HasShootingWeapon() {
    return m_impl->HasShootingWeapon();
}

Path *Controller::GetPath() {
    return m_impl->GetPath();
}

} // namespace Player
