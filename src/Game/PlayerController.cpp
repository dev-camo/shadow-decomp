/* Player::Controller (class name from RTTI) and its state. The file name is inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerController.h"
#include "Game/PlayerActingInput.h"
#include "Game/CharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerControlCommands.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/UnkHandle_800ABCE8.h"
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
    void fn_8009F574(const boost::shared_ptr<Control::Factory> &factory);
    bool fn_8009F398(const Control::InitializeArgs &args);
    bool fn_8009F29C();
    bool fn_8009F234();
    void fn_8009EF64(float delta);
    void fn_8009EED0();
    void fn_8009EDB0();

    /* Returns m_handle (name inferred).
     * Matching workaround: this inline member stands for an unknown original accessor.
     * Controller::fn_8009EB50 calls the scoped pointer's operator-> out of line (USA (GUPE8P)
     * 0x8009EB60; its copy is at 0x8009EB78) and adds 0x10 to the result, which this compiler
     * does here when the operator supplies the object of an expanded inline call;
     * `return &m_impl->m_handle` expands the operator in place (measured). Revisit when the
     * original accessor is identified. */
    UnkHandle_800ABCE8 *GetHandle() {
        return &m_handle;
    }

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* The current control: fn_8009F398 replaces it, and Update calls its Update. */
    /* 0x08 */ boost::shared_ptr<Control::ControlBase> m_control;
    /* 0x10 */ UnkHandle_800ABCE8 m_handle;
    /* 0x18 */ boost::shared_ptr<Control::Factory> m_factory;
};
CHECK_SIZEOF(ControllerImpl, 0x20);

ControllerImpl::ControllerImpl(const boost::shared_ptr<PlayerBase> &player) : m_player(player) {}

ControllerImpl::~ControllerImpl() {}

/* Passes dt to fn_800A85B0 for the player's input, and the float that the player's pointer at 0x60
 * refers to to fn_8009EF64; then calls fn_8009EED0 and fn_8009EDB0.
 * When fn_8009F29C returns true, sends the player a SetLoopPathCommand with the
 * handle when fn_800ABB48 returns 1 for it, or a GrindCommand with the handle when it returns 2
 * or 3. Sends a CancelUseWeaponCommand when bit 7 of the player's flags at 0xA0 is clear, bit 0x19
 * of its bit set at 0xA8 is set and fn_8009F234 returns true (each command with 2; a command is
 * null when its allocation fails). Finally calls the current control's Update, if there is one,
 * with the same float as fn_8009EF64, through a copy of the shared pointer. */
void ControllerImpl::Update(float dt) {
    float delta = *m_player->field_0x60;

    m_player->GetInput()->fn_800A85B0(dt);
    fn_8009EF64(delta);
    fn_8009EED0();
    fn_8009EDB0();

    if (fn_8009F29C()) {
        switch (fn_800ABB48(&m_handle)) {
        case 1:
            m_player->ReceiveCommand(new SetLoopPathCommand(m_handle, 2));
            break;
        case 2:
        case 3:
            m_player->ReceiveCommand(new GrindCommand(m_handle, 2));
            break;
        }
    }

    if (!m_player->field_0xA0.Test(7) && m_player->field_0xA8.Test(0x19) && fn_8009F234()) {
        m_player->ReceiveCommand(new CancelUseWeaponCommand(2));
    }

    if (m_control.get() != 0) {
        boost::shared_ptr<Control::ControlBase> control = m_control;
        control->Update(delta);
    }
}

void ControllerImpl::fn_8009F574(const boost::shared_ptr<Control::Factory> &factory) {
    m_factory = factory;
}

/* Makes the control that the factory returns for the id of args the current one. A current
 * control, if there is one, is first given that id through its fn_8009E17C and released; the new
 * control, if there is one, is then given the id of the control it replaces (0 when there was
 * none) and args through its fn_8009E1A4. Always returns true. */
