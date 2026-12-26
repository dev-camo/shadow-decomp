/* EggLastMech::EggLastMech (class name from RTTI; class described in Game/EggLastMech.h): the
 * character info and logic of the boss that the gadget's task, EggLastMech::EggLastMechTask (class
 * name from RTTI), owns. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first).
 *
 * The callbacks it hands to its command unit, its model wrapper and its attack object are
 * boost::function objects built with boost::bind(&EggLastMech::method, this, _1); their manager,
 * invoker and copy functions come from the boost headers. */
/* Matching workaround: CharaColliBaseCharInfo.h and TNumEdit.h are included only for the RTTI
 * records that their never-called stand-in functions emit (see the notes there); no code in this
 * file uses them (CharaColliBase itself comes with UnkWorld_80021B08.h). Without them the unit's
 * .data is 0x15C bytes instead of 0x18C, .sdata 0x88 instead of 0xB8 and .rodata 0x549 instead of
 * 0x5ED, and the .data offsets that InitCollision loads move down by 0x30.
 * CharaColliBaseCharInfo.h comes first, in the order their names appear in the unit's .rodata (USA
 * (GUPE8P) 0x8050A970: CharaColliBase, then TNumEdit); with TNumEdit.h first, the names in .rodata
 * and the RTTI records in .sdata change places. Revisit when the original inline functions or
 * their real callers are recovered. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/TNumEdit.h"
#include "Game/EggLastMech.h"
#include "Game/MaterialBlink.h"
#include "Game/EggLastMechAIState.h"
#include "Game/EggLastMechCamera.h"
#include "Game/BossForceClear.h"
#include "Game/CharCommand.h"
#include "Game/EffectLauncher.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/Gadget.h"
#include "Game/LockonTarget.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerUtility.h"
#include "Game/TGiHPGaugeBoss.h"
#include "Game/Target.h"
#include "Game/EnemyRender.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/GameState.h"
#include "Game/StageStatus.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/fn_80169BB0.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_80209B58.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <cstdio>
#include "Game/RangeBase.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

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
    m_timer.m_time = 0.0f;
    m_timer.m_duration = 0.0f;
    field_0xAC = 700.0f;
    field_0xB4 = 2.0f;
    m_health = 150.0f;
    m_currentEvent = EVENT_START;
    m_player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    m_hasTakenDamage = false;
    m_slotSelectedThisFrame = false;
    field_0x114 = 0.0f;
}

EggLastMech::~EggLastMech() {
    m_task = 0;
    if (m_effectController != 0) {
        delete m_effectController;
        m_effectController = 0;
    }
    if (m_arenaGrid != 0) {
        delete m_arenaGrid;
        m_arenaGrid = 0;
    }
    if (m_pathNavigator != 0) {
        delete m_pathNavigator;
        m_pathNavigator = 0;
    }
    if (m_slotManager != 0) {
        delete m_slotManager;
        m_slotManager = 0;
    }
    if (m_camera != 0) {
        delete m_camera;
        m_camera = 0;
    }
    if (m_stateMachine != 0) {
        delete m_stateMachine;
        m_stateMachine = 0;
    }
    if (m_probe) {
        WorldSingleton::Instance()->fn_800C78B0(&m_probe);
    }
    fn_800BE2EC(false);
}

void EggLastMech::Init(SetAdapter *owner) {
    owner->GetPosition(&m_position);
    owner->GetRotation(&m_rotation);
    InitCommandHandler();
    InitModel();
    InitCollision();

    m_target = fn_801E7128(GetWeakSelf(), 0x800);
    m_target->SetFlags(1);

    m_stateMachine = new StateMachine(this);
    m_stateMachine->m_current = AIState::Nop::Instance();
    m_stateMachine->m_previous = AIState::Nop::Instance();
    m_stateMachine->ChangeState(AIState::Start::Instance(), 0);

    m_camera = new EggLastMechCamera(this);
    m_slotManager = new SlotManager(this);
    m_pathNavigator = new PathNavigator(this);
    m_arenaGrid = new ArenaGrid(this);
    m_effectController = new EffectController(this);
    fn_800BE2EC(true);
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

/* Unless EVENT_END has been played, once the health is <= 0: sets bit 0 of field_0xC4, hides the
 * slot display, starts EFFECT_MODE_5 (when m_effectController exists) and changes to End. */
