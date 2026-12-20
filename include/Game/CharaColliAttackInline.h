#ifndef GAME_CHARACOLLIATTACKINLINE_H
#define GAME_CHARACOLLIATTACKINLINE_H

#include "Game/CharaColliAttack.h"
#include "boost/function.hpp"

/* Matching workaround: UnkAttackCallback_8005A98C's three inline members are defined here rather
 * than in CharaColliAttack.h, and only the two units that call them include this header
 * (AttackImpl.cpp and fn_800C3ED4.cpp). In CharaColliAttack.h the bodies' boost::function
 * instantiations would renumber the anonymous @NNN literals of every other unit that includes it.
 * Revisit if another unit calls these members or the original header layout becomes known. */
inline bool UnkAttackCallback_8005A98C::IsEmpty() const {
    return field_0x0.empty();
}

inline void
UnkAttackCallback_8005A98C::Invoke(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    if (!field_0x0.empty()) {
        field_0x0(param);
    }
}

inline void UnkAttackCallback_8005A98C::Clear() {
    field_0x0.clear();
}

#endif
