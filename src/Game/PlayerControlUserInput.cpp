#include "Game/PlayerControlUserInput.h"

#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerControlCommands.h"
#include "Game/PlayerController.h"
#include "Game/PlayerTargetBase.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/SoundBase.h"
#include "Game/TVehicleBase.h"
#include "Game/Target.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkHandle_800ABCE8.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/VehicleArrow.h"
#include "Game/VehicleCharaColliMove.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_800979E8.h"
#include "Game/fn_801F42C8.h"
#include "Game/fn_802285A0.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Line;

namespace {

inline Fn8040Vector3 ScaleVec(const Fn8040Vector3 &v, float s) {
    return fn_8040CDA8(&v, s);
}

inline Fn8040Vector3 SubVec(const Fn8040Vector3 &a, const Fn8040Vector3 &b) {
    return fn_8040CD74(&a, &b);
}

inline Fn8040Vector3 AddVec(const Fn8040Vector3 &a, const Fn8040Vector3 &b) {
    return fn_8040CDD0(&a, &b);
}

/* LightDash target search range (50.0f; name inferred).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer that
 * places this float in .sbss and initializes it in __sinit_PlayerControlUserInput_cpp (USA
 * (GUPE8P) 0x800A25D4 / 0x805EE560). Revisit when the original initializer is identified. */
static const float s_lightDashDistance = UnkStartupFloat_800E2570(50.0f).value;

} // namespace

namespace Player {
namespace Control {

const char *UserInput::s_name = "UserInput";

UserInput::UserInput(const boost::shared_ptr<PlayerBase> &player)
    : ControlBase(player, s_name, 0) {}

UserInput::~UserInput() {}

void UserInput::fn_8009E1A4(int previousId, const InitializeArgs &args) {
    (void)previousId;
    (void)args;
    m_indicator = fn_8033A9B8();
}

void UserInput::fn_8009E17C(int nextId) {
    (void)nextId;
}

void UserInput::Update(float dt) {
    (void)dt;
    if (m_player->field_0x5C == 2) {
        if (fn_801F42C8(m_player->field_0x260, m_player->m_position)) {
            return;
        }
        if (!fn_800A191C()) {
            return;
        }
    }

    UnkObject_80079F8C *input = fn_8006F8D0(m_player.get());
    if (m_indicator) {
        m_indicator->SetVisible(false);
    }

    if (lbl_8057D6A0.field_0xA8.field_0x20 != 0 ||
        fn_8006CD78(m_player->field_0xA8.field_0x0, 0x2A)) {
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x19)) {
            m_player->fn_801DC980(new EndUseWeaponCommand(2));
        }
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x10) && m_player->field_0xA0.Test(8)) {
            m_player->fn_801DC980(new ControlVehicleCommand(7, 2));
        }
        fn_8009FA44();
        return;
    }

    if (fn_800A18B0(input)) {
        if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x3C)) {
            m_player->fn_801DC980(new StartParallelMoveCommand(1));
        }
    } else if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x3C)) {
        m_player->fn_801DC980(new EndParallelMoveCommand(1));
    }

    if (lbl_8057D6A0.field_0xCC.field_0x59 == 0) {
        UnkManager_8006D6A8 *mgr = UnkManager_8006D6A8::Instance();
        UnkMissionType cur = mgr->m_selected;
        UnkMissionType next = cur;
        if ((input->field_0x20 & 0x200) != 0) {
            next = MISSION_DARK;
        }
        if ((input->field_0x20 & 0x400) != 0) {
            next = MISSION_NORMAL;
        }
        if ((input->field_0x20 & 0x800) != 0) {
            next = MISSION_HERO;
        }
        if (next != cur) {
            if (mgr->fn_8016DDC4(next)) {
                mgr->fn_8016DE3C(next);
            } else {
                m_player->field_0x240->fn_80305CA8(0);
            }
        }
    }

    if ((input->field_0x24 & 0x20) != 0) {
        m_player->fn_801DC980(new EndAttackCommand(2));
    }
    if ((input->field_0x20 & 0x40) != 0) {
        m_player->fn_801DC980(new StartActionCommand(2));
    }
    if ((input->field_0x24 & 0x40) != 0) {
        m_player->fn_801DC980(new EndActionCommand(2));
    }

    Fn8040Vector3 moveDir = fn_800A13C4(input);
    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x2E) &&
        !(moveDir.x * moveDir.x + moveDir.y * moveDir.y + moveDir.z * moveDir.z < 0.0001f)) {
        m_player->fn_801DC980(new AccelerateInputCommand(moveDir, 1));
    }

    CommandPair cmdX = {0, 0};
    CommandPair cmdA = {0, 0};
    CommandPair cmdB = {0, 0};
    CommandPair cmdY = {0, 0};
    boost::shared_ptr<CharInfo> targetA(m_player);
    boost::shared_ptr<CharInfo> targetB(m_player);
    fn_8009FD64(input, moveDir, targetA, targetB, &cmdX, &cmdA, &cmdB, &cmdY);
    fn_8009FA8C(&cmdX, &cmdA, &cmdB, &cmdY);

    bool consumed = false;
    if (cmdB.press != 0) {
        if ((input->field_0x20 & 0x40) != 0) {
            targetB->fn_801DC980(cmdB.press);
            if (targetB != m_player) {
                consumed = true;
#if !defined(VERSION_GUPE8P)
                /* Japan (GUPJ8P) and PAL (GUPP8P) only: when the B command sent to another
                 * character has type 0xD, call fn_800792D4 with 0.25f. */
                if (cmdB.press->m_type == 0xD) {
                    fn_800792D4(m_player.get(), 0.25f);
                }
#endif
            }
        } else {
            delete cmdB.press;
        }
    }
    if (cmdB.release != 0) {
        if ((input->field_0x24 & 0x40) != 0) {
            targetB->fn_801DC980(cmdB.release);
        } else {
            delete cmdB.release;
        }
    }
    if (cmdA.press != 0) {
        if ((input->field_0x20 & 0x10) != 0 && !consumed) {
            targetA->fn_801DC980(cmdA.press);
            if (targetA != m_player) {
                consumed = true;
            }
        } else {
            delete cmdA.press;
        }
    }
    if (cmdA.release != 0) {
        if ((input->field_0x24 & 0x10) != 0) {
            targetA->fn_801DC980(cmdA.release);
        } else {
            delete cmdA.release;
        }
    }
    if (cmdX.press != 0) {
        if ((input->field_0x20 & 0x20) != 0 && !consumed) {
            m_player->fn_801DC980(cmdX.press);
        } else {
            delete cmdX.press;
        }
    }
    if (cmdX.release != 0) {
        if ((input->field_0x24 & 0x20) != 0) {
            m_player->fn_801DC980(cmdX.release);
        } else {
            delete cmdX.release;
        }
    }
    if (cmdY.press != 0) {
        if ((input->field_0x20 & 0x80) != 0 && !consumed) {
            m_player->fn_801DC980(cmdY.press);
        } else {
            delete cmdY.press;
        }
    }
    if (cmdY.release != 0) {
        if ((input->field_0x24 & 0x80) != 0) {
            m_player->fn_801DC980(cmdY.release);
        } else {
            delete cmdY.release;
        }
    }
}

