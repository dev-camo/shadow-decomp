/* Game/fn_80076218.cpp (USA (GUPE8P) 0x80076218..0x800762C8): NPC factory dispatch by character
 * (CHARACTER_SONIC to CHARACTER_DOOMS_EYE); returns an empty weak_ptr for any other value. */
#include "Game/fn_80076218.h"
#include "Game/NpcAmy.h"
#include "Game/NpcBee.h"
#include "Game/NpcDoomsEye.h"
#include "Game/NpcEggMonitor.h"
#include "Game/NpcEspio.h"
#include "Game/NpcKnuckles.h"
#include "Game/NpcMaria.h"
#include "Game/NpcOmega.h"
#include "Game/NpcRouge.h"
#include "Game/NpcSonic.h"
#include "Game/NpcTails.h"
#include "Game/NpcVector.h"
#include "Game/UnkCharacterId.h"

boost::weak_ptr<CharInfo> fn_80076218(int character) {
    switch (character) {
    case CHARACTER_SONIC:
        return fn_8020FAE4();
    case CHARACTER_TAILS:
        return fn_8021262C();
    case CHARACTER_KNUCKLES:
        return fn_8020F2FC();
    case CHARACTER_AMY:
        return fn_802199A4();
    case CHARACTER_ROUGE:
        return fn_802174EC();
    case CHARACTER_OMEGA:
        return fn_80213AC4();
    case CHARACTER_VECTOR:
        return fn_80216154();
    case CHARACTER_ESPIO:
        return fn_80214DBC();
    case CHARACTER_MARIA:
        return fn_802112C4();
    case CHARACTER_CHARMY:
        return fn_802187E4();
    case CHARACTER_EGG_MONITOR:
        return fn_802102C4();
    case CHARACTER_DOOMS_EYE:
        return fn_80210AD8();
    default:
        return boost::weak_ptr<CharInfo>();
    }
}
