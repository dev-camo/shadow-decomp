/* EggLastMech::EggLastMech (class name from RTTI; class described in EggLastMech.h): the
 * character info and logic of the boss that the gadget's task, EggLastMech::EggLastMechTask (class
 * name from RTTI), owns. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first).
 *
 * The callbacks it hands to its command unit, its model wrapper and its attack object are
 * boost::function objects built with boost::bind(&EggLastMech::method, this, _1); their manager,
 * invoker and copy functions come from the boost headers. */
#include "Game/Boss/EggLastMech/EggLastMech.h"
#include "Game/Boss/BossFile.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Boss/MaterialBlink.h"
#include "Game/Boss/EggLastMech/EggLastMechAIState.h"
#include "Game/Boss/EggLastMech/EggLastMechCamera.h"
#include "Game/Boss/BossForceClear.h"
#include "Game/Common/CharCommand.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Common/LockonTarget.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/GameInfo/TGiHPGaugeBoss.h"
#include "Game/Common/Target.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Common/MessageManager.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Enemy/EnemyMotion.h"
#include "Game/Common/ThrowBomb.h"
#include "Game/Math/Geometry.h"
#include "Game/Math/NearZero.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <cstdio>
#include "Game/Collision/RangeBase.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Math/Random.h"
#include "Game/Common/TaskManager.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::Range::RangeDesc;