bool UserInput::fn_800A191C() {
    if (fn_8006F8D0(m_player.get())->GetIdleTime() >= 10.0f) {
        m_player->field_0x224->fn_8009EBA4(InitializeArgs(2));
        return false;
    }
    return true;
}

bool UserInput::fn_800A18B0(const UnkObject_80079F8C *input) {
    if (m_player->field_0x5C == 2) {
        return false;
    }
    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x2E) && (input->field_0x18 & 0x100) != 0) {
        return true;
    }
    return false;
}

bool UserInput::fn_800A1664(const boost::weak_ptr<Target> &weakTarget) {
    if (weakTarget.expired()) {
        return false;
    }
    boost::shared_ptr<Target> target = weakTarget.lock();
    Fn8040Vector3 targetPos = target->fn_801E73EC(&m_player->m_position);
    float distSq = fn_8040D180(targetPos, m_player->m_position);
    Line seg(m_player->m_position, targetPos);
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo> hitColli;
    float hitDist = fn_800979E8(m_player, 0, 0, &hitColli, 0, 0, &seg, 0, 0x1A93, 0x40000, 2);
    /* Original bytes compare the hit value from fn_800979E8 directly against the squared distance
     * from fn_8040D180. */
    if (hitDist <= 0.0f || hitDist >= distSq - 1.0f) {
        return true;
    }
    if (!hitColli.expired()) {
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo> colli =
            hitColli.lock();
        if (fn_800586EC(colli.get()).lock() == target->m_info.lock()) {
            return true;
        }
    }
    return false;
}

