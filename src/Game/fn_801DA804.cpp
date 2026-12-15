/* Game/fn_801DA804.cpp (placeholder file name): the members of the 29 command classes derived from
 * CharCommand that are not inline (Game/PlayerCommands.h), from SpringCommand to
 * AccelerateInputCommand, except SetAngleCommand's constructor, which is elsewhere (0x800B81F8).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first),
 * with the template functions where the compiler emitted them, and the implicit destructors at the
 * end of the file in the address order of their classes (descending command id).
 *
 * The print overrides (fn_801D9CB0) format their values with sprintf into a 64-byte local buffer
 * without a bound, so the text, including its terminator, must fit in 64 bytes; the widths in the
 * formats are minimums. With " % 8.4f % 8.4f % 8.4f", each " % 8.4f" group, its leading space
 * included, takes at most 21 characters when its value prints with at most 14 integer digits
 * (magnitude below about 1e14), so the text fits when all three values do; larger finite values
 * can overflow the buffer. That applies to the vectors of
 * AccelerateInputCommand (sprintf at 0x801DBE44 in USA (GUPE8P)), SetPositionCommand (0x801DBD44),
 * SetAngleCommand (the angles in degrees, 0x801DBBBC), SetVelocityCommand (0x801DBA10),
 * AccelerateCommand (0x801DB908), WallJumpCommand (0x801DB6DC), RideCommand (0x801DB5F8) and
 * LeaveCommand (0x801DB518). SetTransparentCommand's text (0x801DAAFC) fits when m_alpha prints
 * with at most 30 integer digits (magnitude below about 1e30). The texts of SwitchCommand
 * (0x801DB7AC), ControlVehicleCommand (0x801DAD74) and AnnounceAttackCommand (0x801DAC2C, whose
 * name it cuts to at most 15 characters) always fit. */
#include "Game/CharInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/SharedConstants.h"
#include "Game/UnkString_8004F888.h"
#include "Game/WeaponVacuumBase.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cstdio>
#include <cstring>

AccelerateInputCommand::AccelerateInputCommand(const Fn8040Vector3 &vector, int arg1)
    : CharCommand(1, arg1), m_vector(vector) {}

std::string AccelerateInputCommand::fn_801D9CB0() const {
    char text[64];
    sprintf(text, " % 8.4f % 8.4f % 8.4f", m_vector.x, m_vector.y, m_vector.z);
    return CharCommand::fn_801D9CB0() + text;
}

const char *AccelerateInputCommand::fn_801D9CA8() const {
    return "AccelerateInput";
}

void SetPositionCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        info.get()->m_position = m_position;
        m_flags |= 2;
    }
}

std::string SetPositionCommand::fn_801D9CB0() const {
    char text[64];
    sprintf(text, " % 8.4f % 8.4f % 8.4f", m_position.x, m_position.y, m_position.z);
    return CharCommand::fn_801D9CB0() + text;
}

const char *SetPositionCommand::fn_801D9CA8() const {
    return "SetPosition";
}

int fn_801DBD00(int value) {
    return value;
}

void SetAngleCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        if (m_order == info.get()->field_0x30) {
            info->m_rotation = m_angles;
        } else {
            /* Converts the angles from this command's rotation order to the character info's. */
            Fn8040Vector4 converted;
            Fn8040Vector4 quaternion;
            fn_804102F4(&quaternion, &m_angles, m_order);
            fn_801B1DD4(&converted, quaternion);
            info->m_rotation = fn_80410204(converted, fn_801DBD00(info->field_0x30));
        }
        m_flags |= 2;
    }
}

std::string SetAngleCommand::fn_801D9CB0() const {
    char text[64];
    /* Matching workaround: MWCC computes the factor once and converts z first. Naming the
     * factor or converting in sprintf changes seven words. Revisit if the original angle
     * conversion is recovered. */
    const UnkRotation3 degrees(m_angles.x * (180.0f / lbl_805FAD38),
                               m_angles.y * (180.0f / lbl_805FAD38),
                               m_angles.z * (180.0f / lbl_805FAD38));
    sprintf(text, " % 8.4f % 8.4f % 8.4f", degrees.x, degrees.y, degrees.z);
    return CharCommand::fn_801D9CB0() + text;
}

const char *SetAngleCommand::fn_801D9CA8() const {
    return "SetAngle";
}

void ClrVelocityCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        fn_8040CE60(&info.get()->field_0x18);
        m_flags |= 2;
    }
}

const char *ClrVelocityCommand::fn_801D9CA8() const {
    return "ClrVelocity";
}

void SetVelocityCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        AddVector(&info->field_0x18, m_velocity);
        m_flags |= 2;
    }
}

std::string SetVelocityCommand::fn_801D9CB0() const {
    char text[64];
    sprintf(text, " % 8.4f % 8.4f % 8.4f", m_velocity.x, m_velocity.y, m_velocity.z);
    return CharCommand::fn_801D9CB0() + text;
}