bool ControllerImpl::fn_8009F398(const Control::InitializeArgs &args) {
    int previousId = 0;
    boost::shared_ptr<Control::ControlBase> control = m_factory->fn_800AECC8(args.m_id);

    if (m_control.get() != 0) {
        previousId = m_control->m_id;
        m_control->fn_8009E17C(args.m_id);
        m_control.reset();
    }

    m_control = control;
    if (m_control.get() != 0) {
        m_control->fn_8009E1A4(previousId, args);
    }

    return true;
}

/* Matching workaround: stands in for a function that the linker removed. The copy constructor of
 * the control's shared pointer (USA (GUPE8P) 0x8009F358) stands ahead of fn_8009F398, which calls
 * it, and behind fn_8009F29C, which does not. The compiler puts an inline function's copy behind
 * the first function that calls it, and it generates a file's last function first, so there was a
 * function here that called the copy constructor. It did not call the pointer's destructor, whose
 * copy (0x8009F524) stands behind fn_8009F398, so it probably returned a shared pointer to a
 * control by value. The class has only one, so that is what this returns. Revisit if a build that
 * keeps the function turns up. */
boost::shared_ptr<Control::ControlBase> UnkDeadStripped_8009F358(ControllerImpl *impl) {
    return impl->m_control;
}

/* While bit 0x32 of the player's bit set at 0xA8 is set, clears that bit when fn_800ABBD8 returns
 * 0 for the handle and the player, and returns false. Otherwise, when bit 0x31 is set, passes the
 * handle to fn_8007684C and returns false; when it is clear, returns whether fn_800ABBD8 returns
 * 1, 2, 3 or 4. */
bool ControllerImpl::fn_8009F29C() {
    if (m_player->field_0xA8.Test(0x32)) {
        if (fn_800ABBD8(&m_handle, m_player) == 0) {
            m_player->field_0xA8.Reset(0x32);
        }
        return false;
    }

    if (m_player->field_0xA8.Test(0x31)) {
        fn_8007684C(&m_handle);
    } else {
        switch (fn_800ABBD8(&m_handle, m_player)) {
        case 1:
        case 2:
        case 3:
        case 4:
            return true;
        }
    }

    return false;
}