void EggLastMech::CheckDefeated() {
    if (!m_playedEvents.Test(EVENT_END) && m_health <= 0.0f) {
        field_0xC4.Set(0);
        m_slotManager->HideDisplay();
        if (m_effectController != 0) {
            m_effectController->StartEffect(EFFECT_MODE_5);
        }
        ChangeState(AIState::End::Instance(), 0);
    }
}

void EggLastMech::Update(float dt) {
    if (fn_802DFA00()) {
        m_health = 0.0f;
    }
    m_timer.m_time -= fn_8019FFE0();
    /* Compared in the assignment: as a separate statement the field is loaded again for the test
     * (one more instruction than the original). */
    if ((field_0x114 -= dt) < 0.0f) {
        field_0x114 = 0.0f;
    }
    if (m_arenaGrid != 0) {
        m_arenaGrid->Update();
    }
    if (!m_hasTakenDamage && m_health < 150.0f) {
        m_hasTakenDamage = true;
        ShowMessage(MESSAGE_FIRST_DAMAGE);
    }
    CheckDefeated();
    if (m_stateMachine != 0) {
        /* Runs the current state's Execute with m_updating set, when there is a current state. The
         * state machine's pointer is read once: with m_stateMachine written at each use MWCC
         * reloads it and Update is 0x268 bytes instead of 0x260. */
        StateMachine *machine = m_stateMachine;
        if (machine->m_current != 0) {
            machine->m_updating = true;
            machine->m_current->Execute(machine->m_mech);
            machine->m_updating = false;
        }
    }

    field_0x6C = m_position;
    float speed;
    if (m_acceleration.x * m_acceleration.x + m_acceleration.y * m_acceleration.y +
            m_acceleration.z * m_acceleration.z <
        0.0001f) {
        speed = 8.0f;
    } else {
        speed = 1.0f;
    }
    fn_804103E8(&m_position, &m_velocity, &m_acceleration, speed, fn_8019FFE0());
    m_acceleration.Clear();

    m_model->SetPose(m_position, m_rotation);
    m_model->UpdateMotion(dt);
    m_position = m_model->GetPosition();
    m_model->UpdateModel();
    MaterialParam *parameters = m_model->GetModel()->fn_801A3634(0);
    m_model->GetModel()->fn_801A35AC(*parameters, -1);
    m_slotManager->Update();
    fn_800CCE38(m_target.get(), m_model->GetNodePosition(kTargetFrame));
    fn_800BE2DC(m_health / 150.0f);
    m_slotSelectedThisFrame = false;

    Vector3 position(m_position);
    position.y = 0.1f;
    fn_80356400(position, Vector3(0.0f, 1.0f, 0.0f), 25.0f);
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
    if (state != 0) {
        ChangeState(AIState::Brake::Instance(), reinterpret_cast<std::intptr_t>(state));
    } else {
        ChangeState(AIState::Idle::Instance(), 0);
    }
}

/* Whether there is a current AI state, its GetId returns 4 and m_currentEvent is
 * EVENT_HALF_HEALTH. The first two tests are stored as a bool before m_currentEvent is tested (USA
 * (GUPE8P) 0x802FCE9C-0x802FCEA8). */
bool EggLastMech::IsPlayingHalfHealthEvent() {
    bool inState4;
    if (m_stateMachine->m_current != 0 && m_stateMachine->m_current->GetId() == 4) {
        inState4 = true;
    } else {
        inState4 = false;
    }
    if (inState4 && m_currentEvent == EVENT_HALF_HEALTH) {
        return true;
    }
    return false;
}