namespace EggLastMech {

/* For the reactions of m_slotManager: the event that introduces a reaction, which the boss plays
 * through the EventStart state before it enters the reaction state for the first time (EVENT_NONE:
 * always the reaction state), and the message that HandleSlotReaction shows. */
static const EventId s_reactionEvents[8] = {
    EVENT_FEVER_MISSILE, EVENT_FEVER_MISSILE, EVENT_FEVER_BOMB, EVENT_FEVER_BOMB,
    EVENT_FEVER_PAWN,    EVENT_FEVER_SHADOW,  EVENT_FEVER_RING, EVENT_NONE,
};
static const MessageId s_reactionMessages[8] = {
    MESSAGE_MISSILE_BOSS, MESSAGE_MISSILE_PLAYER, MESSAGE_BOMB_BOSS, MESSAGE_BOMB_PLAYER,
    MESSAGE_PAWN,         MESSAGE_SHADOW,         MESSAGE_RING,      MESSAGE_NONE};

/* Passes the message id of reaction index to ShowMessage (name inferred). */
static void ShowReactionMessage(SlotReaction index) {
    EggLastMech::ShowMessage(s_reactionMessages[index]);
}

boost::shared_ptr<EggLastMech> EggLastMech::Create(Task *task) {
    boost::shared_ptr<EggLastMech> mech = boost::shared_ptr<EggLastMech>(new EggLastMech(task));
    return mech;
}

EggLastMech::EggLastMech(Task *task)
    : EnemyCharInfo(ID_EGG_LAST_MECH), m_stateMachine(0), m_slotManager(0), m_pathNavigator(0),
      m_camera(0), m_arenaGrid(0), m_effectController(0), m_task(task) {
    m_moveSpeed = 700.0f;
    m_turnSpeed = 2.0f;
    m_health = 150.0f;
    m_currentEvent = EVENT_START;
    m_player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    m_hasTakenDamage = false;
    m_slotSelectedThisFrame = false;
    m_hitCancelTimer = 0.0f;
}

EggLastMech::~EggLastMech() {
    m_task = 0;
    if (m_effectController) {
        delete m_effectController;
        m_effectController = 0;
    }
    if (m_arenaGrid) {
        delete m_arenaGrid;
        m_arenaGrid = 0;
    }
    if (m_pathNavigator) {
        delete m_pathNavigator;
        m_pathNavigator = 0;
    }
    if (m_slotManager) {
        delete m_slotManager;
        m_slotManager = 0;
    }
    if (m_camera) {
        delete m_camera;
        m_camera = 0;
    }
    if (m_stateMachine) {
        delete m_stateMachine;
        m_stateMachine = 0;
    }
    if (m_colli) {
        CharaColliManagerSingleton::Instance()->Release(&m_colli);
    }
    TGiHPGaugeBoss::SetEnabled(false);
}

void EggLastMech::Init(SetAdapter *owner) {
    owner->GetPosition(&m_position);
    owner->GetRotation(&m_rotation);
    InitCommandHandler();
    InitModel();
    InitCollision();

    m_target = Target::Create(GetWeakSelf(), Target::Status::Weapon);
    m_target->SetFlags(Target::Status::Enabled);

    m_stateMachine = new StateMachine(this);
    m_stateMachine->m_current = AIState::Nop::Instance();
    m_stateMachine->m_previous = AIState::Nop::Instance();
    m_stateMachine->ChangeState(AIState::Start::Instance(), 0);

    m_camera = new EggLastMechCamera(this);
    m_slotManager = new SlotManager(this);
    m_pathNavigator = new PathNavigator(this);
    m_arenaGrid = new ArenaGrid(this);
    m_effectController = new EffectController(this);
    TGiHPGaugeBoss::SetEnabled(true);
}

/* When m_slotManager->m_reaction is 0 or more: passes the reaction's message to ShowMessage
 * (ShowReactionMessage), then enters the reaction state (StartReactionState) when the reaction's
 * event is EVENT_NONE or has been played, and otherwise EventStart with the event as the
 * argument. */
void EggLastMech::HandleSlotReaction() {
    SlotReaction index = m_slotManager->m_reaction;
    if (index >= 0) {
        ShowReactionMessage(index);
        EventId event = s_reactionEvents[index];
        if (event == EVENT_NONE || m_playedEvents.Test(event)) {
            StartReactionState(index);
        } else {
            ChangeState(AIState::EventStart::Instance(), event);
        }
    }
}

/* When health reaches zero or below and the end event has yet to play, set bit 0 of
 * field_0xC4, hide the slots, start the boss end effect if possible and switch to End. */
void EggLastMech::CheckDefeated() {
    if (!m_playedEvents.Test(EVENT_END) && m_health <= 0.0f) {
        field_0xC4.Set(0);
        m_slotManager->HideDisplay();
        if (m_effectController) {
            m_effectController->StartEffect(EFFECT_MODE_BOSS_END);
        }
        ChangeState(AIState::End::Instance(), 0);
    }
}

void EggLastMech::Update(float dt) {
    if (BossForceClear::IsTriggered()) {
        m_health = 0.0f;
    }
    m_timer.Update(GetDeltaTime());
    /* Compared in the assignment: as a separate statement the field is loaded again for the test
     * (one more instruction than the original). */
    if ((m_hitCancelTimer -= dt) < 0.0f) {
        m_hitCancelTimer = 0.0f;
    }
    if (m_arenaGrid) {
        m_arenaGrid->Update();
    }
    if (!m_hasTakenDamage && m_health < 150.0f) {
        m_hasTakenDamage = true;
        ShowMessage(MESSAGE_FIRST_DAMAGE);
    }
    CheckDefeated();
    if (m_stateMachine) {
        /* Runs the current state's Execute with m_updating set, when there is a current state. The
         * state machine's pointer is read once: with m_stateMachine written at each use MWCC
         * reloads it and Update is 0x268 bytes instead of 0x260. */
        StateMachine *machine = m_stateMachine;
        if (machine->m_current) {
            machine->m_updating = true;
            machine->m_current->Execute(machine->m_mech);
            machine->m_updating = false;
        }
    }

    m_previousPosition = m_position;
    float speed;
    if (IsNearZero(m_acceleration)) {
        speed = 8.0f;
    } else {
        speed = 1.0f;
    }
    IntegrateMotion(&m_position, &m_velocity, &m_acceleration, speed, GetDeltaTime());
    m_acceleration.Clear();

    m_model->SetPose(m_position, m_rotation);
    m_model->UpdateMotion(dt);
    m_position = m_model->GetPosition();
    m_model->UpdateModel();
    MaterialParam *parameters = m_model->GetModel()->GetMaterialParam(0);
    m_model->GetModel()->SetMaterialParam(*parameters, -1);
    m_slotManager->Update();
    m_target->SetPosition(m_model->GetNodePosition(kTargetFrame));
    TGiHPGaugeBoss::SetValue(m_health / 150.0f);
    m_slotSelectedThisFrame = false;

    Vector3 position(m_position);
    position.y = 0.1f;
    AddShadow(position, Vector3(0.0f, 1.0f, 0.0f), 25.0f);
}

void EggLastMech::ChangeState(EggLastMechAIStateBase *state, std::intptr_t arg) {
    m_stateMachine->ChangeState(state, arg);
}

void EggLastMech::LockStateMachine() {
    m_stateMachine->m_lock++;
}

void EggLastMech::UnlockStateMachine() {
    m_stateMachine->m_lock--;
}

/* For reaction 0 to 7, changes to the Brake state with the reaction state of that reaction as the
 * argument (the pointer converted to std::intptr_t); for any other value, changes to the Idle
 * state with 0. */
void EggLastMech::StartReactionState(SlotReaction reaction) {
    EggLastMechAIStateBase *state = 0;
    switch (reaction) {
    case SLOT_REACTION_MISSILE_BOSS:
    case SLOT_REACTION_MISSILE_PLAYER:
        state = AIState::FeverMissile::Instance();
        break;
    case SLOT_REACTION_BOMB_BOSS:
    case SLOT_REACTION_BOMB_PLAYER:
        state = AIState::FeverBomb::Instance();
        break;
    case SLOT_REACTION_PAWN:
        state = AIState::FeverPawn::Instance();
        break;
    case SLOT_REACTION_SHADOW:
        state = AIState::FeverShadow::Instance();
        break;
    case SLOT_REACTION_RING:
        state = AIState::FeverRing::Instance();
        break;
    case SLOT_REACTION_BREAK_TIME:
        state = AIState::BreakTime::Instance();
        break;
    }
    if (state) {
        ChangeState(AIState::Brake::Instance(), reinterpret_cast<std::intptr_t>(state));
    } else {
        ChangeState(AIState::Idle::Instance(), 0);
    }
}

/* Check the event only while the Event state is active. The original keeps the state test
 * as a separate bool (USA 0x802FCE9C to 0x802FCEA8). */
bool EggLastMech::IsPlayingHalfHealthEvent() {
    bool inEvent;
    if (m_stateMachine->m_current && m_stateMachine->m_current->GetId() == AIState::STATE_EVENT) {
        inEvent = true;
    } else {
        inEvent = false;
    }
    if (inEvent && m_currentEvent == EVENT_HALF_HEALTH) {
        return true;
    }
    return false;
}

/* The command handler. It marks a SetTransparentCommand as received. A command that is not marked
 * is executed on the boss, and when that does not mark it either, the handler prints the "isn't
 * Received" message with the command's type and name. */
void EggLastMech::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_SET_TRANSPARENT:
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    if (!(command.m_flags & CharCommand::FLAG_RECEIVED)) {
        command.Execute(boost::weak_ptr<CharInfo>(GetSharedSelf()));
    }
    if (!(command.m_flags & CharCommand::FLAG_RECEIVED)) {
        printf("EggLastMech Command isn't Received ! : (%d)%s\n", command.m_type,
               command.GetName());
    }
}

