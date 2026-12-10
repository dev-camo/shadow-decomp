#ifndef GAME_NPCESPIO_H
#define GAME_NPCESPIO_H

#include "boost/weak_ptr.hpp"

class CharInfo;

extern "C" {
/* Creates the Espio non-player character, registers it and returns its character info
 * (placeholder name; fn_80076218 calls it for character 8). The allocation is unchecked: when it
 * fails, the creation reads through a null pointer before the result could be tested. */
boost::weak_ptr<CharInfo> fn_80214DBC();
}

#endif
