/* NpcSpawn.cpp (file name inferred from the contents; USA (GUPE8P) 0x80076218..0x800762C8). */
#include "Game/Player/Npc/NpcSpawn.h"
#include "Game/Player/Npc/NpcAmy.h"
#include "Game/Player/Npc/NpcBee.h"
#include "Game/Player/Npc/NpcDoomsEye.h"
#include "Game/Player/Npc/NpcEggMonitor.h"
#include "Game/Player/Npc/NpcEspio.h"
#include "Game/Player/Npc/NpcKnuckles.h"
#include "Game/Player/Npc/NpcMaria.h"
#include "Game/Player/Npc/NpcOmega.h"
#include "Game/Player/Npc/NpcRouge.h"
#include "Game/Player/Npc/NpcSonic.h"
#include "Game/Player/Npc/NpcTails.h"
#include "Game/Player/Npc/NpcVector.h"
#include "Game/Common/CharacterId.h"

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
