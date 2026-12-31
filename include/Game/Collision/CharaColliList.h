#ifndef GAME_COLLISION_CHARACOLLILIST_H
#define GAME_COLLISION_CHARACOLLILIST_H

#include "boost/shared_ptr.hpp"
#include <list>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* The collisions that a move or a test passes through (name inferred). */
typedef std::list<boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> >
    CharaColliList;
CHECK_SIZEOF(CharaColliList, 0xC);

#endif
