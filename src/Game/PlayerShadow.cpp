/* Player::PlayerShadow (class name from RTTI). File name inferred from the class. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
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
#include "Game/CharacterTable.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace {

/* The radius of Shadow's collision sphere (name inferred). */
const float s_radius = MetersToUnits(0.5f);

} // namespace

namespace Player {

boost::shared_ptr<Player> PlayerShadow::Create(UnkCharacterId character) {
    boost::shared_ptr<Player> player = boost::shared_ptr<Player>(new PlayerShadow(character));
    player->m_self = player;
    player->Initialize();
    return player;
}

PlayerShadow::PlayerShadow(UnkCharacterId character)
    : Player(character, GetCharacterName(character)) {
    Shadow::AddRefResources(character);
    SetRadius(s_radius);
    m_frameTime = &g_gameState.frameTime.play;
    VehicleArrow::Initialize();
}

PlayerShadow::~PlayerShadow() {
    VehicleArrow::Finalize();
    Shadow::ReleaseResources(m_character);
}

void PlayerShadow::Initialize() {
    boost::shared_ptr<PlayerBase> selfBase = m_self.lock();
    boost::shared_ptr<Player> selfPlayer = boost::dynamic_pointer_cast<Player>(selfBase);

    m_watchTask =
        CreatePlayerWatch(TaskManager::Instance()->GetTaskRoot(TaskRoot::Controller), selfPlayer);
    m_rootTask = new Task(TaskManager::Instance()->GetTaskRoot(TaskRoot::Player));
    m_rootTask->m_name = "Shadow";

    CreatePlayerWaitTask(m_watchTask, m_self);
    PlayerBase::Initialize();

    m_target = Shadow::CreateTarget(selfBase);
    new Controller(m_watchTask, selfBase);

    int charResKey = GetResourceKey();
    int commonResKey = CharacterResourceManagerSingleton::Instance()->GetResourceKey(
        CharacterResourceManager::KIND_SHADOW);

    CharaColliMove::Create(m_rootTask, selfBase);
    Shadow::CreateExecuter(m_rootTask, selfBase);

    Shadow::MotionResources resources;
    resources.motions = Shadow::ResourceFile(commonResKey, 27); /* SHADOW.MTP */
    resources.bones = Shadow::ResourceFile(commonResKey, 26);   /* SH.BON */

    /* The files of the character's archive, whose numbers start at 2. Those of Shadow are called
     * SHADOW_BODY.DFF, SHADOW_HAND_L.DFF, SHADOW_EYE_L.DFF, SHADOW_MABUTA01.DFF (a frame of the
     * eyelids) and so on, and those of the others similarly. */
    switch (m_character) {
    case CHARACTER_2P_YELLOW:
        resources.body = Shadow::ResourceFile(charResKey, 2);
        resources.hands[Shadow::HAND_MODEL_LEFT] = Shadow::ResourceFile(charResKey, 5);
        resources.hands[Shadow::HAND_MODEL_RIGHT] = Shadow::ResourceFile(charResKey, 6);
        resources.hands[Shadow::HAND_MODEL_GUN] = Shadow::ResourceFile(charResKey, 4);
        resources.hands[Shadow::HAND_MODEL_SWORD] = Shadow::ResourceFile(charResKey, 7);
        resources.hands[Shadow::HAND_MODEL_BAR] = Shadow::ResourceFile(charResKey, 3);
        resources.eyelids[1] = Shadow::ResourceFile(charResKey, 8);
        resources.eyelids[2] = Shadow::ResourceFile(charResKey, 9);
        resources.eyelids[3] = Shadow::ResourceFile(charResKey, 10);
        resources.eyelids[4] = Shadow::ResourceFile(charResKey, 11);
        break;
    case CHARACTER_2P_GUN_PINK:
        resources.body = Shadow::ResourceFile(charResKey, 4);
        resources.hands[Shadow::HAND_MODEL_RIGHT] = Shadow::ResourceFile(charResKey, 10);
        resources.eyes[0] = Shadow::ResourceFile(charResKey, 6);
        resources.eyes[1] = Shadow::ResourceFile(charResKey, 7);
        resources.bones = Shadow::ResourceFile(charResKey, 2);
        break;
    case CHARACTER_2P_GUN_BLUE:
        resources.body = Shadow::ResourceFile(charResKey, 4);
        resources.hands[Shadow::HAND_MODEL_RIGHT] = Shadow::ResourceFile(charResKey, 10);
        resources.eyes[0] = Shadow::ResourceFile(charResKey, 6);
        resources.eyes[1] = Shadow::ResourceFile(charResKey, 7);
        resources.bones = Shadow::ResourceFile(charResKey, 2);
        break;
    case CHARACTER_2P_CANNON_ORANGE:
        resources.body = Shadow::ResourceFile(charResKey, 4);
        resources.hands[Shadow::HAND_MODEL_RIGHT] = Shadow::ResourceFile(charResKey, 9);
        resources.eyes[0] = Shadow::ResourceFile(charResKey, 6);
        resources.eyes[1] = Shadow::ResourceFile(charResKey, 7);
        resources.bones = Shadow::ResourceFile(charResKey, 2);
        break;
    case CHARACTER_2P_CANNON_GREEN:
        resources.body = Shadow::ResourceFile(charResKey, 4);
        resources.hands[Shadow::HAND_MODEL_RIGHT] = Shadow::ResourceFile(charResKey, 9);
        resources.eyes[0] = Shadow::ResourceFile(charResKey, 6);
        resources.eyes[1] = Shadow::ResourceFile(charResKey, 7);
        resources.bones = Shadow::ResourceFile(charResKey, 2);
        break;
    default:
        resources.body = Shadow::ResourceFile(charResKey, 9);
        resources.hands[Shadow::HAND_MODEL_LEFT] = Shadow::ResourceFile(charResKey, 16);
        resources.hands[Shadow::HAND_MODEL_RIGHT] = Shadow::ResourceFile(charResKey, 17);
        resources.hands[Shadow::HAND_MODEL_GUN] = Shadow::ResourceFile(charResKey, 15);
        resources.hands[Shadow::HAND_MODEL_SWORD] = Shadow::ResourceFile(charResKey, 18);
        resources.hands[Shadow::HAND_MODEL_BAR] = Shadow::ResourceFile(charResKey, 14);
        resources.eyes[0] = Shadow::ResourceFile(charResKey, 10);
        resources.eyes[1] = Shadow::ResourceFile(charResKey, 11);
        resources.eyelids[1] = Shadow::ResourceFile(charResKey, 19);
        resources.eyelids[2] = Shadow::ResourceFile(charResKey, 20);
        resources.eyelids[3] = Shadow::ResourceFile(charResKey, 21);
        resources.eyelids[4] = Shadow::ResourceFile(charResKey, 22);
        break;
    }

    Shadow::CreateMotion(m_rootTask, selfBase, resources);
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
        m_weapon->AddWeapon(CreateEmbeddedAutoRifle(option, m_self), 999);
        m_status.Set(PlayerStatus::WeaponLocked);
        SetUnlimitedBullet(true);
        break;
    case CHARACTER_2P_CANNON_ORANGE:
    case CHARACTER_2P_CANNON_GREEN:
        m_weapon->AddWeapon(CreateEmbeddedBazooka(option, m_self), 999);
        m_status.Set(PlayerStatus::WeaponLocked);
        SetUnlimitedBullet(true);
        break;
    }
}

namespace Shadow {

void AddRefResources(UnkCharacterId character) {
    CharacterResourceManagerSingleton::Instance()->AddRef(CharacterResourceManager::KIND_SHADOW);
    CharacterResourceManagerSingleton::Instance()->AddRef(
        CharacterResourceManagerSingleton::Instance()->GetKind(character));
}

void ReleaseResources(UnkCharacterId character) {
    CharacterResourceManagerSingleton::Instance()->Release(CharacterResourceManager::KIND_SHADOW);
    CharacterResourceManagerSingleton::Instance()->Release(
        CharacterResourceManagerSingleton::Instance()->GetKind(character));
}

void Spawn(UnkCharacterId character, int user, int) {
    boost::shared_ptr<Player> player = PlayerShadow::Create(character);
    player->SetUserID(user);
    player->GetInput()->SetUser(user);
    PlayerManager::Instance()->Register(player);
    switch (user) {
    case 0:
        g_player1Id = player->m_playerId;
        break;
    case 1:
        g_player2Id = player->m_playerId;
        break;
    }
}

} // namespace Shadow
} // namespace Player
