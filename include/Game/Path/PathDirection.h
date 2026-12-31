#ifndef GAME_PATH_PATHDIRECTION_H
#define GAME_PATH_PATHDIRECTION_H

/* Which way to go along a path, seen from the PathCtrl's own direction of travel. That leads from
 * the first point to the last one until a joint turns it round (PathCtrl::m_reversed). The type and
 * the names are inferred: the PS2 release (SLUS-21261) loads the value as a signed byte in all five
 * classes that store it, for example in Player::PathImpl (0x3ADF18), as it does with enumerations,
 * and the bool that goes to the same function as an unsigned one (0x3ADF3C). */
enum PathDirection {
    PATH_DIRECTION_FORWARD, /* on in the direction of travel */
    PATH_DIRECTION_BACKWARD /* against it */
};

#endif