/* The command handler. For command 0x17 it marks the command as received. A command that is not
 * marked gets a weak pointer to the boss (its fn_801D9CFC), and when that does not mark it either,
 * it prints the "isn't Received" message with the command's id and the string of its
 * fn_801D9CA8. */
void EggLastMech::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case 0x17:
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    if (!(command.m_flags & CharCommand::FLAG_RECEIVED)) {
        command.fn_801D9CFC(boost::weak_ptr<CharInfo>(GetSharedSelf()));
    }
    if (!(command.m_flags & CharCommand::FLAG_RECEIVED)) {
        printf("EggLastMech Command isn't Received ! : (%d)%s\n", command.m_type,
               command.fn_801D9CA8());
    }
}

void EggLastMech::InitCommandHandler() {
    fn_8019FD64(CharCommandHandler(boost::bind(&EggLastMech::OnCommand, this, _1)));
}

/* The model's parts: the part index and its parent frame id (-1 for none). */
static const Unk801A35ACEntry s_parts[8] = {
    {9, -1}, {10, 5001}, {11, 5001}, {14, 5001}, {12, 5001}, {4, 5001}, {6, 5001}, {8, 5001},
};

/* Builds the model wrapper from the resources of RESOURCE_BOSS and, when that gives one, places it
 * at the position and rotation, passes motion 12 to its Unk801A4430's fn_801A4898, calls its
 * update with 0 and installs OnMotionEvent as its motion event callback. */
void EggLastMech::InitModel() {
    unsigned int boneId = ResourceManager::Instance()->GetBoneId(RESOURCE_BOSS, 0xF);
    u32 motionId = ResourceManager::Instance()->GetMotionId(RESOURCE_BOSS, 0x19);
    m_model =
        EnemyRender::Create(RESOURCE_BOSS, Unk801A35ACDescriptor(s_parts, 8), boneId, motionId);
    if (m_model) {
        m_model->SetAlpha(1.0f);
        m_model->SetPose(m_position, m_rotation);
        m_model->GetMotion()->fn_801A4898(12, ST_MTN_BLEND_TYPE_TRANS, 0.0f);
        m_model->UpdateMotion(0.0f);
        m_model->UpdateModel();
        m_model->SetMotionEventCallback(boost::function1<void, EnemyMotionEventArg &>(
            boost::bind(&EggLastMech::OnMotionEvent, this, _1)));
    }
}

/* First looks up the resource of RESOURCE_BOSS and index 0x11 (fn_8019A890, USA (GUPE8P)
 * 0x802FBE08). That call comes before the model wrapper is tested, so it runs, and stores 0x202 in
 * the resource's entries when it finds the resource, even when there is no model wrapper. Only
 * when there is both a model wrapper and a resource does it build the probe (fn_800C7F7C) from the
 * resource and the model wrapper's motion control, set the probe's byte at 0x2C and, when the
 * probe's attack object still exists, install OnHitBefore and OnHitAfter (fn_80054DD0) and
 * OnDamage (fn_80096B64) as its callbacks. */
void EggLastMech::InitCollision() {
    void *collision = fn_8019A890(RESOURCE_BOSS, 0x11);
    if (m_model && collision != 0) {
        m_probe = WorldSingleton::Instance()->fn_800C7F7C(GetWeakSelf(), collision,
                                                          m_model->GetPlayWork(), 5, 0);
        m_probe->SetField0x2C(1);

        boost::weak_ptr<CharaColliAttack> attackWeak =
            WorldSingleton::Instance()->fn_800C4374(m_probe);
        if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
            attack->fn_80054DD0(1, 1.0f, 1,
                                AttackCallback(boost::bind(&EggLastMech::OnHitBefore, this, _1)),
                                AttackCallback(boost::bind(&EggLastMech::OnHitAfter, this, _1)));
            attack->fn_80096B64(1, AttackCallback(boost::bind(&EggLastMech::OnDamage, this, _1)));
        }
    }
}

