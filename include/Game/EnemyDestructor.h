#ifndef GAME_ENEMYDESTRUCTOR_H
#define GAME_ENEMYDESTRUCTOR_H

#include "Game/Enemy.h"
#include "Game/Singleton.h"
#include "Game/fn_801A1FA0.h"

/* Matching workaround: Enemy::~Enemy is an inline defined outside include/Game/Enemy.h so
 * Enemy::fn_8019AD0C stays the key function emitting __vt__5Enemy and its RTTI in Game/Enemy.cpp,
 * without pulling Singleton.h/fn_801A1FA0.h into every Enemy.h consumer. Units that emit the
 * destructor's weak copy include this header: the DOL keeps BkSoldier's copy (USA (GUPE8P)
 * 0x8018E9B0), the first in link order. Revisit when Enemy.h consumers are updated together. */
inline Enemy::~Enemy() {
    Sonicteam::System::Singleton<Unk801A2AF4,
                                 Sonicteam::System::CreateStatic<Unk801A2AF4> >::Instance()
        ->fn_801A2968(field_0x28);
}

#endif