bool UserInput::fn_800A14E4(const Fn8040Vector3 &moveDir) {
    (void)moveDir;
    if (!m_player->field_0xA0.Test(3)) {
        return false;
    }
    boost::shared_ptr<Target> target = m_player->field_0x24C->UnkSlot8().lock();
    if (target && target->TestFlags(8)) {
        Fn8040Vector3 targetPos = target->fn_801E73EC(&m_player->m_position);
        float distSq = fn_8040D180(targetPos, m_player->m_position);
        if (distSq < s_lightDashDistance * s_lightDashDistance) {
            Line seg(m_player->m_position, targetPos);
            float hitDist = fn_800979A0(m_player, &seg, 0, 0x1A93, 0x40000, 2);
            /* Original bytes compare the hit value from fn_800979A0 directly against the squared
             * distance from fn_8040D180. */
            if (hitDist <= 0.0f || hitDist >= distSq - 1.0f) {
                return true;
            }
        }
    }
    return false;
}

Fn8040Vector3 UserInput::fn_800A13C4(const UnkObject_80079F8C *input) {
    Fn8040Vector3 dir;
    fn_8040CE60(&dir);
    if (!fn_8000A950(input->field_0x0.x) || !fn_8000A950(input->field_0x0.y)) {
        dir.x = input->field_0x0.x;
        dir.z = input->field_0x0.y;
    }
    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x3A)) {
        dir = fn_80093DD0(m_player, dir);
    }
    if (fn_8040CF2C(dir) > 1.0f) {
        fn_8040CE74(&dir);
    }
    if (m_player->field_0xA0.Test(0)) {
        dir = fn_8040B67C(m_player->field_0x1E4, dir);
    } else {
        dir = fn_8040B67C(m_player->field_0x11C, dir);
    }
    return dir;
}