/* Locks the owner (m_owner) of the attack object that param.field_0x0 locks to (that lock is used
 * without a test). When the owner still exists, sets param.field_0x30 to 1 if field_0x114 > 0 and
 * the owner's category is CATEGORY_PLAYER, and stores param.field_0x18 minus the owner's position
 * in param.field_0x34; otherwise zeroes param.field_0x34 (Vector3::Clear). */
void EggLastMech::OnHitBefore(AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> owner = param.field_0x0.lock()->m_owner.lock();
    if (owner) {
        if (field_0x114 > 0.0f && owner->GetCategory() == CharInfo::CATEGORY_PLAYER) {
            param.field_0x30 = 1;
        }
        param.field_0x34 = param.field_0x18 - owner->m_position;
        return;
    }
    param.field_0x34.Clear();
}

void EggLastMech::OnHitAfter(AttackCallbackParam &param) {}

/* Halves m_velocity. When param.field_0x0 has not expired and the field_0x40 of the attack object
 * it locks to has one of the bits 0xA10 set, sets param.field_0x54 to 1 and passes 0x6002
 * (fn_8040EA90(2) nonzero) or 0x6003 to m_effectController->PlaySoundAtMech; otherwise, when
 * param.field_0x14 is not null and its field_0x20 is kTargetFrame, sets param.field_0x54 to 1 and
 * passes 0x7F36. Then, when param.field_0x54 is 1, it takes the damage (ApplyDamage) and passes
 * 0x225, param.field_0x18 and the angles of param.field_0x40 (fn_8003B9E8) to fn_801D2AFC; for any
 * other value it sets param.field_0x54 to 5. m_effectController is used without a test. */
void EggLastMech::OnDamage(AttackCallbackParam &param) {
    /* Read before the call: the original loads param.field_0x14 before Vector3::Scale. */
    SonicteamUSA::System::Range::RangeBase *part = param.field_0x14;
    m_velocity *= 0.5f;
    if (!param.field_0x0.expired() && (param.field_0x0.lock()->field_0x40 & 0xA10)) {
        param.field_0x54 = 1;
        if (fn_8040EA90(2) != 0) {
            m_effectController->PlaySoundAtMech(0x6002);
        } else {
            m_effectController->PlaySoundAtMech(0x6003);
        }
    } else if (part != 0 && part->field_0x20 == kTargetFrame) {
        param.field_0x54 = 1;
        m_effectController->PlaySoundAtMech(0x7F36);
    }

    if (param.field_0x54 == 1) {
        ApplyDamage(param);
        Vector3 angles(lbl_805E07A0);
        fn_8003B9E8(param.field_0x40, &angles.x, &angles.y);
        fn_801D2AFC(0, param.field_0x18, &angles, 0x225, &GetFrameTime()->scale);
    } else {
        param.field_0x54 = 5;
    }
}

/* Subtracts param.m_damage from the health and sets it to 0 when the result is below 0, adds 100
 * times the health taken (converted to an int) to the hero gauge when StageStatus::Instance does
 * not return null, and halves m_velocity. When EVENT_HALF_HEALTH has not been played and the health
 * is below 75, creates object 12 at the position (fn_8034DE08) and changes to the Event state with
 * EVENT_HALF_HEALTH; otherwise fn_80336888 creates its object under m_task with the parameters of
 * the model's part 0. */
void EggLastMech::ApplyDamage(AttackCallbackParam &param) {
    float health = m_health;
    /* Compared in the assignment, as in Update. */
    if ((m_health -= param.m_damage) < 0.0f) {
        m_health = 0.0f;
    }
    StageStatus *stageStatus = StageStatus::Instance();
    if (stageStatus != 0) {
        stageStatus->m_gauges.Add(HeroDarkGauges::HERO, 100.0f * (health - m_health));
    }
    m_velocity *= 0.5f;
    if (!m_playedEvents.Test(EVENT_HALF_HEALTH) && m_health < 75.0f) {
        fn_8034DE08(12, &m_position, -2);
        ChangeState(AIState::Event::Instance(), EVENT_HALF_HEALTH);
    } else {
        fn_80336888(m_task, m_model->GetModel()->fn_801A3634(0), 1.0f, 0.0f, 0.0f, 1.0f);
    }
}

