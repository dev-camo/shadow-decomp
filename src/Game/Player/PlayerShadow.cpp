/* Player::PlayerShadow (class name from RTTI). File name inferred from the class. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerShadow.h"
#include "Game/Common/CharacterFile.h"

#include "Game/Math/MetersToUnits.h"
#include "Game/Player/PlayerAttack.h"
#include "Game/Player/PlayerBehavior.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerCharaColliMove.h"
#include "Game/Player/PlayerControl.h"
#include "Game/Player/PlayerController.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerInput.h"
#include "Game/Player/PlayerManage.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerOption.h"
#include "Game/Player/PlayerShadowBehavior.h"
#include "Game/Player/PlayerShadowControl.h"
#include "Game/Player/PlayerShadowExecuter.h"
#include "Game/Player/PlayerShadowMotion.h"
#include "Game/Player/PlayerShadowSound.h"
#include "Game/Player/PlayerShadowTarget.h"
#include "Game/Player/PlayerShadowWeapon.h"
#include "Game/Player/PlayerWatch.h"
#include "Game/Player/PlayerWeaponBase.h"
#include "Game/System/Task.h"
#include "Game/GameState/GameState.h"
#include "Game/Common/CharacterResourceManager.h"
#include "Game/Vehicle/VehicleArrow.h"
#include "Game/Weapon/WeaponCannonBase.h"
#include "Game/Weapon/WeaponGunBase.h"
#include "Game/Common/CharacterTable.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace {

/* The radius of Shadow's collision sphere (name inferred). */
const float s_radius = MetersToUnits(0.5f);

} // namespace