bool ControllerImpl::fn_8009F234() {
    WeaponBase *weapon = m_player->field_0x238;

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

/* Counts down by delta each of the player's times at 0x8C, 0x94, 0x98 and 0x9C that is greater
 * than 0.0f, stopping at 0 (the first two are set to 0 when they fall below it, the last two when
 * they reach it or fall below it), with one exception: the time at 0x98 is not counted down while
 * the character info that fn_80095A10 gives for the player's object at 0x248 has 0x34 in its word
 * at 0x50. When the time at 0x8C is not greater than 0.0f and bit 0x2B of the player's bit set at
 * 0xA8 is set, clears that bit and calls fn_800791BC; likewise for 0x94 with bit 0x2F and
 * fn_80079074. Bit 9 of the player's flags at 0xA4 sets bit 0x2C and calls fn_8007922C when that
 * bit is clear; without it a set bit 0x2C is cleared and fn_800791BC called. When fn_800B7B58
 * returns true or bit 2 is set, a set bit 0x2D is cleared with a call of fn_800791BC and a set bit
 * 0x30 with a call of fn_80079074. */
void ControllerImpl::fn_8009EF64(float delta) {
    if (m_player->field_0x8C > 0.0f) {
        m_player->field_0x8C -= delta;
        if (m_player->field_0x8C < 0.0f) {
            m_player->field_0x8C = 0.0f;
        }
    } else if (m_player->field_0xA8.Test(0x2B)) {
        m_player->field_0xA8.Reset(0x2B);
        m_player->fn_800791BC();
    }

    if (m_player->field_0xA4.Test(9)) {
        if (!m_player->field_0xA8.Test(0x2C)) {
            m_player->field_0xA8.Set(0x2C);
            m_player->fn_8007922C();
        }
    } else if (m_player->field_0xA8.Test(0x2C)) {
        m_player->field_0xA8.Reset(0x2C);
        m_player->fn_800791BC();
    }

    if (m_player->field_0x94 > 0.0f) {
        m_player->field_0x94 -= delta;
        if (m_player->field_0x94 < 0.0f) {
            m_player->field_0x94 = 0.0f;
        }
    } else if (m_player->field_0xA8.Test(0x2F)) {
        m_player->field_0xA8.Reset(0x2F);
        m_player->fn_80079074();
    }

    if (fn_800B7B58(m_player) || m_player->field_0xA8.Test(2)) {
        if (m_player->field_0xA8.Test(0x2D)) {
            m_player->field_0xA8.Reset(0x2D);
            m_player->fn_800791BC();
        }
        if (m_player->field_0xA8.Test(0x30)) {
            m_player->field_0xA8.Reset(0x30);
            m_player->fn_80079074();
        }
    }

    {
        int type = 0;
        boost::shared_ptr<CharInfo> info = fn_80095A10(m_player->field_0x248).lock();
        if (info.get() != 0) {
            type = info->field_0x50;
        }

        if (type != 0x34 && m_player->field_0x98 > 0.0f) {
            m_player->field_0x98 -= delta;
            if (m_player->field_0x98 <= 0.0f) {
                m_player->field_0x98 = 0.0f;
            }
        }
    }

    if (m_player->field_0x9C > 0.0f) {
        m_player->field_0x9C -= delta;
        if (m_player->field_0x9C <= 0.0f) {
            m_player->field_0x9C = 0.0f;
        }
    }
}

/* When bit 1 of the player's flags at 0xA4 is set, resets it and sends the player a
 * DamageCommand with 10.0f and 4 (null when its allocation fails). */
void ControllerImpl::fn_8009EED0() {
    bool damaged = false;

    if (m_player->field_0xA4.Test(1)) {
        m_player->field_0xA4.Reset(1);
        damaged = true;
    }

    if (damaged) {
        m_player->ReceiveCommand(new DamageCommand(10.0f, 4));
    }
}

/* When bit 2 of the player's flags at 0xA4 is set, resets it and clears bit 0x13 of the player's
 * bit set at 0xA8; when bit 3 is set, resets it and sets bit 0x13. When either was set, sends the
 * player a DeadCommand with 4 (null when its allocation fails). */
void ControllerImpl::fn_8009EDB0() {
    bool changed = false;

    if (m_player->field_0xA4.Test(2)) {
        m_player->field_0xA4.Reset(2);
        m_player->field_0xA8.Reset(0x13);
        changed = true;
    }

    if (m_player->field_0xA4.Test(3)) {
        m_player->field_0xA4.Reset(3);
        m_player->field_0xA8.Set(0x13);
        changed = true;
    }

    if (changed) {
        m_player->ReceiveCommand(new DeadCommand(4));
    }
}

Controller::Controller(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), m_impl(new ControllerImpl(player)) {
    m_name = "Controller";
    m_impl->m_player->field_0x224 = this;
}

Controller::~Controller() {
    m_impl->m_player->field_0x224 = 0;
}

void Controller::Update(float dt) {
    m_impl->Update(dt);
}

void Controller::fn_8009EBEC() {
    for (Task *task = m_child; task != 0; task = task->m_next) {
        fn_80077360(task);
    }
}

void Controller::fn_8009EBC8(const boost::shared_ptr<Control::Factory> &factory) {
    m_impl->fn_8009F574(factory);
}

bool Controller::fn_8009EBA4(const Control::InitializeArgs &args) {
    return m_impl->fn_8009F398(args);
}

bool Controller::fn_8009EB80() {
    return m_impl->fn_8009F234();
}

UnkHandle_800ABCE8 *Controller::fn_8009EB50() {
    return m_impl->GetHandle();
}

} // namespace Player
