/* Game/NpcSpawn.cpp (file name inferred from the contents; USA (GUPE8P) 0x80076218..0x800762C8). */
#include "Game/NpcSpawn.h"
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

namespace Player {
namespace Npc {

boost::weak_ptr<CharInfo> Spawn(int character) {
    switch (character) {
    case CHARACTER_SONIC:
        return Sonic::Spawn();
    case CHARACTER_TAILS:
        return Tails::Spawn();
    case CHARACTER_KNUCKLES:
        return Knuckles::Spawn();
    case CHARACTER_AMY:
        return Amy::Spawn();
    case CHARACTER_ROUGE:
        return Rouge::Spawn();
    case CHARACTER_OMEGA:
        return Omega::Spawn();
    case CHARACTER_VECTOR:
        return Vector::Spawn();
    case CHARACTER_ESPIO:
        return Espio::Spawn();
    case CHARACTER_MARIA:
        return Maria::Spawn();
    case CHARACTER_CHARMY:
        return Bee::Spawn();
    case CHARACTER_EGG_MONITOR:
        return EggMonitor::Spawn();
    case CHARACTER_DOOMS_EYE:
        return DoomsEye::Spawn();
    default:
        return boost::weak_ptr<CharInfo>();
    }
}

} // namespace Npc
} // namespace Player
