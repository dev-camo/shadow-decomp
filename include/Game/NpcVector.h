#ifndef GAME_NPCVECTOR_H
#define GAME_NPCVECTOR_H

#include "boost/weak_ptr.hpp"

class CharInfo;

extern "C" {
/* Creates the Vector non-player character, registers it and returns its character info
 * (placeholder name; fn_80076218 calls it for character 7). The allocation is unchecked: when it
 * fails, the creation reads through a null pointer before the result could be tested. */
boost::weak_ptr<CharInfo> fn_80216154();
}

#endif
