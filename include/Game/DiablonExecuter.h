#ifndef GAME_DIABLONEXECUTER_H
#define GAME_DIABLONEXECUTER_H

#include "Game/Task.h"
#include "layout_check.h"

namespace Boss {
namespace Diablon {

/* Boss::Diablon::Executer (class name from RTTI, with Task as its only base): the task that the
 * behaviour functions fn_802D9E4C, fn_802D9E78 and fn_802D9ED8 work through. Its factory
 * allocates 0x30 bytes; the constructor (0x802DA1B0) stores a 0x40-byte object at 0x28 and stores
 * the task in the diablon's field_0x68. Only the size is declared here. */
class Executer : public Task {
  public:
    /* 0x28 */ u8 field_0x28[0x30 - 0x28];
};
CHECK_SIZEOF(Boss::Diablon::Executer, 0x30);

} // namespace Diablon
} // namespace Boss

#endif
