#ifndef GAME_CHARACOLLIMOVEARGS_H
#define GAME_CHARACOLLIMOVEARGS_H

#include "boost/function.hpp"
#include "layout_check.h"

/* The argument of the callbacks that Vehicle::CharaColliMove calls (type name from the type
 * strings of the callback binders, for example "boost::_bi::bind_t<void, boost::_mfi::mf1<void,
 * Vehicle::AirSaucer, CharaColliMoveArgs &>, ...>" at USA 0x804CD0D8). Its layout is not
 * mapped. */
struct CharaColliMoveArgs;

/* The callback that Vehicle::CharaColliMove::fn_80335264 stores (typedef name inferred). Its
 * destructor (USA 0x8007FC44) and assignment (0x80094738) are the instances of the function1
 * template, and Vehicle::AirSaucer passes one built from a bound member function to
 * Vehicle::TVehicleBase::fn_801B61DC (0x801B25CC). */
typedef boost::function1<void, CharaColliMoveArgs &> CharaColliMoveCallback;
CHECK_SIZEOF(CharaColliMoveCallback, 0xC);

#endif
