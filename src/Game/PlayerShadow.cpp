#include "Game/PlayerShadow.h"

#include "Game/MetersToUnits.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerCharaColliMove.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerController.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerManage.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerOption.h"
#include "Game/PlayerShadowBehavior.h"
#include "Game/PlayerShadowControl.h"
#include "Game/PlayerShadowExecuter.h"
#include "Game/PlayerShadowMotion.h"
#include "Game/PlayerShadowSound.h"
#include "Game/PlayerShadowTarget.h"
#include "Game/PlayerShadowWeapon.h"
#include "Game/PlayerWatch.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/Task.h"
#include "Game/GameState.h"
#include "Game/CharacterResourceManager.h"
#include "Game/VehicleArrow.h"
#include "Game/WeaponCannonBase.h"
#include "Game/WeaponGunBase.h"
#include "Game/fn_802285A0.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace {

/* The radius of Shadow's collision sphere (name inferred). */
const float s_radius = MetersToUnits(0.5f);

} // namespace

namespace Player {

boost::shared_ptr<Player> PlayerShadow::Create(UnkCharacterId charId) {
    boost::shared_ptr<Player> player = boost::shared_ptr<Player>(new PlayerShadow(charId));
    player->field_0x260 = player;
    player->fn_80079AB0();
    return player;
}

PlayerShadow::PlayerShadow(UnkCharacterId charId) : Player(charId, fn_802285D4(charId)) {
    fn_800AD3A8(charId);
    SetRadius(s_radius);
    field_0x60 = &g_gameState.frameTime.playFrameTime;
    VehicleArrow::Initialize();
}

PlayerShadow::~PlayerShadow() {
    VehicleArrow::Finalize();
    fn_800AD358(m_character);
}

void PlayerShadow::fn_80079AB0() {
    boost::shared_ptr<PlayerBase> selfBase = field_0x260.lock();
    boost::shared_ptr<Player> selfPlayer = boost::dynamic_pointer_cast<Player>(selfBase);

    field_0x268 = fn_800B8360(TaskManager::Instance()->GetTaskRoot(7), selfPlayer);
    field_0x26C = new Task(TaskManager::Instance()->GetTaskRoot(0xD));
    field_0x26C->m_name = "Shadow";

    fn_800B8310(field_0x268, field_0x260);
    PlayerBase::fn_80079AB0();

    field_0x24C = fn_800B66A0(selfBase);
    new Controller(field_0x268, selfBase);

    int charResKey = fn_80078C4C();
    int commonResKey = CharacterResourceManagerSingleton::Instance()->GetResourceKey(
        CharacterResourceManager::KIND_SHADOW);

    fn_80094088(field_0x26C, selfBase);
    fn_800AF1D4(field_0x26C, selfBase);

    Shadow::UnkMotionResources_800B0D3C resources;
    resources.field_0x68 = Shadow::UnkResourceKey_800B0D3C(commonResKey, 0x1B);
    resources.field_0x70 = Shadow::UnkResourceKey_800B0D3C(commonResKey, 0x1A);

    switch (m_character) {
    case CHARACTER_2P_YELLOW:
        resources.field_0x0 = Shadow::UnkResourceKey_800B0D3C(charResKey, 2);
        resources.field_0x8[0] = Shadow::UnkResourceKey_800B0D3C(charResKey, 5);
        resources.field_0x8[1] = Shadow::UnkResourceKey_800B0D3C(charResKey, 6);
        resources.field_0x8[2] = Shadow::UnkResourceKey_800B0D3C(charResKey, 4);
        resources.field_0x8[3] = Shadow::UnkResourceKey_800B0D3C(charResKey, 7);
        resources.field_0x8[4] = Shadow::UnkResourceKey_800B0D3C(charResKey, 3);
        resources.field_0x30[1] = Shadow::UnkResourceKey_800B0D3C(charResKey, 8);
        resources.field_0x30[2] = Shadow::UnkResourceKey_800B0D3C(charResKey, 9);
        resources.field_0x30[3] = Shadow::UnkResourceKey_800B0D3C(charResKey, 0xA);
        resources.field_0x30[4] = Shadow::UnkResourceKey_800B0D3C(charResKey, 0xB);
        break;
    case CHARACTER_2P_GUN_PINK:
        resources.field_0x0 = Shadow::UnkResourceKey_800B0D3C(charResKey, 4);
        resources.field_0x8[1] = Shadow::UnkResourceKey_800B0D3C(charResKey, 0xA);
        resources.field_0x58[0] = Shadow::UnkResourceKey_800B0D3C(charResKey, 6);
        resources.field_0x58[1] = Shadow::UnkResourceKey_800B0D3C(charResKey, 7);
        resources.field_0x70 = Shadow::UnkResourceKey_800B0D3C(charResKey, 2);
        break;
    case CHARACTER_2P_GUN_BLUE:
        resources.field_0x0 = Shadow::UnkResourceKey_800B0D3C(charResKey, 4);
        resources.field_0x8[1] = Shadow::UnkResourceKey_800B0D3C(charResKey, 0xA);
        resources.field_0x58[0] = Shadow::UnkResourceKey_800B0D3C(charResKey, 6);
        resources.field_0x58[1] = Shadow::UnkResourceKey_800B0D3C(charResKey, 7);
        resources.field_0x70 = Shadow::UnkResourceKey_800B0D3C(charResKey, 2);
        break;
    case CHARACTER_2P_CANNON_ORANGE:
        resources.field_0x0 = Shadow::UnkResourceKey_800B0D3C(charResKey, 4);
        resources.field_0x8[1] = Shadow::UnkResourceKey_800B0D3C(charResKey, 9);
        resources.field_0x58[0] = Shadow::UnkResourceKey_800B0D3C(charResKey, 6);
        resources.field_0x58[1] = Shadow::UnkResourceKey_800B0D3C(charResKey, 7);
        resources.field_0x70 = Shadow::UnkResourceKey_800B0D3C(charResKey, 2);
        break;
    case CHARACTER_2P_CANNON_GREEN:
        resources.field_0x0 = Shadow::UnkResourceKey_800B0D3C(charResKey, 4);
        resources.field_0x8[1] = Shadow::UnkResourceKey_800B0D3C(charResKey, 9);
        resources.field_0x58[0] = Shadow::UnkResourceKey_800B0D3C(charResKey, 6);
        resources.field_0x58[1] = Shadow::UnkResourceKey_800B0D3C(charResKey, 7);
        resources.field_0x70 = Shadow::UnkResourceKey_800B0D3C(charResKey, 2);
        break;
    default:
        resources.field_0x0 = Shadow::UnkResourceKey_800B0D3C(charResKey, 9);
        resources.field_0x8[0] = Shadow::UnkResourceKey_800B0D3C(charResKey, 0x10);
        resources.field_0x8[1] = Shadow::UnkResourceKey_800B0D3C(charResKey, 0x11);
        resources.field_0x8[2] = Shadow::UnkResourceKey_800B0D3C(charResKey, 0xF);
        resources.field_0x8[3] = Shadow::UnkResourceKey_800B0D3C(charResKey, 0x12);
        resources.field_0x8[4] = Shadow::UnkResourceKey_800B0D3C(charResKey, 0xE);
        resources.field_0x58[0] = Shadow::UnkResourceKey_800B0D3C(charResKey, 0xA);
        resources.field_0x58[1] = Shadow::UnkResourceKey_800B0D3C(charResKey, 0xB);
        resources.field_0x30[1] = Shadow::UnkResourceKey_800B0D3C(charResKey, 0x13);
        resources.field_0x30[2] = Shadow::UnkResourceKey_800B0D3C(charResKey, 0x14);
        resources.field_0x30[3] = Shadow::UnkResourceKey_800B0D3C(charResKey, 0x15);
        resources.field_0x30[4] = Shadow::UnkResourceKey_800B0D3C(charResKey, 0x16);
        break;
    }

    fn_800B10CC(field_0x26C, selfBase, resources);
    new Attack(field_0x26C, selfBase);
    Shadow::ShadowWeapon::Create(field_0x26C, selfBase);
    new Effect(field_0x26C, selfBase);
    Shadow::Sound::Create(field_0x26C, selfBase);

    field_0x248 = new UnkObject_80095BD4(selfBase);
    field_0x224->fn_8009EBC8(Shadow::ShadowControl::Create(selfBase));
    field_0x22C->fn_800A8078(fn_800AE330(selfBase));
    field_0x224->fn_8009EBA4(Control::InitializeArgs(0));

    boost::weak_ptr<CharInfo> option = field_0x254->fn_800AADA4(1);
    field_0x230->fn_800AA760(5);

    switch (m_character) {
    case CHARACTER_2P_GUN_PINK:
    case CHARACTER_2P_GUN_BLUE:
        field_0x238->fn_800ADDD8(fn_8034FED4(option, field_0x260), 999);
        m_status.Set(PlayerStatus::WeaponLocked);
        fn_80079334(true);
        break;
    case CHARACTER_2P_CANNON_ORANGE:
    case CHARACTER_2P_CANNON_GREEN:
        field_0x238->fn_800ADDD8(fn_8034FD14(option, field_0x260), 999);
        m_status.Set(PlayerStatus::WeaponLocked);
        fn_80079334(true);
        break;
    }
}

} // namespace Player

extern "C" void fn_800AD3A8(UnkCharacterId charId) {
    CharacterResourceManagerSingleton::Instance()->AddRef(CharacterResourceManager::KIND_SHADOW);
    CharacterResourceManagerSingleton::Instance()->AddRef(
        CharacterResourceManagerSingleton::Instance()->GetKind(charId));
}

extern "C" void fn_800AD358(UnkCharacterId charId) {
    CharacterResourceManagerSingleton::Instance()->Release(CharacterResourceManager::KIND_SHADOW);
    CharacterResourceManagerSingleton::Instance()->Release(
        CharacterResourceManagerSingleton::Instance()->GetKind(charId));
}

extern "C" void fn_800AD298(UnkCharacterId charId, s32 playerIdx, s32 unk) {
    (void)unk;
    boost::shared_ptr<Player::Player> player = Player::PlayerShadow::Create(charId);
    player->fn_8007A4CC(playerIdx);
    player->GetInput()->fn_800A871C(playerIdx);
    PlayerManager::Instance()->Register(player);
    switch (playerIdx) {
    case 0:
        g_player1Id = player->field_0x298;
        break;
    case 1:
        g_player2Id = player->field_0x298;
        break;
    }
}
