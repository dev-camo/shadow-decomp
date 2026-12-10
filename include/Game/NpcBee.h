#ifndef GAME_NPCBEE_H
#define GAME_NPCBEE_H

#include "boost/weak_ptr.hpp"

class CharInfo;

extern "C" {
/* Creates the Bee non-player character, registers it and returns its character info
 * (placeholder name; fn_80076218 calls it for character 10). The allocation is unchecked: when it
 * fails, the creation reads through a null pointer before the result could be tested. */
boost::weak_ptr<CharInfo> fn_802187E4();
}

#endif
