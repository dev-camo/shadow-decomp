/* Player::Controller (class name from RTTI) and its state. The file name is inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerController.h"
#include "Game/PlayerActingInput.h"
#include "Game/CharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerControlCommands.h"
#include "Game/PlayerInput.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/PlayerPath.h"
#include "Game/WeaponBase.h"
#include "layout_check.h"

namespace Player {

/* The state of a Player::Controller task (class name inferred: no RTTI names it; the task owns it
 * through a scoped pointer and passes most of its functions on to it). Update's name is inferred
 * (the task's Update calls it); the other method names are placeholders and the member names are
 * inferred. */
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
     * Controller::GetPathHandle calls the scoped pointer's operator-> out of line (USA (GUPE8P)
     * 0x8009EB60; its copy is at 0x8009EB78) and adds 0x10 to the result, which this compiler does
     * here when the operator supplies the object of an expanded inline call; `return
     * &m_impl->m_path` expands the operator in place (measured). Revisit when the original accessor
     * is identified. */
    Path *GetPath() {
        return &m_path;
    }

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* The current control: ChangeControl replaces it, and Update calls its Update. */
    /* 0x08 */ boost::shared_ptr<Control::ControlBase> m_control;
    /* 0x10 */ Path m_path;
    /* 0x18 */ boost::shared_ptr<Control::Factory> m_factory;
};
CHECK_SIZEOF(ControllerImpl, 0x20);

ControllerImpl::ControllerImpl(const boost::shared_ptr<PlayerBase> &player) : m_player(player) {}

ControllerImpl::~ControllerImpl() {}

/* Updates the player's input with dt, and passes the float that the player's pointer at 0x60 refers
 * to to UpdateTimers; then calls UpdateDamage and UpdateDeath. When SearchPath returns true, sends
 * the player a SetLoopPathCommand with the handle when fn_800ABB48 returns 1 for it, or a
 * GrindCommand with the handle when it returns 2 or 3. Sends a CancelUseWeaponCommand when the
 * ability UseWeapon is clear, the status bit UseWeapon is set and HasShootingWeapon returns true
 * (each command with 2; a command is null when its allocation fails). Finally calls the current
 * control's Update, if there is one, with the same float as UpdateTimers, through a copy of the
 * shared pointer. */
void ControllerImpl::Update(float dt) {
    float delta = *m_player->field_0x60;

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

    if (m_control.get() != 0) {
        boost::shared_ptr<Control::ControlBase> control = m_control;
        control->Update(delta);
    }
}

void ControllerImpl::SetFactory(const boost::shared_ptr<Control::Factory> &factory) {
    m_factory = factory;
}

/* Makes the control that the factory returns for the id of args the current one. A current control,
 * if there is one, is first given that id through its Finalize and released; the new control, if
 * there is one, is then given the id of the control it replaces (0 when there was none) and args
 * through its Initialize. Always returns true. */
bool ControllerImpl::ChangeControl(const Control::InitializeArgs &args) {
    Control::Type::Id previousId = Control::Type::UserInput;
    boost::shared_ptr<Control::ControlBase> control = m_factory->Create(args.m_id);

    if (m_control.get() != 0) {
        previousId = m_control->m_id;
        m_control->Finalize(args.m_id);
        m_control.reset();
    }

    m_control = control;
    if (m_control.get() != 0) {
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

/* While the status bit IgnoreSearchPathUntilLeft is set, clears that bit when fn_800ABBD8 returns 0
 * for the handle and the player, and returns false. Otherwise, when IgnoreSearchPath is set, passes
 * the handle to fn_8007684C and returns false; when it is clear, returns whether fn_800ABBD8
 * returns 1, 2, 3 or 4. */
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

    if (weapon != 0) {
        switch (weapon->UnkSlot6()) {
        case Weapon::Type::Gun:
        case Weapon::Type::Cannon:
        case Weapon::Type::Lockon:
        case Weapon::Type::Vacuum:
        case Weapon::Type::Laser:
            return true;
        }
    }

    return false;
}

/* Counts down by delta each of the player's times at 0x8C, 0x94, 0x98 and 0x9C that is greater than
 * 0.0f, stopping at 0 (the first two are set to 0 when they fall below it, the last two when they
 * reach it or fall below it), with one exception: the time at 0x98 is not counted down while the
 * player touches a character info with 0x34 in its word at 0x50 (see
 * PlayerCharaColli::GetTouchedCharInfo). When the time at 0x8C is not greater than 0.0f and the
 * status bit IgnoreInputForTime is set, clears that bit and calls PlayerBase::EndIgnoreInput;
 * likewise for 0x94 with IgnoreAccelForTime and PlayerBase::EndIgnoreAccel. The touch flag NoInput
 * sets IgnoreInputInArea and calls PlayerBase::StartIgnoreInput when that bit is clear; without it
 * a set IgnoreInputInArea is cleared and PlayerBase::EndIgnoreInput called. When fn_800B7B58
 * returns true or OnGround is set, a set IgnoreInputUntilFall is cleared with a call of
 * PlayerBase::EndIgnoreInput and a set IgnoreAccelUntilFall with a call of
 * PlayerBase::EndIgnoreAccel. */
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

    if (fn_800B7B58(m_player) || m_player->m_status.Test(PlayerStatus::OnGround)) {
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
        int type = 0;
        boost::shared_ptr<CharInfo> info = m_player->m_charaColli->GetTouchedCharInfo().lock();
        if (info.get() != 0) {
            type = info->field_0x50;
        }

        if (type != 0x34 && m_player->m_pickupWaitTime > 0.0f) {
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

/* When the touch flag Damage is set, resets it and sends the player a DamageCommand with 10.0f and
 * 4 (null when its allocation fails). */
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

/* When the touch flag Dead is set, resets it and clears the status bit FallDead; when the touch
 * flag FallDead is set, resets it and sets the status bit. When either was set, sends the player a
 * DeadCommand with 4 (null when its allocation fails). */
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
    for (Task *task = m_child; task != 0; task = task->m_next) {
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