void UserInput::fn_8009FD64(const UnkObject_80079F8C *input, const Fn8040Vector3 &moveDir,
                            boost::shared_ptr<CharInfo> &targetA,
                            boost::shared_ptr<CharInfo> &targetB, CommandPair *cmdX,
                            CommandPair *cmdA, CommandPair *cmdB, CommandPair *cmdY) {
    (void)input;

    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x16) ||
        fn_8006CD78(m_player->field_0xA8.field_0x0, 0x14)) {
        return;
    }

    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x10)) {
        if (m_player->field_0xA0.Test(8)) {
            cmdX->press = new ControlVehicleCommand(6, 2);
            cmdX->release = new ControlVehicleCommand(7, 2);
        } else if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1F) &&
                   m_player->field_0x224->fn_8009EB80()) {
            cmdX->press = new StartUseWeaponCommand(2);
            cmdX->release = new EndUseWeaponCommand(2);
        }
        cmdA->press = new ControlVehicleCommand(2, 2);
        cmdA->release = new ControlVehicleCommand(3, 2);
        cmdB->press = new ControlVehicleCommand(4, 2);
        cmdB->release = new ControlVehicleCommand(5, 2);
        return;
    }

    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x23)) {
        cmdY->press = new ChaosBlastCommand(2);
    } else if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x22)) {
        cmdY->press = new ChaosControlCommand(2);
    } else if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x33) &&
               fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1F) &&
               !fn_8006CD78(m_player->field_0xA8.field_0x0, 0xB)) {
        cmdY->press = new CastWeaponCommand(2);
    }

    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E)) {
        cmdB->press = new ThrowCommand(boost::weak_ptr<PickupCharInfo>(), 2);
    } else if (fn_800ABB48(m_player->field_0x224->fn_8009EB50()) == 4) {
        cmdB->press = new DarkSpinCommand(*m_player->field_0x224->fn_8009EB50(), 2);
    } else if (fn_800A14E4(moveDir)) {
        cmdB->press = new LightDashCommand(2);
    } else if (m_player->field_0xA0.Test(4) && m_player->field_0x5C == 1) {
        cmdB->press = new SlidingCommand(2);
    } else if (m_player->field_0xA0.Test(5)) {
        cmdB->press = new SpinDashCommand(2);
    }

    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1F) && m_player->field_0xA0.Test(7) &&
        m_player->field_0x224->fn_8009EB80()) {
        cmdX->press = new StartUseWeaponCommand(2);
        cmdX->release = new EndUseWeaponCommand(2);
    } else if (m_player->field_0xA0.Test(4) && m_player->field_0x5C == 1) {
        cmdX->press = new SlidingCommand(2);
    } else if (m_player->field_0xA0.Test(6)) {
        cmdX->press = new StartAttackCommand(2);
    }

    if (m_player->field_0xA0.Test(2)) {
        boost::weak_ptr<Target> target;
        if (lbl_804F1834[m_player->GetCharacter()].field_0x8 != 0) {
            target = m_player->field_0x24C->fn_80206814(moveDir);
        }
        if (fn_800A1664(target)) {
            cmdA->press = new HomingAttackCommand(target, 2);
        } else {
            cmdA->press = new JumpDashCommand(2);
        }
    } else if (m_player->field_0xA0.Test(1)) {
        cmdA->press = new StartJumpCommand(2);
    }

    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 4)) {
        cmdA->release = new EndJumpCommand(2);
    }

    if (m_player->field_0x5C == 1) {
        boost::weak_ptr<Target> weakTarget = m_player->field_0x24C->UnkSlot8();
        boost::shared_ptr<Target> target = weakTarget.lock();
        if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E) && target) {
            float range = target->field_0x20;
            if (range < 0.0f ||
                range * range >
                    fn_8040D180(target->fn_801E73EC(&m_player->m_position), m_player->m_position)) {
                Fn8040Vector3 upScaled =
                    ScaleVec(fn_80079698(m_player.get()), m_player->field_0x274);
                Fn8040Vector3 bottom = SubVec(m_player->m_position, upScaled);
                Fn8040Vector3 top = AddVec(m_player->m_position, ScaleVec(upScaled, 2.0f));
                Fn8040Vector3 targetPos = target->fn_801E73EC(&m_player->m_position);
                if (fn_8040CF90(SubVec(targetPos, bottom), upScaled) >= 0.0f &&
                    fn_8040CF90(SubVec(top, targetPos), upScaled) >= 0.0f) {
                    if (target->TestFlags(0x20)) {
                        if (cmdB->press != 0) {
                            delete cmdB->press;
                        }
                        cmdB->press = new ApproachControlCommand(1, weakTarget, 2);
                    } else if (target->TestFlags(0x40)) {
                        if (cmdB->press != 0) {
                            delete cmdB->press;
                        }
                        cmdB->press = new ApproachControlCommand(2, weakTarget, 2);
                    }
                }
            }
        }
    }

    if (m_player->field_0x5C == 1) {
        s32 kind = 0;
        boost::shared_ptr<CharInfo> nearChar = fn_80095A10(m_player->field_0x248).lock();
        if (nearChar) {
            kind = nearChar->field_0x50;
        }
        switch (kind) {
        case 0:
            break;
        case 0x1B:
            nearChar->fn_801DC980(new UseCommand(m_player->field_0x260));
            fn_800792D4(m_player.get(), 0.25f);
            if (cmdX->press != 0) {
                delete cmdX->press;
                cmdX->press = 0;
            }
            if (cmdX->release != 0) {
                delete cmdX->release;
                cmdX->release = 0;
            }
            if (cmdA->press != 0) {
                delete cmdA->press;
                cmdA->press = 0;
            }
            if (cmdA->release != 0) {
                delete cmdA->release;
                cmdA->release = 0;
            }
            if (cmdB->press != 0) {
                delete cmdB->press;
                cmdB->press = 0;
            }
            if (cmdB->release != 0) {
                delete cmdB->release;
                cmdB->release = 0;
            }
            return;
        case 0x34:
            if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x33) && m_player->field_0x238 != 0) {
                if (static_cast<int>(nearChar->field_0x34) == m_player->field_0x238->UnkSlot5() &&
                    m_player->field_0x238->UnkSlot15()) {
                    nearChar->fn_801DC980(new UseCommand(m_player->field_0x260));
                } else if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1F)) {
                    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E)) {
                        if (cmdB->press != 0) {
                            delete cmdB->press;
                        }
                        cmdB->press = new PickupWeaponCommand(nearChar, 2);
                    }
                } else if (0.0f == m_player->field_0x98) {
                    m_player->fn_801DC980(new PickupWeaponCommand(nearChar, 2));
                    m_player->field_0x98 = 0.001f;
                    return;
                }
            }
            break;
        case 0x33:
            if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0xB) &&
                !fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E) &&
                !fn_8006CD78(m_player->field_0xA8.field_0x0, 0x10)) {
                boost::shared_ptr<Vehicle::TVehicleBase> vehicle =
                    boost::dynamic_pointer_cast<Vehicle::TVehicleBase>(nearChar);
                if (vehicle && vehicle->fn_801B67C4().expired()) {
                    if (cmdB->press != 0) {
                        delete cmdB->press;
                    }
                    cmdB->press = new GetOnVehicleCommand(vehicle, 2);
                    if (m_indicator) {
                        Fn8040Vector3 pos;
                        UnkRotation3 rot;
                        rot.x = 0.0f;
                        rot.y = 0.0f;
                        rot.z = 0.0f;
                        vehicle->GetPosition(&pos, &rot);
                        m_indicator->SetVisible(true);
                        m_indicator->SetPosition(pos);
                    }
                }
            }
            break;
        case 0x86:
            if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0xB) &&
                !fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E)) {
                Fn8040Vector3 worldDir = fn_80410098(Fn8040Vector3(0.0f, 0.0f, -1.0f),
                                                     &nearChar->m_rotation, nearChar->field_0x30);
                UnkHandle_800ABCE8 handle;
                if (fn_800ABC0C(&handle, m_player, m_player->m_position, worldDir, 40.0f, true) ==
                    4) {
                    if (cmdB->press != 0) {
                        delete cmdB->press;
                    }
                    cmdB->press = new DarkSpinCommand(handle, 2);
                }
            }
            break;
        }
    }

    if (m_player->field_0x5C == 1) {
        Vehicle::UnkCharaColliMoveRecord_803334A4 *colliMove = fn_80078DA0(m_player.get());
        if (colliMove != 0 && colliMove->fn_803333E8()) {
            boost::shared_ptr<CharInfo> rideChar = colliMove->field_0x4.lock();
            switch (rideChar->GetField0x50()) {
            case 0xC:
                if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E) &&
                    fn_8040CF2C(m_player->field_0x18) < 900.0f) {
                    if (cmdB->press != 0) {
                        delete cmdB->press;
                    }
                    cmdB->press = new UseCommand(m_player->field_0x260);
                    targetB = rideChar;
                    m_indicator->SetVisible(true);
                    m_indicator->SetPosition(rideChar->m_position);
                }
                break;
            case 0x37:
                if (cmdA->press != 0) {
                    delete cmdA->press;
                }
                cmdA->press = new UseCommand(m_player->field_0x260);
                targetA = rideChar;
                break;
            }
        }
    }

    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x15)) {
        if (cmdB->press != 0) {
            delete cmdB->press;
        }
        cmdB->press = 0;
    }
}