void EggLastMech::InitCommandHandler() {
    SetCommandHandler(CharCommandHandler(boost::bind(&EggLastMech::OnCommand, this, _1)));
}

/* The model and the parent frame of each part. The seven other parts attach to frame 5001 on the
 * first. */
static const EnemyModelPartDesc s_parts[8] = {
    {EggLastMechFile::EGGLASTBOSS_DFF, -1},       {EggLastMechFile::EGGLBBODYU_DFF, 5001},
    {EggLastMechFile::EGGLBMONITOR_DFF, 5001},    {EggLastMechFile::EGGLBWSHIELD_DFF, 5001},
    {EggLastMechFile::EGGLBSLOTCOVER_DFF, 5001},  {EggLastMechFile::EGGLBSLOTPANELM_DFF, 5001},
    {EggLastMechFile::EGGLBSLOTPANELR_DFF, 5001}, {EggLastMechFile::EGGLBSLOTPANELRL_DFF, 5001},
};

/* Creates the model from RESOURCE_BOSS. On success, sets its pose, requests EGGLASTBOSS_STAND,
 * updates the motion and model, then installs OnMotionEvent. */
void EggLastMech::InitModel() {
    unsigned int boneId =
        ResourceManager::Instance()->GetBoneId(RESOURCE_BOSS, EggLastMechFile::EGGLASTBOSS_BON);
    u32 motionId =
        ResourceManager::Instance()->GetMotionId(RESOURCE_BOSS, EggLastMechFile::EGGLASTMECH_MTP);
    m_model = EnemyRender::Create(RESOURCE_BOSS, EnemyModelDesc(s_parts, 8), boneId, motionId);
    if (m_model) {
        m_model->SetAlpha(1.0f);
        m_model->SetPose(m_position, m_rotation);
        m_model->GetMotion()->PlayMotion(EggLastMechMotion::EGGLASTBOSS_STAND, 0.0f,
                                         ST_MTN_BLEND_TYPE_TRANS);
        m_model->UpdateMotion(0.0f);
        m_model->UpdateModel();
        m_model->SetMotionEventCallback(boost::function1<void, EnemyMotionEventArg &>(
            boost::bind(&EggLastMech::OnMotionEvent, this, _1)));
    }
}