const char *SetVelocityCommand::fn_801D9CA8() const {
    return "SetVelocity";
}

void AccelerateCommand::fn_801D9CFC(boost::weak_ptr<CharInfo> receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        AddVector(&info->field_0x24, m_acceleration);
        m_flags |= 2;
    }
}

std::string AccelerateCommand::fn_801D9CB0() const {
    char text[64];
    sprintf(text, " % 8.4f % 8.4f % 8.4f", m_acceleration.x, m_acceleration.y, m_acceleration.z);
    return CharCommand::fn_801D9CB0() + text;
}

const char *AccelerateCommand::fn_801D9CA8() const {
    return "Accelerate";
}

DamageCommand::DamageCommand(float arg0, int arg1)
    : CharCommand(7, arg1), field_0x14(arg0), field_0x18(lbl_805E07A0) {}

DamageCommand::DamageCommand(float arg0, const Fn8040Vector3 &vector, int arg1)
    : CharCommand(7, arg1), field_0x14(arg0), field_0x18(vector) {}

const char *DamageCommand::fn_801D9CA8() const {
    return "Damage";
}

const char *DeadCommand::fn_801D9CA8() const {
    return "Dead";
}

const char *SwitchCommand::fn_801D9CA8() const {
    return "Switch";
}

std::string SwitchCommand::fn_801D9CB0() const {
    char text[64];
    sprintf(text, " UserData : %d", static_cast<int>(m_route));
    return CharCommand::fn_801D9CB0() + text;
}

WallJumpCommand::WallJumpCommand(const boost::weak_ptr<CharInfo> &arg0, const Fn8040Vector3 &arg1)
    : CharCommand(10, 4), field_0x14(arg0), field_0x1C(arg1) {}

std::string WallJumpCommand::fn_801D9CB0() const {
    char text[64];
    sprintf(text, " % 8.4f % 8.4f % 8.4f", field_0x1C.x, field_0x1C.y, field_0x1C.z);
    return CharCommand::fn_801D9CB0() + text;
}

const char *WallJumpCommand::fn_801D9CA8() const {
    return "WallJump";
}

RideCommand::RideCommand(const boost::weak_ptr<CharInfo> &rider, const Fn8040Vector3 *vector)
    : CharCommand(11, 4), m_rider(rider), field_0x1C(*vector) {}

std::string RideCommand::fn_801D9CB0() const {
    char text[64];
    sprintf(text, " % 8.4f % 8.4f % 8.4f", field_0x1C.x, field_0x1C.y, field_0x1C.z);
    return CharCommand::fn_801D9CB0() + text;
}

const char *RideCommand::fn_801D9CA8() const {
    return "Ride";
}

LeaveCommand::LeaveCommand(const boost::weak_ptr<CharInfo> &arg0, const Fn8040Vector3 &arg1)
    : CharCommand(12, 4), field_0x14(arg0), field_0x1C(arg1) {}

std::string LeaveCommand::fn_801D9CB0() const {
    char text[64];
    sprintf(text, " % 8.4f % 8.4f % 8.4f", field_0x1C.x, field_0x1C.y, field_0x1C.z);
    return CharCommand::fn_801D9CB0() + text;
}

const char *LeaveCommand::fn_801D9CA8() const {
    return "Leave";
}

UseCommand::UseCommand(const boost::weak_ptr<CharInfo> &user) : CharCommand(13, 4), m_user(user) {}

UseCommand::UseCommand(const boost::weak_ptr<CharInfo> &user, const boost::weak_ptr<Target> &target)
    : CharCommand(13, 4), m_user(user), field_0x1C(target) {}

const char *UseCommand::fn_801D9CA8() const {
    return "Use";
}

ReadyCommand::ReadyCommand(const boost::weak_ptr<CharInfo> &sender)
    : CharCommand(14, 4), m_sender(sender) {}

const char *ReadyCommand::fn_801D9CA8() const {
    return "Ready";
}

CancelCommand::CancelCommand(const boost::weak_ptr<CharInfo> &arg0)
    : CharCommand(15, 4), field_0x14(arg0) {}

const char *CancelCommand::fn_801D9CA8() const {
    return "Cancel";
}

RecoverCommand::RecoverCommand(const boost::weak_ptr<CharInfo> &sender, float amount)
    : CharCommand(16, 4), m_sender(sender), m_amount(amount) {}

const char *RecoverCommand::fn_801D9CA8() const {
    return "Recover";
}

PickupCommand::PickupCommand(const boost::weak_ptr<CharInfo> &picker, const Fn8040Vector3 &arg1,
                             float arg2, const Fn8040Vector3 &arg3)
    : CharCommand(17, 4), field_0x14(arg1), field_0x20(arg2), m_picker(picker), field_0x2C(arg3) {}

const char *PickupCommand::fn_801D9CA8() const {
    return "Pickup";
}

CastCommand::CastCommand(const boost::weak_ptr<CharInfo> &arg0, const Fn8040Vector3 &arg1)
    : CharCommand(18, 4), field_0x14(arg0), field_0x1C(arg1) {}