/* The model's motion events; the payload is read as words. Event 0x5000 with the first word 1 calls
 * m_slotManager->SelectSlot for the player's side when player 0 has no lives left, and for the
 * boss's side otherwise; with the first word 2 it fires a missile (FireMissile) of m_slotManager's
 * last kind from the frame the second word selects. Events 0x5003 and 0xD004 pass 0x7F2E to
 * m_effectController->PlaySoundAtMech for the first word 0x24 (without a test of
 * m_effectController) and create object 7 (fn_8034DF48) for 0x21. Events without a payload are
 * ignored. */
void EggLastMech::OnMotionEvent(EnemyMotionEventArg &event) {
    switch (event.field_0x0) {
    case 0x5000: {
        const int *data = static_cast<const int *>(event.field_0x4);
        if (data != 0) {
            switch (data[0]) {
            case 1: {
                PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(0);
                if (playerStatus != 0 && playerStatus->m_lives.Get() == 0) {
                    m_slotManager->SelectSlot(m_slotManager->GetFirstSpinningSlot(),
                                              SLOT_SIDE_PLAYER, SLOT_MARK_MISSILE);
                } else {
                    m_slotManager->SelectSlot(m_slotManager->GetFirstSpinningSlot(), SLOT_SIDE_BOSS,
                                              SLOT_MARK_MISSILE);
                }
                break;
            }
            case 2:
                FireMissile(m_slotManager->m_result.m_side, data[1]);
                break;
            }
        }
        break;
    }
    case 0x5003:
    case 0xD004: {
        const int *data = static_cast<const int *>(event.field_0x4);
        if (data != 0) {
            switch (data[0]) {
            case 0x24:
                m_effectController->PlaySoundAtMech(0x7F2E);
                break;
            case 0x21:
                fn_8034DF48(7, -2);
                break;
            }
        }
        break;
    }
    }
}

void EggLastMech::StartEffect(EffectMode mode) {
    if (m_effectController != 0) {
        m_effectController->StartEffect(mode);
    }
}

void EggLastMech::StopEffect(EffectMode mode) {
    if (m_effectController != 0) {
        m_effectController->StopEffect(mode);
    }
}

Unk801A4430 *EggLastMech::GetMotionControl() {
    return m_model->GetMotion();
}

Matrix34 *EggLastMech::GetNodeMatrix(unsigned int nodeId) {
    return GetMotionControl()->fn_801A46E4(nodeId);
}

/* The vector from the boss to m_player's position, or the zero vector when m_player no longer
 * exists. */
Vector3 EggLastMech::GetVectorToPlayer() {
    if (boost::shared_ptr<CharInfo> player = GetPlayer().lock()) {
        return player->m_position - m_position;
    }
    return lbl_805E07A0;
}

/* The frames that the missiles start from, by shot index. */
static const int s_shotFrames[6] = {0x13BB, 0x13C5, 0x13BC, 0x13C6, 0x13BD, 0x13C7};

/* Fires a missile through lbl_8051DDDC from the model frame that index selects. For SLOT_SIDE_BOSS
 * the owner is the boss and the lock-on target is the Target that m_player's m_target returns
 * (GetTarget), when m_player still exists, is a Player::PlayerBase and has that object. For
 * SLOT_SIDE_PLAYER the owner is what GetExternalOption returns for m_player and the target is the
 * boss's own Target. Nothing is fired when the owner or the target has expired, or when the
 * LockonTarget allocation fails; a fired shot also passes 0x201E to
 * m_effectController->PlaySoundAtMech (without a test) and sound 0x201D to AudioManager::Play. */
