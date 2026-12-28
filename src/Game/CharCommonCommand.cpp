/* The commands that are not only for players, NPCs or gadgets: the members of 29 children of
 * CharCommand that are not inline (Game/CharCommonCommand.h), except SetAngleCommand's constructor,
 * which is in Game/PlayerUtility.cpp.
 *
 * File name inferred: the North American Xbox release links the files of a folder in alphabetical
 * order, without regard to case, and this one (0x504B0) stands between CharCommandUnit.cpp and
 * CharInfo.cpp there.
 *
 * The overrides of GetDescription format their values with sprintf into a 64-byte local buffer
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
#include "Game/CharCommonCommand.h"
#include "Game/SharedConstants.h"
#include "Game/UnkString_8004F888.h"
#include "Game/WeaponVacuumBase.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cstdio>
#include <cstring>

AccelerateInputCommand::AccelerateInputCommand(const Vector3 &input, int priority)
    : CharCommand(TYPE_ACCELERATE_INPUT, priority), m_input(input) {}

std::string AccelerateInputCommand::GetDescription() const {
    char text[64];
    sprintf(text, " % 8.4f % 8.4f % 8.4f", m_input.x, m_input.y, m_input.z);
    return CharCommand::GetDescription() + text;
}

const char *AccelerateInputCommand::GetName() const {
    return "AccelerateInput";
}

void SetPositionCommand::Execute(boost::weak_ptr<CharInfo> receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        info.get()->m_position = m_position;
        m_flags |= FLAG_RECEIVED;
    }
}

std::string SetPositionCommand::GetDescription() const {
    char text[64];
    sprintf(text, " % 8.4f % 8.4f % 8.4f", m_position.x, m_position.y, m_position.z);
    return CharCommand::GetDescription() + text;
}

const char *SetPositionCommand::GetName() const {
    return "SetPosition";
}

void SetAngleCommand::Execute(boost::weak_ptr<CharInfo> receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        if (m_order == info.get()->m_rotateOrder) {
            info->m_rotation = m_angles;
        } else {
            /* Converts the angles from this command's rotate order to the character info's. */
            Quat converted(RotationToQuat(&m_angles, m_order));
            info->m_rotation = QuatToRotation(converted, fn_801DBD00(info->m_rotateOrder));
        }
        m_flags |= FLAG_RECEIVED;
    }
}

std::string SetAngleCommand::GetDescription() const {
    char text[64];
    /* Matching workaround: MWCC computes the factor once and converts z first. Naming the
     * factor or converting in sprintf changes seven words. Revisit if the original angle
     * conversion is recovered. */
    const Angle3 degrees(m_angles.x * (180.0f / g_pi), m_angles.y * (180.0f / g_pi),
                         m_angles.z * (180.0f / g_pi));
    sprintf(text, " % 8.4f % 8.4f % 8.4f", degrees.x, degrees.y, degrees.z);
    return CharCommand::GetDescription() + text;
}

const char *SetAngleCommand::GetName() const {
    return "SetAngle";
}

void ClrVelocityCommand::Execute(boost::weak_ptr<CharInfo> receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        info.get()->m_velocity.Clear();
        m_flags |= FLAG_RECEIVED;
    }
}

const char *ClrVelocityCommand::GetName() const {
    return "ClrVelocity";
}

void SetVelocityCommand::Execute(boost::weak_ptr<CharInfo> receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        info->m_velocity += m_velocity;
        m_flags |= FLAG_RECEIVED;
    }
}

std::string SetVelocityCommand::GetDescription() const {
    char text[64];
    sprintf(text, " % 8.4f % 8.4f % 8.4f", m_velocity.x, m_velocity.y, m_velocity.z);
    return CharCommand::GetDescription() + text;
}

const char *SetVelocityCommand::GetName() const {
    return "SetVelocity";
}

void AccelerateCommand::Execute(boost::weak_ptr<CharInfo> receiver) {
    if (boost::shared_ptr<CharInfo> info = receiver.lock()) {
        info->m_acceleration += m_acceleration;
        m_flags |= FLAG_RECEIVED;
    }
}

std::string AccelerateCommand::GetDescription() const {
    char text[64];
    sprintf(text, " % 8.4f % 8.4f % 8.4f", m_acceleration.x, m_acceleration.y, m_acceleration.z);
    return CharCommand::GetDescription() + text;
}

const char *AccelerateCommand::GetName() const {
    return "Accelerate";
}

