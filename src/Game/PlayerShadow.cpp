#include "Game/PlayerShadow.h"

#include "Game/MetersToUnits.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerCharaColliMove.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerController.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerInput.h"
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
    player->m_self = player;
    player->Initialize();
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

void PlayerShadow::Initialize() {
    boost::shared_ptr<PlayerBase> selfBase = m_self.lock();
    boost::shared_ptr<Player> selfPlayer = boost::dynamic_pointer_cast<Player>(selfBase);

    m_watchTask = CreatePlayerWatch(TaskManager::Instance()->GetTaskRoot(7), selfPlayer);
    m_rootTask = new Task(TaskManager::Instance()->GetTaskRoot(0xD));
    m_rootTask->m_name = "Shadow";

    CreatePlayerWaitTask(m_watchTask, m_self);
    PlayerBase::Initialize();

    m_target = fn_800B66A0(selfBase);
    new Controller(m_watchTask, selfBase);

    int charResKey = GetResourceKey();
    int commonResKey = CharacterResourceManagerSingleton::Instance()->GetResourceKey(
        CharacterResourceManager::KIND_SHADOW);

    CharaColliMove::Create(m_rootTask, selfBase);
    Shadow::CreateExecuter(m_rootTask, selfBase);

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

    fn_800B10CC(m_rootTask, selfBase, resources);
    new Attack(m_rootTask, selfBase);
    Shadow::ShadowWeapon::Create(m_rootTask, selfBase);
    new Effect(m_rootTask, selfBase);
    Shadow::Sound::Create(m_rootTask, selfBase);

    m_charaColli = new PlayerCharaColli(selfBase);
    m_controller->SetFactory(Shadow::CreateControlFactory(selfBase));
    m_executer->SetFactory(Shadow::CreateBehaviorFactory(selfBase));
    m_controller->ChangeControl(Control::InitializeArgs(Control::Type::UserInput));

    boost::weak_ptr<CharInfo> option = m_options->GetOption(PlayerOptions::OPTION_EXTERNAL);
    m_motion->GetNode(PlayerMotion::NODE_LEFT_HAND);

    switch (m_character) {
    case CHARACTER_2P_GUN_PINK:
    case CHARACTER_2P_GUN_BLUE:
        m_weapon->fn_800ADDD8(fn_8034FED4(option, m_self), 999);
        m_status.Set(PlayerStatus::WeaponLocked);
        SetUnlimitedBullet(true);
        break;
    case CHARACTER_2P_CANNON_ORANGE:
    case CHARACTER_2P_CANNON_GREEN:
        m_weapon->fn_800ADDD8(fn_8034FD14(option, m_self), 999);
        m_status.Set(PlayerStatus::WeaponLocked);
        SetUnlimitedBullet(true);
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
    player->GetInput()->SetUser(playerIdx);
    PlayerManager::Instance()->Register(player);
    switch (playerIdx) {
    case 0:
        g_player1Id = player->m_playerId;
        break;
    case 1:
        g_player2Id = player->m_playerId;
        break;
    }
}