void UserInput::fn_8009FA8C(const CommandPair *cmdX, const CommandPair *cmdA,
                            const CommandPair *cmdB, const CommandPair *cmdY) {
    (void)cmdA;
    UnkEntry_80178B5C *entry = fn_80178B5C(UnkManager_80079808::Instance(), m_player->field_0x54);
    int iconX = 0;
    int iconB = 0;
    int iconY = 0;

    if (cmdX->press != 0) {
        switch (cmdX->press->m_type) {
        case 0x123:
            iconX = 2;
            break;
        case 0x102:
            if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1F)) {
                iconX = 1;
            }
            break;
        case 0x115:
            iconX = 1;
            break;
        case 0x109:
            iconX = 3;
            break;
        case 0x15:
            break;
        }
    }

    if (cmdB->press != 0) {
        switch (cmdB->press->m_type) {
        case 0x110:
            iconB = 1;
            break;
        case 0x119:
            iconB = 3;
            break;
        case 0x118:
            if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1F)) {
                iconB = 4;
            } else {
                iconB = 2;
            }
            break;
        case 0x10F:
            iconB = 7;
            break;
        case 0x11E:
            iconB = 5;
            break;
        case 0x109:
            iconB = 8;
            break;
        case 0x10E:
            iconB = 9;
            break;
        case 0x11C:
            switch (static_cast<ApproachControlCommand *>(cmdB->press)->m_mode) {
            case 1:
                iconB = 2;
                break;
            case 2:
                iconB = 6;
                break;
            }
            break;
        case 0x123: {
            boost::shared_ptr<Vehicle::TVehicleBase> vehicle =
                static_cast<GetOnVehicleCommand *>(cmdB->press)->m_vehicle.lock();
            if (vehicle) {
                iconB = 11;
                if (entry != 0) {
                    fn_8016EED8(entry, vehicle->fn_801B6938());
                }
            }
            break;
        }
        case 0x15:
            iconB = 12;
            break;
        case 0xF:
            iconB = 10;
            break;
        }
    }

    if (cmdY->press != 0) {
        switch (cmdY->press->m_type) {
        case 0x119:
            iconY = 3;
            break;
        case 0x113:
            iconY = 1;
            break;
        case 0x114:
            iconY = 2;
            break;
        }
    }

    if (entry != 0) {
        fn_8016EF08(entry, iconX);
        fn_8016EF00(entry, 0);
        fn_8016EEF8(entry, iconB);
        fn_8016EEF0(entry, iconY);
    }
}

void UserInput::fn_8009FA44() {
    UnkEntry_80178B5C *entry = fn_80178B5C(UnkManager_80079808::Instance(), m_player->field_0x54);
    if (entry != 0) {
        fn_8016EEF0(entry, 0);
    }
}

ControlBase *UserInput::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new UserInput(player);
}

} // namespace Control
} // namespace Player