const char *CastCommand::fn_801D9CA8() const {
    return "Cast";
}

ThrowCommand::ThrowCommand(const boost::weak_ptr<CharInfo> &arg0, const Fn8040Vector3 &arg1)
    : CharCommand(19, 4), field_0x14(arg0), field_0x1C(arg1) {}

const char *ThrowCommand::fn_801D9CA8() const {
    return "Throw";
}

VacuumCommand::VacuumCommand(const boost::weak_ptr<Target> &target,
                             const boost::weak_ptr<Weapon::WeaponVacuumBase> &weapon, s32 arg2)
    : CharCommand(20, 4), m_target(target), m_weapon(weapon), field_0x2C(arg2) {}

VacuumCommand::VacuumCommand(const boost::weak_ptr<Target> &target,
                             const boost::weak_ptr<CharInfo> &arg1)
    : CharCommand(20, 4), m_target(target), field_0x24(arg1), field_0x2C(1) {}

const char *VacuumCommand::fn_801D9CA8() const {
    return "Vacuum";
}

boost::weak_ptr<CharInfo> fn_801DADFC(const VacuumCommand *command) {
    if (!command->m_weapon.expired()) {
        return command->m_weapon.lock().get()->GetOwner();
    }
    if (!command->field_0x24.expired()) {
        return command->field_0x24;
    }
    return boost::shared_ptr<CharInfo>();
}

ControlVehicleCommand::ControlVehicleCommand(int control, int arg1)
    : CharCommand(0x15, arg1), m_control(control) {}

std::string ControlVehicleCommand::fn_801D9CB0() const {
    char text[64];
    sprintf(text, " %4d", m_control);
    return CharCommand::fn_801D9CB0() + text;
}

const char *ControlVehicleCommand::fn_801D9CA8() const {
    return "ControlVehicle";
}

AnnounceAttackCommand::AnnounceAttackCommand(const boost::weak_ptr<CharInfo> &sender, int arg1,
                                             int arg2)
    : CharCommand(0x16, arg2), m_sender(sender), field_0x1C(arg1) {}

AnnounceAttackCommand::~AnnounceAttackCommand() {}

std::string AnnounceAttackCommand::fn_801D9CB0() const {
    char name[16];
    name[0] = 0;
    boost::shared_ptr<CharInfo> sender = m_sender.lock();
    if (sender.get() != 0) {
        strncpy(name, sender.get()->field_0x3C, sizeof(name));
    }
    name[sizeof(name) - 1] = 0;
    char text[64];
    sprintf(text, " %4d from %s", field_0x1C, name);
    return CharCommand::fn_801D9CB0() + text;
}

const char *AnnounceAttackCommand::fn_801D9CA8() const {
    return "AnnounceAttack";
}

SetTransparentCommand::SetTransparentCommand(bool enable, float alpha, const int cameraIndex)
    : CharCommand(0x17, 4), m_enable(enable), m_alpha(alpha), field_0x1C(cameraIndex) {}

std::string SetTransparentCommand::fn_801D9CB0() const {
    char text[64];
    sprintf(text, " %s Rate %5.2f Target %d", m_enable ? "On" : "Off", m_alpha, field_0x1C);
    return CharCommand::fn_801D9CB0() + text;
}

const char *SetTransparentCommand::fn_801D9CA8() const {
    return "SetTransparent";
}

SetLightCommand::SetLightCommand(int arg0) : CharCommand(0x18, 4), field_0x14(arg0) {}

const char *SetLightCommand::fn_801D9CA8() const {
    return "SetLight";
}

GenerateCommand::GenerateCommand(const Fn8040Vector3 &arg0, UnkRotation3 &arg1)
    : CharCommand(0x19, 4), field_0x14(arg0), field_0x20(arg1) {}

const char *GenerateCommand::fn_801D9CA8() const {
    return "Generate";
}

BindCommand::BindCommand(const boost::weak_ptr<CharInfo> &sender)
    : CharCommand(0x1A, 4), m_sender(sender) {}

const char *BindCommand::fn_801D9CA8() const {
    return "Bind";
}

ReleaseCommand::ReleaseCommand(const boost::weak_ptr<CharInfo> &sender)
    : CharCommand(0x1B, 4), m_sender(sender) {}

const char *ReleaseCommand::fn_801D9CA8() const {
    return "Release";
}

ScoreCommand::ScoreCommand(int arg0, int arg1, int arg2, int arg3, int arg4)
    : CharCommand(0x1C, 4), field_0x14(arg0), field_0x18(arg1), field_0x1C(arg2), field_0x20(arg3),
      field_0x24(arg4) {}

const char *ScoreCommand::fn_801D9CA8() const {
    return "Score";
}

SpringCommand::SpringCommand() : CharCommand(0x1D, 4) {}

SpringCommand::~SpringCommand() {}

const char *SpringCommand::fn_801D9CA8() const {
    return "Spring";
}