/* Set the flags in EGGLASTBOSS.CCL even if the model is missing. Only the collision object needs
 * the model's motion control. */
void EggLastMech::InitCollision() {
    const RangeDesc *ranges =
        GetEnemyCollisionData(RESOURCE_BOSS, EggLastMechFile::EGGLASTBOSS_CCL);
    if (m_model && ranges) {
        m_colli = CharaColliManagerSingleton::Instance()->CreateGeneralBone(
            GetWeakSelf(), ranges, m_model->GetPlayWork(), CULLING_GROUP_ENEMY, 0);
        m_colli->SetWantsHitInfo(true);

        boost::weak_ptr<CharaColliAttack> attackWeak =
            CharaColliManagerSingleton::Instance()->CreateAttack(m_colli);
        if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
            attack->SetAttack(ATTACK_LEVEL_1, 1.0f, ATTACK_KIND_BODY,
                              AttackCallback(boost::bind(&EggLastMech::OnHitBefore, this, _1)),
                              AttackCallback(boost::bind(&EggLastMech::OnHitAfter, this, _1)));
            attack->SetDamageCallback(
                ATTACK_LEVEL_1, AttackCallback(boost::bind(&EggLastMech::OnDamage, this, _1)));
        }
    }
}

/* Locks the owner (m_owner) of the attack object that param.m_attacker locks to (that lock is used
 * without a test). When the owner still exists, sets param.m_isCancelled if m_hitCancelTimer > 0
 * and the owner's category is CATEGORY_PLAYER, and stores param.m_point minus the owner's position
 * in param.m_direction; otherwise zeroes param.m_direction (Vector3::Clear). */
void EggLastMech::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.m_attacker.lock()->m_owner.lock();
    if (owner) {
        if (m_hitCancelTimer > 0.0f && owner->GetCategory() == CharInfo::CATEGORY_PLAYER) {
            param.m_isCancelled = true;
        }
        param.m_direction = param.m_point - owner->m_position;
        return;
    }
    param.m_direction.Clear();
}

void EggLastMech::OnHitAfter(AttackCallbackParam &param) {}