void EggLastMech::FireMissile(SlotSide side, int index) {
    boost::weak_ptr<CharInfo> owner;
    boost::weak_ptr<Target> target;
    if (side == SLOT_SIDE_BOSS) {
        owner = GetWeakSelf();
        boost::shared_ptr<CharInfo> player = GetPlayer().lock();
        boost::shared_ptr<Player::PlayerBase> playerBase =
            boost::dynamic_pointer_cast<Player::PlayerBase>(player);
        if (playerBase && playerBase->m_target != 0) {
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
            fn_8040FAA0(&position, frame);
            Vector3 direction(0.0f, 0.0f, 1.0f);
            direction = frame->TransformDirection(direction);
            /* The argument is an int: passing the bool side == SLOT_SIDE_BOSS masks it to 8 bits
             * (rlwinm) where the original only shifts the comparison result (srwi). */
            UnkParams_80051D10 params(owner, lockon, side == SLOT_SIDE_BOSS ? 1 : 0, position,
                                      direction, lbl_805E07A0);
            lbl_8051DDDC.create(&params);
            m_effectController->PlaySoundAtMech(0x201E);
            AudioManager::Instance()->Play(0x201D, 0, 0);
        }
    }
}

/* Spawns a ThrowBomb (kind 2) via SpawnThrowBomb under task root 14 at model frame kTargetFrame,
 * with initial velocity (0, 100, 0) plus half of the boss's velocity when side is SLOT_SIDE_BOSS, a
 * 10-second fuse and explosion radius 20, and plays sound 0x6037 at that position. */
void EggLastMech::SpawnBomb(SlotSide side) {
    Vector3 velocity(0.0f, 100.0f, 0.0f);
    if (side == SLOT_SIDE_BOSS) {
        velocity += m_velocity * 0.5f;
    }
    Vector3 position = m_model->GetNodePosition(kTargetFrame);
    UnkParams_80145B58 params(position, velocity, 10.0f, true);
    params.field_0x1C = 20.0f;
    SpawnThrowBomb(TaskManager::Instance()->GetTaskRoot(14), 2, &params);
    AudioManager::Instance()->Play(0x6037, &position, 0, SE_OPTION_POSITION);
}

/* Whether the squared lengths of m_velocity and m_acceleration are both below 0.0001. The
 * conditional expression converts the result to bool once more (clrlwi, subic, subfe), as the
 * original does; a plain return of the && expression returns it with mr. */
bool EggLastMech::IsStopped() {
    return (m_velocity.x * m_velocity.x + m_velocity.y * m_velocity.y +
                    m_velocity.z * m_velocity.z <
                0.0001f &&
            m_acceleration.x * m_acceleration.x + m_acceleration.y * m_acceleration.y +
                    m_acceleration.z * m_acceleration.z <
                0.0001f)
               ? true
               : false;
}

void EggLastMech::ShowMessage(MessageId id) {
    if (id == MESSAGE_CLEAR) {
        UnkManager_80109D64::Instance()->fn_801FABE4();
    } else if (id != MESSAGE_NONE) {
        bool paused = false;
        if (UnkManager_80109D64::Instance()->m_disableCount != 0) {
            paused = true;
            UnkManager_80109D64::Instance()->Enable();
        }
        switch (g_gameState.currentStage.stageIndex) {
        case 37:
            UnkManager_80109D64::Instance()->EntryMessage(id + 0x11E, 0, 0, 0);
            break;
        case 39:
            UnkManager_80109D64::Instance()->EntryMessage(id + 0x149, 0, 0, 0);
            break;
        case 40:
            UnkManager_80109D64::Instance()->EntryMessage(id + 0x15D, 0, 0, 0);
            break;
        }
        if (paused) {
            UnkManager_80109D64::Instance()->Disable();
        }
    }
}

} // namespace EggLastMech
