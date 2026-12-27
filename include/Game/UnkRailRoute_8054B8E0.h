#ifndef GAME_UNKRAILROUTE_8054B8E0_H
#define GAME_UNKRAILROUTE_8054B8E0_H

#include <dolphin/types.h>
#include "layout_check.h"

/* A record of the route table lbl_8054B8E0[11] defined in EscapePlaneController.cpp (struct and
 * member names inferred). At construction, RailSwitch::SetRailSwitch indexes lbl_8054B8E0 with its
 * "route" parameter and shows itself switched on when switched is 1.
 * EscapePlaneController::Controller::OnCommand, on a SwitchCommand whose m_route is 0 to 10 while
 * m_pathControl is not null, toggles lbl_8054B8E0[route].switched between 0 and 1.
 * UnkPathCtrl_8025FE00::SetupPath passes switchedPath to SelectPathByNumber when switched is 1 and
 * defaultPath otherwise; NextRoute tests turnInPlace; and ResetRoutes (called by
 * UnkPathCtrl_8025FE00's constructor) clears switched across all eleven records.
 *
 * BKTankController.cpp (four records, m_route 0 to 3) and EggBalloonController.cpp (five records,
 * m_route 0 to 4; cleared in UnkPathCtrl_80274C84's constructor) each define their own static
 * s_routes tables of this type, toggle switched on SwitchCommand while m_pathControl is not null,
 * and select between defaultPath and switchedPath in the same way. */
struct UnkRailRoute_8054B8E0 {
    /* Path number selected when switched is not 1 (name inferred). */
    /* 0x0 */ s32 defaultPath;
    /* Path number selected when switched is 1 (name inferred). */
    /* 0x4 */ s32 switchedPath;
    /* 1 when switched, 0 otherwise; 4-byte word in both GameCube and PS2 (name inferred). */
    /* 0x8 */ s32 switched;
    /* Holds 0 for the two routes whose path numbers differ ({4, 3} and {8, 9}) and 1 for all
     * others; neither the GameCube, PS2 nor Xbox releases read it. */
    /* 0xC */ u8 field_0xC;
    /* When true, EscapePlaneController's UnkPathCtrl_8025FE00::NextRoute sets flag 1 to turn in
     * place towards the new path's start yaw instead of snapping immediately (name inferred). */
    /* 0xD */ bool turnInPlace;
};
/* This layout uses 2 bytes of tail padding from s32's 4-byte alignment. */
CHECK_SIZEOF(UnkRailRoute_8054B8E0, 0x10);

extern UnkRailRoute_8054B8E0 lbl_8054B8E0[11];

#endif