DamageCommand::DamageCommand(float damage, int priority)
    : CharCommand(TYPE_DAMAGE, priority), m_damage(damage), m_direction(g_zeroVector) {}

DamageCommand::DamageCommand(float damage, const Vector3 &direction, int priority)
    : CharCommand(TYPE_DAMAGE, priority), m_damage(damage), m_direction(direction) {}

const char *DamageCommand::GetName() const {
    return "Damage";
}

const char *DeadCommand::GetName() const {
    return "Dead";
}

const char *SwitchCommand::GetName() const {
    return "Switch";
}

std::string SwitchCommand::GetDescription() const {
    char text[64];
    sprintf(text, " UserData : %d", static_cast<int>(m_userData));
    return CharCommand::GetDescription() + text;
}

WallJumpCommand::WallJumpCommand(const boost::weak_ptr<CharInfo> &jumper, const Vector3 &position)
    : CharCommand(TYPE_WALL_JUMP, 4), m_jumper(jumper), m_position(position) {}

std::string WallJumpCommand::GetDescription() const {
    char text[64];
    sprintf(text, " % 8.4f % 8.4f % 8.4f", m_position.x, m_position.y, m_position.z);
    return CharCommand::GetDescription() + text;
}

const char *WallJumpCommand::GetName() const {
    return "WallJump";
}

RideCommand::RideCommand(const boost::weak_ptr<CharInfo> &rider, const Vector3 &position)
    : CharCommand(TYPE_RIDE, 4), m_rider(rider), m_position(position) {}

std::string RideCommand::GetDescription() const {
    char text[64];
    sprintf(text, " % 8.4f % 8.4f % 8.4f", m_position.x, m_position.y, m_position.z);
    return CharCommand::GetDescription() + text;
}

const char *RideCommand::GetName() const {
    return "Ride";
}

LeaveCommand::LeaveCommand(const boost::weak_ptr<CharInfo> &rider, const Vector3 &position)
    : CharCommand(TYPE_LEAVE, 4), m_rider(rider), m_position(position) {}

std::string LeaveCommand::GetDescription() const {
    char text[64];
    sprintf(text, " % 8.4f % 8.4f % 8.4f", m_position.x, m_position.y, m_position.z);
    return CharCommand::GetDescription() + text;
}

const char *LeaveCommand::GetName() const {
    return "Leave";
}

UseCommand::UseCommand(const boost::weak_ptr<CharInfo> &user)
    : CharCommand(TYPE_USE, 4), m_user(user) {}

UseCommand::UseCommand(const boost::weak_ptr<CharInfo> &user, const boost::weak_ptr<Target> &target)
    : CharCommand(TYPE_USE, 4), m_user(user), m_target(target) {}

const char *UseCommand::GetName() const {
    return "Use";
}

ReadyCommand::ReadyCommand(const boost::weak_ptr<CharInfo> &sender)
    : CharCommand(TYPE_READY, 4), m_sender(sender) {}

const char *ReadyCommand::GetName() const {
    return "Ready";
}

CancelCommand::CancelCommand(const boost::weak_ptr<CharInfo> &sender)
    : CharCommand(TYPE_CANCEL, 4), m_sender(sender) {}

const char *CancelCommand::GetName() const {
    return "Cancel";
}

RecoverCommand::RecoverCommand(const boost::weak_ptr<CharInfo> &sender, float amount)
    : CharCommand(TYPE_RECOVER, 4), m_sender(sender), m_amount(amount) {}

const char *RecoverCommand::GetName() const {
    return "Recover";
}

PickupCommand::PickupCommand(const boost::weak_ptr<CharInfo> &picker, const Vector3 &position,
                             float duration, const Vector3 &up)
    : CharCommand(TYPE_PICKUP, 4), m_position(position), m_duration(duration), m_picker(picker),
      m_up(up) {}

const char *PickupCommand::GetName() const {
    return "Pickup";
}

CastCommand::CastCommand(const boost::weak_ptr<CharInfo> &caster, const Vector3 &up)
    : CharCommand(TYPE_CAST, 4), m_caster(caster), m_up(up) {}

const char *CastCommand::GetName() const {
    return "Cast";
}

ThrowCommand::ThrowCommand(const boost::weak_ptr<CharInfo> &thrower, const Vector3 &up)
    : CharCommand(TYPE_THROW, 4), m_thrower(thrower), m_up(up) {}

const char *ThrowCommand::GetName() const {
    return "Throw";
}