/* Halves m_velocity. For a Chaos Blast, an explosion or a homing bullet whose attack object still
 * exists, sets param.m_result to ATTACK_RESULT_DAMAGED and passes SE_EN002_MECHDAMAGE1
 * (RandomInt(2) nonzero) or SE_EN003_MECHDAMAGE2 to m_effectController->PlaySoundAtMech; otherwise,
 * when param.m_defenderRange is not null and its id is kTargetFrame, sets it to
 * ATTACK_RESULT_DAMAGED too and passes SE_ZF054_DAMAGE1. Then, when that is the result (also when
 * it is only left from the mech's own attack on the same object, see
 * AttackCallbackParam::m_result), it takes the damage (ApplyDamage) and passes COMMON_EFFECT_HIT_C,
 * param.m_point and the angles of param.field_0x40 (GetAngleXY) to LaunchEffectAtDirection; every
 * other attack is blocked. m_effectController is used without a test. */
void EggLastMech::OnDamage(AttackCallbackParam &param) {
    /* Read before the call: the original loads param.m_defenderRange before Vector3::Scale. */
    SonicteamUSA::System::Range::RangeBase *part = param.m_defenderRange;
    m_velocity *= 0.5f;
    if (!param.m_attacker.expired() &&
        (param.m_attacker.lock()->m_kindFlags &
         (ATTACK_KIND_CHAOS_BLAST | ATTACK_KIND_EXPLOSION | ATTACK_KIND_HOMING_BULLET))) {
        param.m_result = ATTACK_RESULT_DAMAGED;
        if (RandomInt(2) != 0) {
            m_effectController->PlaySoundAtMech(SE_EN002_MECHDAMAGE1);
        } else {
            m_effectController->PlaySoundAtMech(SE_EN003_MECHDAMAGE2);
        }
    } else if (part && part->m_id == kTargetFrame) {
        param.m_result = ATTACK_RESULT_DAMAGED;
        m_effectController->PlaySoundAtMech(SE_ZF054_DAMAGE1);
    }

    if (param.m_result == ATTACK_RESULT_DAMAGED) {
        ApplyDamage(param);
        Vector3 angles(g_zeroVector);
        GetAngleXY(param.field_0x40, &angles.x, &angles.y);
        LaunchEffectAtDirection(EFFECT_LAUNCHER_COMMON, param.m_point, &angles, COMMON_EFFECT_HIT_C,
                                &GetFrameTime()->scale);
    } else {
        param.m_result = ATTACK_RESULT_BLOCKED;
    }
}

/* Subtracts param.m_damage from the health and sets it to 0 when the result is below 0, adds 100
 * times the health taken (converted to an int) to the hero gauge when StageStatus::Instance does
 * not return null, and halves m_velocity. When EVENT_HALF_HEALTH has not been played and the health
 * is below 75, makes the pads vibrate and changes to the Event state with EVENT_HALF_HEALTH;
 * otherwise CreateMaterialBlink creates its object under m_task with the parameters of the model's
 * part 0. */
void EggLastMech::ApplyDamage(AttackCallbackParam &param) {
    float health = m_health;
    /* Compared in the assignment, as in Update. */
    if ((m_health -= param.m_damage) < 0.0f) {
        m_health = 0.0f;
    }
    StageStatus *stageStatus = StageStatus::Instance();
    if (stageStatus) {
        stageStatus->m_gauges.Add(HeroDarkGauges::HERO, 100.0f * (health - m_health));
    }
    m_velocity *= 0.5f;
    if (!m_playedEvents.Test(EVENT_HALF_HEALTH) && m_health < 75.0f) {
        Vibration::StartWithPos(12, &m_position, Vibration::PAD_ALL);
        ChangeState(AIState::Event::Instance(), EVENT_HALF_HEALTH);
    } else {
        CreateMaterialBlink(m_task, m_model->GetModel()->GetMaterialParam(0), 1.0f, 0.0f, 0.0f,
                            1.0f);
    }
}