namespace Player {

boost::shared_ptr<Player> PlayerShadow::Create(CharacterId character) {
    boost::shared_ptr<Player> player = boost::shared_ptr<Player>(new PlayerShadow(character));
    player->m_self = player;
    player->Initialize();
    return player;
}

PlayerShadow::PlayerShadow(CharacterId character) : Player(character, GetCharacterName(character)) {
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
    resources.motions = Shadow::ResourceFile(commonResKey, ShadowFile::SHADOW_MTP);
    resources.bones = Shadow::ResourceFile(commonResKey, ShadowFile::SH_BON);

    /* The files of the character's own archive. "mabuta" is Japanese for eyelid: these are the
     * frames of the eyelids. */
    switch (m_character) {
    case CHARACTER_2P_YELLOW:
        resources.body = Shadow::ResourceFile(charResKey, Shadow2PYellowFile::SW2PY_DFF);
        resources.hands[Shadow::HAND_MODEL_LEFT] =
            Shadow::ResourceFile(charResKey, Shadow2PYellowFile::SW2PY_HAND_L_DFF);
        resources.hands[Shadow::HAND_MODEL_RIGHT] =
            Shadow::ResourceFile(charResKey, Shadow2PYellowFile::SW2PY_HAND_R_DFF);
        resources.hands[Shadow::HAND_MODEL_GUN] =
            Shadow::ResourceFile(charResKey, Shadow2PYellowFile::SW2PY_HAND_GUN_DFF);
        resources.hands[Shadow::HAND_MODEL_SWORD] =
            Shadow::ResourceFile(charResKey, Shadow2PYellowFile::SW2PY_HAND_SWORD_DFF);
        resources.hands[Shadow::HAND_MODEL_BAR] =
            Shadow::ResourceFile(charResKey, Shadow2PYellowFile::SW2PY_HAND_BAR_DFF);
        resources.eyelids[1] =
            Shadow::ResourceFile(charResKey, Shadow2PYellowFile::SW2PY_MABUTA01_DFF);
        resources.eyelids[2] =
            Shadow::ResourceFile(charResKey, Shadow2PYellowFile::SW2PY_MABUTA02_DFF);
        resources.eyelids[3] =
            Shadow::ResourceFile(charResKey, Shadow2PYellowFile::SW2PY_MABUTA03_DFF);
        resources.eyelids[4] =
            Shadow::ResourceFile(charResKey, Shadow2PYellowFile::SW2PY_MABUTA04_DFF);
        break;
    case CHARACTER_2P_GUN_PINK:
        resources.body = Shadow::ResourceFile(charResKey, Shadow2PGunPinkFile::SWMTLP_DFF);
        resources.hands[Shadow::HAND_MODEL_RIGHT] =
            Shadow::ResourceFile(charResKey, Shadow2PGunPinkFile::SWMTLPRTE_DFF);
        resources.eyes[0] = Shadow::ResourceFile(charResKey, Shadow2PGunPinkFile::SWMTLPEYEL_DFF);
        resources.eyes[1] = Shadow::ResourceFile(charResKey, Shadow2PGunPinkFile::SWMTLPEYER_DFF);
        resources.bones = Shadow::ResourceFile(charResKey, Shadow2PGunPinkFile::SWMTLP_BON);
        break;
    case CHARACTER_2P_GUN_BLUE:
        resources.body = Shadow::ResourceFile(charResKey, Shadow2PGunBlueFile::SWMTLB_DFF);
        resources.hands[Shadow::HAND_MODEL_RIGHT] =
            Shadow::ResourceFile(charResKey, Shadow2PGunBlueFile::SWMTLBRTE_DFF);
        resources.eyes[0] = Shadow::ResourceFile(charResKey, Shadow2PGunBlueFile::SWMTLBEYEL_DFF);
        resources.eyes[1] = Shadow::ResourceFile(charResKey, Shadow2PGunBlueFile::SWMTLBEYER_DFF);
        resources.bones = Shadow::ResourceFile(charResKey, Shadow2PGunBlueFile::SWMTLB_BON);
        break;
    case CHARACTER_2P_CANNON_ORANGE:
        resources.body = Shadow::ResourceFile(charResKey, Shadow2PCannonOrangeFile::SWCNNO_DFF);
        resources.hands[Shadow::HAND_MODEL_RIGHT] =
            Shadow::ResourceFile(charResKey, Shadow2PCannonOrangeFile::SWCNNORTE_DFF);
        resources.eyes[0] =
            Shadow::ResourceFile(charResKey, Shadow2PCannonOrangeFile::SWCNNOEYEL_DFF);
        resources.eyes[1] =
            Shadow::ResourceFile(charResKey, Shadow2PCannonOrangeFile::SWCNNOEYER_DFF);
        resources.bones = Shadow::ResourceFile(charResKey, Shadow2PCannonOrangeFile::SWCNNO_BON);
        break;
    case CHARACTER_2P_CANNON_GREEN:
        resources.body = Shadow::ResourceFile(charResKey, Shadow2PCannonGreenFile::SWCNNG_DFF);
        resources.hands[Shadow::HAND_MODEL_RIGHT] =
            Shadow::ResourceFile(charResKey, Shadow2PCannonGreenFile::SWCNNGRTE_DFF);
        resources.eyes[0] =
            Shadow::ResourceFile(charResKey, Shadow2PCannonGreenFile::SWCNNGEYEL_DFF);
        resources.eyes[1] =
            Shadow::ResourceFile(charResKey, Shadow2PCannonGreenFile::SWCNNGEYER_DFF);
        resources.bones = Shadow::ResourceFile(charResKey, Shadow2PCannonGreenFile::SWCNNG_BON);
        break;
    default:
        resources.body = Shadow::ResourceFile(charResKey, ShadowFile::SHADOW_BODY_DFF);
        resources.hands[Shadow::HAND_MODEL_LEFT] =
            Shadow::ResourceFile(charResKey, ShadowFile::SHADOW_HAND_L_DFF);
        resources.hands[Shadow::HAND_MODEL_RIGHT] =
            Shadow::ResourceFile(charResKey, ShadowFile::SHADOW_HAND_R_DFF);
        resources.hands[Shadow::HAND_MODEL_GUN] =
            Shadow::ResourceFile(charResKey, ShadowFile::SHADOW_HAND_GUN_DFF);
        resources.hands[Shadow::HAND_MODEL_SWORD] =
            Shadow::ResourceFile(charResKey, ShadowFile::SHADOW_HAND_SWORD_DFF);
        resources.hands[Shadow::HAND_MODEL_BAR] =
            Shadow::ResourceFile(charResKey, ShadowFile::SHADOW_HAND_BAR_DFF);
        resources.eyes[0] = Shadow::ResourceFile(charResKey, ShadowFile::SHADOW_EYE_L_DFF);
        resources.eyes[1] = Shadow::ResourceFile(charResKey, ShadowFile::SHADOW_EYE_R_DFF);
        resources.eyelids[1] = Shadow::ResourceFile(charResKey, ShadowFile::SHADOW_MABUTA01_DFF);
        resources.eyelids[2] = Shadow::ResourceFile(charResKey, ShadowFile::SHADOW_MABUTA02_DFF);
        resources.eyelids[3] = Shadow::ResourceFile(charResKey, ShadowFile::SHADOW_MABUTA03_DFF);
        resources.eyelids[4] = Shadow::ResourceFile(charResKey, ShadowFile::SHADOW_MABUTA04_DFF);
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

void AddRefResources(CharacterId character) {
    CharacterResourceManagerSingleton::Instance()->AddRef(CharacterResourceManager::KIND_SHADOW);
    CharacterResourceManager::Kind kind =
        CharacterResourceManagerSingleton::Instance()->GetKind(character);
    CharacterResourceManagerSingleton::Instance()->AddRef(kind);
}

void ReleaseResources(CharacterId character) {
    CharacterResourceManagerSingleton::Instance()->Release(CharacterResourceManager::KIND_SHADOW);
    CharacterResourceManager::Kind kind =
        CharacterResourceManagerSingleton::Instance()->GetKind(character);
    CharacterResourceManagerSingleton::Instance()->Release(kind);
}

void Spawn(CharacterId character, int user, int) {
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
