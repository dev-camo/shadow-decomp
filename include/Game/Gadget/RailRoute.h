#ifndef GAME_GADGET_RAILROUTE_H
#define GAME_GADGET_RAILROUTE_H

#include <dolphin/types.h>
#include "layout_check.h"

/* A record of the route table g_escapePlaneRoutes[11] defined in EscapePlaneController.cpp (struct,
 * table, and member names inferred). At construction, RailSwitch::SetRailSwitch indexes
 * g_escapePlaneRoutes with its "route" parameter and shows itself switched on when selectedPath is
 * PATH_SWITCHED. EscapePlaneController::Controller::OnCommand, on a SwitchCommand whose m_userData
 * is 0 to 10 while m_pathControl is not null, switches that route to its other path.
 * EscapePlaneController::PathControl::SetupPath passes the number of the selected path to
 * SelectPathByNumber; NextRoute tests turnInPlace; and ResetRoutes (called by
 * EscapePlaneController::PathControl's constructor) selects PATH_DEFAULT in all eleven records.
 *
 * BKTankController.cpp (four records, routes 0 to 3) and EggBalloonController.cpp (five records,
 * routes 0 to 4; reset in EggBalloonController::PathControl's constructor) each define their own
 * static s_routes tables of this type, switch a route on SwitchCommand while m_pathControl is not
 * null, and select between defaultPath and switchedPath in the same way. */
struct RailRoute {
    /* The path that a route uses (names inferred). It is an enumeration because the PS2 release
     * (SLUS-21261) narrows the value that a SwitchCommand stores to one byte (0x53F67C), although
     * selectedPath is a word there, too. */
    enum Path { PATH_DEFAULT = 0, PATH_SWITCHED = 1 };

    /* The number of the path PATH_DEFAULT (name inferred). */
    /* 0x0 */ s32 defaultPath;
    /* The number of the path PATH_SWITCHED (name inferred). */
    /* 0x4 */ s32 switchedPath;
    /* 0x8 */ s32 selectedPath; /* a Path (name inferred) */
    /* Holds 0 for the two routes whose path numbers differ ({4, 3} and {8, 9}) and 1 for all
     * others; neither the GameCube, PS2 nor Xbox releases read it. */
    /* 0xC */ u8 field_0xC;
    /* When true, EscapePlaneController::PathControl::NextRoute sets FLAG_TURNING to turn in place
     * towards the new path's start yaw instead of snapping immediately (name inferred). */
    /* 0xD */ bool turnInPlace;
};
/* This layout uses 2 bytes of tail padding from s32's 4-byte alignment. */
CHECK_SIZEOF(RailRoute, 0x10);

extern RailRoute g_escapePlaneRoutes[11];

#endif