/* The slot goes to the player if player 0 has no lives left and to the boss
 * otherwise. A firing cue uses the side of the last result and selects the
 * launch frame by index. The start sound requires a live effect controller. */
void EggLastMech::OnMotionEvent(EnemyMotionEventArg &event) {
    switch (event.eventId) {
    case MOTION_EVENT_ATTRIBUTE: {
        const EnemyMotionAttribute *attribute =
            static_cast<const EnemyMotionAttribute *>(event.payload);
        if (attribute) {
            switch (attribute->kind) {
            case 1: {
                PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(0);
                if (playerStatus && playerStatus->m_lives.Get() == 0) {
                    m_slotManager->SelectSlot(m_slotManager->GetFirstSpinningSlot(),
                                              SLOT_SIDE_PLAYER, SLOT_MARK_MISSILE);
                } else {
                    m_slotManager->SelectSlot(m_slotManager->GetFirstSpinningSlot(), SLOT_SIDE_BOSS,
                                              SLOT_MARK_MISSILE);
                }
                break;
            }
            case EnemyMotionAttribute::ATTACK:
                FireMissile(m_slotManager->m_result.m_side, attribute->parameter);
                break;
            }
        }
        break;
    }
    case MOTION_EVENT_DISPLAY_FRAME:
    case MOTION_EVENT_DISPLAY_WINDOW: {
        const EnemyDisplayEvent *display = static_cast<const EnemyDisplayEvent *>(event.payload);
        if (display) {
            switch (display->id) {
            case EnemyDisplayEvent::EGG_LAST_MECH_START:
                m_effectController->PlaySoundAtMech(SE_ZF046_START);
                break;
            case EnemyDisplayEvent::BOSS_END_VIBRATION:
                Vibration::Start(7, Vibration::PAD_ALL);
                break;
            }
        }
        break;
    }
    }
}

void EggLastMech::StartEffect(EffectMode mode) {
    if (m_effectController) {
        m_effectController->StartEffect(mode);
    }
}

void EggLastMech::StopEffect(EffectMode mode) {
    if (m_effectController) {
        m_effectController->StopEffect(mode);
    }
}

EnemyMotion *EggLastMech::GetMotionControl() {
    return m_model->GetMotion();
}

Matrix34 *EggLastMech::GetNodeMatrix(unsigned int nodeId) {
    return GetMotionControl()->GetNodeMatrix(nodeId);
}

/* The vector from the boss to m_player's position, or the zero vector when m_player no longer
 * exists. */
Vector3 EggLastMech::GetVectorToPlayer() {
    if (boost::shared_ptr<CharInfo> player = GetPlayer().lock()) {
        return player->m_position - m_position;
    }
    return g_zeroVector;
}

/* The frames that the missiles start from, by shot index. */
static const int s_shotFrames[6] = {0x13BB, 0x13C5, 0x13BC, 0x13C6, 0x13BD, 0x13C7};

/* Fires a missile (g_eggLastMechBulletDescription) from the model frame that index selects. For
 * SLOT_SIDE_BOSS the owner is the boss and the lock-on target is the Target that m_player's
 * m_target returns (GetTarget), when m_player still exists, is a Player::PlayerBase and has that
 * object. For SLOT_SIDE_PLAYER the owner is what GetExternalOption returns for m_player and the
 * target is the boss's own Target. Nothing is fired when the owner or the target has expired, or
 * when the LockonTarget allocation fails; a fired shot also passes SE_WV30_GUNLOFIRE to
 * m_effectController->PlaySoundAtMech (without a test) and SE_WV29_GUNLOCKON to
 * AudioManager::Play. */
