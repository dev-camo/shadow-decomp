#ifndef GAME_COMMON_ATTACKCALLBACK_H
#define GAME_COMMON_ATTACKCALLBACK_H

#include "boost/function.hpp"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* The callback type of the attack objects (SonicteamUSA::System::CharaColli::CharaColliAttack,
 * defined in CharaColliAttack.h). Kept apart so that headers which only store callbacks do
 * not include the attack object's header: its member list's constructor is defined in the class
 * and emits the node pool's statics in every file that includes it. */
typedef boost::function1<void, SonicteamUSA::System::CharaColli::AttackCallbackParam &>
    AttackCallback;
CHECK_SIZEOF(AttackCallback, 0xC);

#endif