VacuumCommand::VacuumCommand(const boost::weak_ptr<Target> &target,
                             const boost::weak_ptr<Weapon::WeaponVacuumBase> &weapon, s32 ammo)
    : CharCommand(TYPE_VACUUM, 4), m_target(target), m_weapon(weapon), m_ammo(ammo) {}

VacuumCommand::VacuumCommand(const boost::weak_ptr<Target> &target,
                             const boost::weak_ptr<CharInfo> &charInfo)
    : CharCommand(TYPE_VACUUM, 4), m_target(target), m_charInfo(charInfo), m_ammo(1) {}

const char *VacuumCommand::GetName() const {
    return "Vacuum";
}

boost::weak_ptr<CharInfo> VacuumCommand::GetOwner() const {
    if (!m_weapon.expired()) {
        return m_weapon.lock().get()->GetOwner();
    }
    if (!m_charInfo.expired()) {
        return m_charInfo;
    }
    return boost::shared_ptr<CharInfo>();
}

ControlVehicleCommand::ControlVehicleCommand(Control control, int priority)
    : CharCommand(TYPE_CONTROL_VEHICLE, priority), m_control(control) {}

std::string ControlVehicleCommand::GetDescription() const {
    char text[64];
    sprintf(text, " %4d", m_control);
    return CharCommand::GetDescription() + text;
}

const char *ControlVehicleCommand::GetName() const {
    return "ControlVehicle";
}

AnnounceAttackCommand::AnnounceAttackCommand(const boost::weak_ptr<CharInfo> &sender, Kind kind,
                                             int priority)
    : CharCommand(TYPE_ANNOUNCE_ATTACK, priority), m_sender(sender), m_kind(kind) {}

AnnounceAttackCommand::~AnnounceAttackCommand() {}

std::string AnnounceAttackCommand::GetDescription() const {
    char name[16];
    name[0] = 0;
    boost::shared_ptr<CharInfo> sender = m_sender.lock();
    if (sender.get() != 0) {
        strncpy(name, sender.get()->m_name, sizeof(name));
    }
    name[sizeof(name) - 1] = 0;
    char text[64];
    sprintf(text, " %4d from %s", m_kind, name);
    return CharCommand::GetDescription() + text;
}

const char *AnnounceAttackCommand::GetName() const {
    return "AnnounceAttack";
}

SetTransparentCommand::SetTransparentCommand(bool enable, float alpha, const int cameraIndex)
    : CharCommand(TYPE_SET_TRANSPARENT, 4), m_enable(enable), m_alpha(alpha),
      m_cameraIndex(cameraIndex) {}

std::string SetTransparentCommand::GetDescription() const {
    char text[64];
    sprintf(text, " %s Rate %5.2f Target %d", m_enable ? "On" : "Off", m_alpha, m_cameraIndex);
    return CharCommand::GetDescription() + text;
}

const char *SetTransparentCommand::GetName() const {
    return "SetTransparent";
}

SetLightCommand::SetLightCommand(int lightNum)
    : CharCommand(TYPE_SET_LIGHT, 4), m_lightNum(lightNum) {}

const char *SetLightCommand::GetName() const {
    return "SetLight";
}

GenerateCommand::GenerateCommand(const Vector3 &position, Angle3 &rotation)
    : CharCommand(TYPE_GENERATE, 4), m_position(position), m_rotation(rotation) {}

const char *GenerateCommand::GetName() const {
    return "Generate";
}

BindCommand::BindCommand(const boost::weak_ptr<CharInfo> &sender)
    : CharCommand(TYPE_BIND, 4), m_sender(sender) {}

const char *BindCommand::GetName() const {
    return "Bind";
}

ReleaseCommand::ReleaseCommand(const boost::weak_ptr<CharInfo> &sender)
    : CharCommand(TYPE_RELEASE, 4), m_sender(sender) {}

const char *ReleaseCommand::GetName() const {
    return "Release";
}

ScoreCommand::ScoreCommand(int darkScore, int normalScore, int heroScore, int darkGauge,
                           int heroGauge)
    : CharCommand(TYPE_SCORE, 4), m_darkScore(darkScore), m_normalScore(normalScore),
      m_heroScore(heroScore), m_darkGauge(darkGauge), m_heroGauge(heroGauge) {}

const char *ScoreCommand::GetName() const {
    return "Score";
}

SpringCommand::SpringCommand() : CharCommand(TYPE_SPRING, 4) {}

SpringCommand::~SpringCommand() {}

const char *SpringCommand::GetName() const {
    return "Spring";
}
