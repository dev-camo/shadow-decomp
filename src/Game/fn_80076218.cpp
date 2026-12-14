/* Game/fn_80076218.cpp (USA (GUPE8P) 0x80076218..0x800762C8): NPC factory dispatch by character
 * kind (1..12); returns an empty weak_ptr for 0 or any other value. */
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

boost::weak_ptr<CharInfo> fn_80076218(int character) {
    switch (character) {
    case 1:
        return fn_8020FAE4();
    case 2:
        return fn_8021262C();
    case 3:
        return fn_8020F2FC();
    case 4:
        return fn_802199A4();
    case 5:
        return fn_802174EC();
    case 6:
        return fn_80213AC4();
    case 7:
        return fn_80216154();
    case 8:
        return fn_80214DBC();
    case 9:
        return fn_802112C4();
    case 10:
        return fn_802187E4();
    case 11:
        return fn_802102C4();
    case 12:
        return fn_80210AD8();
    default:
        return boost::weak_ptr<CharInfo>();
    }
}
