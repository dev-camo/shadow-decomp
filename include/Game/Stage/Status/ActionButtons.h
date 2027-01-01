#ifndef GAME_STAGE_STATUS_ACTIONBUTTONS_H
#define GAME_STAGE_STATUS_ACTIONBUTTONS_H

#include "Game/Vehicle/VehicleKind.h"
#include "Game/Weapon/WeaponKind.h"
#include "layout_check.h"

/* What the four buttons do now, and the weapon and the vehicle that TGiCommandWindow needs for the
 * icons of X and B (names inferred, see StageStatus.h). The stage status window of the E3 2005
 * prototype (G9SJ8P, 0x801C3FD4) prints the commands as "X:%s", "A:%s", "B:%s" and "Y:%s". The
 * enumerators are the texts that it has for the numbers (tables at 0x804223F0, 0x805BED54,
 * 0x80422440 and 0x80422488 there). It has none for the last value of X and the last two of B,
 * which are named after the commands for which Player::Control::UserInput sets them. In the PS2
 * release (SLUS-21261) each command is a byte. */
class ActionButtons {
  public:
    enum CommandX { COMMAND_X_NONE, COMMAND_X_WEAPON, COMMAND_X_VEHICLE, COMMAND_X_SLIDING };
    enum CommandA { COMMAND_A_NONE };
    enum CommandB {
        COMMAND_B_NONE,
        COMMAND_B_LIGHT_DASH,
        COMMAND_B_PICKUP,
        COMMAND_B_CAST,
        COMMAND_B_WEAPON_CHANGE,
        COMMAND_B_THROW,
        COMMAND_B_TURN_OVER,
        COMMAND_B_DARK_SPIN_DASH,
        COMMAND_B_SLIDING,
        COMMAND_B_SPIN_DASH,
        COMMAND_B_CANCEL,
        COMMAND_B_GET_ON_VEHICLE,
        COMMAND_B_CONTROL_VEHICLE
    };
    enum CommandY {
        COMMAND_Y_NONE,
        COMMAND_Y_CHAOS_BLAST,
        COMMAND_Y_CHAOS_CONTROL,
        COMMAND_Y_CAST
    };

    CommandY GetCommandY() const;
    CommandB GetCommandB() const;
    CommandX GetCommandX() const;
    void SetVehicleKind(Vehicle::Kind::Id kind);
    void SetWeaponKind(Weapon::Kind::Id kind);
    void SetWeaponType(int type);
    void SetCommandY(CommandY command);
    void SetCommandB(CommandB command);
    void SetCommandA(CommandA command);
    void SetCommandX(CommandX command);
    /* Clears everything but the command of Y. */
    void Reset();

    /* 0x00 */ CommandX m_commandX;
    /* 0x04 */ CommandA m_commandA;
    /* 0x08 */ CommandB m_commandB;
    /* 0x0C */ CommandY m_commandY;
    /* The type and the kind of the weapon that the player holds (Weapon::WeaponBase::GetType and
     * GetKind), or 0. The type picks the weapon icon. */
    /* 0x10 */ int m_weaponType;
    /* 0x14 */ Weapon::Kind::Id m_weaponKind;
    /* The kind of the vehicle that the player drives or can get on
     * (Vehicle::TVehicleBase::GetKind), or Vehicle::Kind::None. It picks the vehicle icon. */
    /* 0x18 */ Vehicle::Kind::Id m_vehicleKind;
};
CHECK_SIZEOF_GC(ActionButtons, 0x1C);

#endif