void EggLastMech::FireMissile(SlotSide side, int index) {
    boost::weak_ptr<CharInfo> owner;
    boost::weak_ptr<Target> target;
    if (side == SLOT_SIDE_BOSS) {
        owner = GetWeakSelf();
        boost::shared_ptr<CharInfo> player = GetPlayer().lock();
        boost::shared_ptr<Player::PlayerBase> playerBase =
            boost::dynamic_pointer_cast<Player::PlayerBase>(player);
        if (playerBase && playerBase->m_target) {
            target = playerBase->m_target->GetTarget();
        }
    } else {
        owner = GetExternalOption(GetPlayer());
        target = m_target;
    }

    if (!owner.expired() && !target.expired()) {
        boost::shared_ptr<Weapon::LockonTarget> lockon =
            boost::shared_ptr<Weapon::LockonTarget>(new Weapon::LockonTarget());
        if (lockon) {
            lockon->SetTarget(target);
            lockon->CreateMark();

            Matrix34 *frame = m_model->GetNodeMatrix(s_shotFrames[index]);
            Vector3 position;
            GetTranslation(&position, frame);
            Vector3 direction(0.0f, 0.0f, 1.0f);
            direction = frame->TransformDirection(direction);
            Weapon::Bullet::BulletParam params(
                owner, lockon,
                side == SLOT_SIDE_BOSS ? Weapon::Bullet::Side::Enemy : Weapon::Bullet::Side::Player,
                position, direction, g_zeroVector);
            g_eggLastMechBulletDescription.create(params);
            m_effectController->PlaySoundAtMech(SE_WV30_GUNLOFIRE);
            AudioManager::Instance()->Play(SE_WV29_GUNLOCKON, 0, 0);
        }
    }
}

/* Spawns a ThrowBomb (ThrowBomb::KIND_EGG_LAST_MECH) via SpawnThrowBomb under the Enemy root at
 * model frame kTargetFrame, with initial velocity (0, 100, 0) plus half of the boss's velocity when
 * side is SLOT_SIDE_BOSS, a 10-second fuse and damage 20, and plays SE_EN055_KUMIBOMB at that
 * position. */
void EggLastMech::SpawnBomb(SlotSide side) {
    Vector3 velocity(0.0f, 100.0f, 0.0f);
    if (side == SLOT_SIDE_BOSS) {
        velocity += m_velocity * 0.5f;
    }
    Vector3 position = m_model->GetNodePosition(kTargetFrame);
    ThrowBombParam params(position, velocity, 10.0f, true);
    params.damage = 20.0f;
    SpawnThrowBomb(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy),
                   ThrowBomb::KIND_EGG_LAST_MECH, &params);
    AudioManager::Instance()->Play(SE_EN055_KUMIBOMB, &position, 0, SE_OPTION_POSITION);
}

/* The game converts the result to bool again (clrlwi, subic, subfe). The PS2 release
 * (SLUS-21261) also tests the low byte at 0x602510. A plain return of the conjunction
 * drops this conversion on GameCube. The conditional expression is inferred. */
bool EggLastMech::IsStopped() {
    return (IsNearZero(m_velocity) && IsNearZero(m_acceleration)) ? true : false;
}

void EggLastMech::ShowMessage(MessageId id) {
    if (id == MESSAGE_CLEAR) {
        MessageManager::Instance()->Clear();
    } else if (id != MESSAGE_NONE) {
        bool paused = false;
        if (MessageManager::Instance()->m_disableCount != 0) {
            paused = true;
            MessageManager::Instance()->Enable();
        }
        switch (g_gameState.currentStage.stage) {
        case Stage::BossEggmanRobbo_0612:
            MessageManager::Instance()->EntryMessage(id + 0x11E, 0, 0, 0);
            break;
        case Stage::BossEggmanRobbo_0614:
            MessageManager::Instance()->EntryMessage(id + 0x149, 0, 0, 0);
            break;
        case Stage::BossEggmanRobbo_0615:
            MessageManager::Instance()->EntryMessage(id + 0x15D, 0, 0, 0);
            break;
        }
        if (paused) {
            MessageManager::Instance()->Disable();
        }
    }
}

} // namespace EggLastMech
