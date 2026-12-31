#ifndef GAME_BOSS_DIABLON_DIABLONCOMMAND_H
#define GAME_BOSS_DIABLON_DIABLONCOMMAND_H

#include "Game/Common/CharCommand.h"
#include "layout_check.h"

namespace Boss {
namespace Diablon {

/* Boss::Diablon::ToUnderCommand (class name from RTTI, with CharCommand as its only base): the
 * command that the boss sends to its partner, Boss Sonic, at Behavior::Event's EVENT_TO_UNDER. The
 * partner then chooses the goals of its movement in another way (BossSonicWork::FLAG_TO_UNDER). The
 * vtable (0x805585E0) replaces only the destructor. Both members are inline, which places the
 * vtable and its RTTI after those of boost::bad_weak_ptr in .data and .sdata of
 * DiablonBehaviorEvent.cpp, as in the original. The name of this header is inferred. */
class ToUnderCommand : public CharCommand {
  public:
    enum Type { TYPE_TO_UNDER = 0x501 };

    ToUnderCommand() : CharCommand(TYPE_TO_UNDER, 4) {}
    virtual ~ToUnderCommand() {}
};
CHECK_SIZEOF(ToUnderCommand, 0x14);

} // namespace Diablon
} // namespace Boss

#endif
