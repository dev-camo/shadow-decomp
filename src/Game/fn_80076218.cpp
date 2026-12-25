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
        return Player::Npc::Sonic::Spawn();
    case CHARACTER_TAILS:
        return Player::Npc::Tails::Spawn();
    case CHARACTER_KNUCKLES:
        return Player::Npc::Knuckles::Spawn();
    case CHARACTER_AMY:
        return Player::Npc::Amy::Spawn();
    case CHARACTER_ROUGE:
        return Player::Npc::Rouge::Spawn();
    case CHARACTER_OMEGA:
        return Player::Npc::Omega::Spawn();
    case CHARACTER_VECTOR:
        return Player::Npc::Vector::Spawn();
    case CHARACTER_ESPIO:
        return Player::Npc::Espio::Spawn();
    case CHARACTER_MARIA:
        return Player::Npc::Maria::Spawn();
    case CHARACTER_CHARMY:
        return Player::Npc::Bee::Spawn();
    case CHARACTER_EGG_MONITOR:
        return Player::Npc::EggMonitor::Spawn();
    case CHARACTER_DOOMS_EYE:
        return Player::Npc::DoomsEye::Spawn();
    default:
        return boost::weak_ptr<CharInfo>();
    }
}
