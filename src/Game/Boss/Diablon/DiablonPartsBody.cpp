/* The Boss::Diablon::Parts::Body part (behaviour in the class comment). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The callbacks of the attack objects are boost::function objects built with
 * boost::bind(&Body::member, this, _1); their manager, invoker and copy functions come from the
 * boost headers. */
#include "Game/Boss/Diablon/DiablonPartsBody.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Boss/BossFile.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Boss/Diablon/DiablonExecuter.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Boss/Diablon/DiablonBehaviorBase.h"
#include "Game/Boss/Diablon/DiablonController.h"
#include "Game/Boss/Diablon/DiablonEffect.h"
#include "Game/Boss/Diablon/DiablonPartsBarrier.h"
#include "Game/Boss/Diablon/DiablonPartsBeam.h"
#include "Game/Boss/Diablon/DiablonPartsBomb.h"
#include "Game/Boss/Diablon/DiablonPartsCharge.h"
#include "Game/Boss/Diablon/DiablonPartsChargeMeter.h"
#include "Game/Boss/Diablon/DiablonPartsHead.h"
#include "Game/Boss/Diablon/DiablonPartsShoulder.h"
#include "Game/Effect/EffectUtility.h"
#include "Game/Boss/EggLastMech/EggLastMech.h"
#include "Game/Enemy/EnemyMotionEventArg.h"
#include "Game/Common/MaterialBlink.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Common/MessageManager.h"
#include "Game/Common/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionManager;
using SonicteamUSA::System::Collision::CollisionResult;

/* Nothing in this file reads this value; that it is a length is inferred. */
static const float s_unusedValue = MetersToUnits(1.0f);

namespace Boss {
namespace Diablon {
namespace Parts {

/* The colliders, in the order of frames 13 to 20 of the model description below. */
static const Body::ColliderDesc s_colliders[8] = {
    {15.0f, 0, 1, -99}, {18.0f, 0, 0, -99}, {18.0f, 0, 0, -99}, {15.0f, 1, 0, -99},
    {14.0f, 1, 0, 1},   {17.0f, 1, 0, 1},   {14.0f, 1, 0, 0},   {17.0f, 1, 0, 0},
};

/* The motions that the motion indices of OnAction and PlayNodeBlend select. */
static const ModelMotion s_motions[Body::MOTION_COUNT] = {
    /* MOTION_FLY */
    {DiablonMotion::GUNLASTBOSS_FLY4M, 0},
    {DiablonMotion::GUNLASTBOSS_FLY, 0},
    /* MOTION_FLY_FORWARD */
    {DiablonMotion::GUNLASTBOSS_FLY4MF, 0},
    /* MOTION_FLY_BACK */
    {DiablonMotion::GUNLASTBOSS_FLY4MB, 0},
    /* MOTION_TURN_RIGHT */
    {DiablonMotion::GUNLASTBOSS_TURNR4M, 0},
    {DiablonMotion::GUNLASTBOSS_TURNR, 0},
    /* MOTION_TURN_LEFT */
    {DiablonMotion::GUNLASTBOSS_TURNL4M, 0},
    {DiablonMotion::GUNLASTBOSS_TURNL, 0},
    /* MOTION_WIPE_START, MOTION_WIPE_ATTACK, MOTION_WIPE_END */
    {DiablonMotion::GUNLASTBOSS_WIPE0, 0},
    {DiablonMotion::GUNLASTBOSS_WIPE1, 0},
    {DiablonMotion::GUNLASTBOSS_WIPE2, 0},
    /* MOTION_BEAM_START */
    {DiablonMotion::GUNLASTBOSS_BEAM4M, 0},
    {DiablonMotion::GUNLASTBOSS_BEAM, 0},
    /* MOTION_BEAM_AIM */
    {DiablonMotion::GUNLASTBOSS_BEAMB4M, 0},
    {DiablonMotion::GUNLASTBOSS_BEAMB, 0},
    /* MOTION_BOMB_START */
    {DiablonMotion::GUNLASTBOSS_ESPHERE4M0, 0},
    {DiablonMotion::GUNLASTBOSS_ESPHERE0, 0},
    /* MOTION_BOMB_EXPLODE */
    {DiablonMotion::GUNLASTBOSS_ESPHERE4M1, 0},
    {DiablonMotion::GUNLASTBOSS_ESPHERE1, 0},
    /* MOTION_START, MOTION_TO_UNDER, MOTION_DEFEAT, MOTION_HIT */
    {DiablonMotion::GUNLASTBOSS_START, 0},
    {DiablonMotion::GUNLASTBOSS_DAMAGE, 0},
    {DiablonMotion::GUNLASTBOSS_END, 0},
    {DiablonMotion::GUNLASTBOSS_HIT, 0},
};

/* The ids of the model's frames: 0 to 8 give the matrices of the head (0 and 6), the charge
 * meters (1, 2), the shoulders (3, 4), the beam (5), the charge part and the barrier (7) and the
 * bomb (8); 9 to 12 those of m_effects; 13 to 20 those of the colliders. */
static const s32 s_frameIds[21] = {
    4032, 4060, 4070, 4046, 4056, 6000, 8000, 7000, 4010, 5001, 5002,
    5003, 5004, 4032, 4056, 4046, 4020, 4052, 4053, 4042, 4043,
};

static const ModelDesc s_modelDesc = {
    DiablonFile::GUNLASTBOSS_DFF,
    DiablonFile::GUNLASTBOSS_BON,
    s_motions,
    Body::MOTION_COUNT,
    s_frameIds,
    21,
};

/* Creates the other parts at the matrices of the model's frames (indices into s_frameIds), then
 * the effects and the colliders. diablon must be live. */
Body::Body(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Matrix34 *rootMatrix)
    : ModelBase(parent, "Body", diablon, &s_modelDesc, rootMatrix) {
    field_0x1C = FIELD_0X1C_1;
    CreateHead(this, diablon, GetFrameMatrix(0), GetFrameMatrix(6));
    CreateLeftChargeMeter(this, diablon, GetFrameMatrix(1));
    CreateRightChargeMeter(this, diablon, GetFrameMatrix(2));
    CreateShoulder(this, diablon, GetFrameMatrix(3));
    CreateShoulder(this, diablon, GetFrameMatrix(4));
    CreateCharge(this, diablon, GetFrameMatrix(7));
    CreateBarrier(this, diablon, GetFrameMatrix(7));
    StartEffects();
    CreateColliders();
}

/* The effect element behind m_defeatEffect is used only while it has not expired, and its locked
 * pointer is trusted to be non-null then (unchecked). */
Body::~Body() {
    StopEffects();
    if (!m_defeatEffect.expired()) {
        m_defeatEffect.lock()->Deactivate();
    }
}

/* m_diablon must be live, as must the bit flags that GetFlags returns. */
void Body::Update(float dt) {
    if (m_flags.Test(FLAG_TURN_BLEND)) {
        /* The angle to the target, as a fraction of 60 degrees, limited to 0.05 from the current
         * ratio and to at most 1. Diablon::GetTargetForwardDot returns the dot product of the
         * forward vector and the unit vector to the target (0 when the target is at the boss's
         * horizontal position, where that vector is zero), which std::acos expects in [-1, 1]
         * (unchecked). */
        float angle = std::acos(m_diablon->GetTargetForwardDot());
        float ratio = angle / DegreesToRadians(60.0f);
        m_blendRatio = Clamp(ratio, m_blendRatio - 0.05f, m_blendRatio + 0.05f);
        m_blendRatio = Min(m_blendRatio, 1.0f);
        SetBlendRatio(m_blendRatio);
    }

    ModelBase::Update(dt);
    if (GetFlags()->Test(3)) {
        m_diablon->m_flags.Set(Diablon::FLAG_BODY_MOTION_END);
    } else {
        m_diablon->m_flags.Reset(Diablon::FLAG_BODY_MOTION_END);
    }
    UpdateColliders();
    HandleMotionEvents();

    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    Line segment;
    segment.start = Vector3(m_diablon->m_position.x, 10.0f, m_diablon->m_position.z);
    segment.end = Vector3(m_diablon->m_position.x, -10.0f, m_diablon->m_position.z);
    CollisionResult *hit = collisionManager->FindNearestHit(&segment, COLLISION_QUERY_LAND,
                                                            CULLING_GROUP_GROUND_SEARCH, 0, 0);
    if (hit) {
        Vector3 position(m_diablon->m_position.x, 0.2f, m_diablon->m_position.z);
        Vector3 up(0.0f, 1.0f, 0.0f);
        AddShadow(position, up, 10.0f);
        delete hit;
    }
}

/* Plays the motion of most action kinds; TYPE_DEFEAT_START requests COMMON_EFFECT_BOSS_END and
 * SE_ZE066_DAMAGE3 instead. The casts trust m_type: TYPE_MOVE must be an ActionMove and TYPE_DAMAGE
 * an ActionDamage (unchecked). m_diablon, its m_params and m_controller must be live, and
 * TYPE_DAMAGE and TYPE_DEFEAT_START read the scale of the diablon's m_frameTime, which must point
 * at live storage. */
void Body::OnAction(const Action &action) {
    /* 0 while Diablon::FLAG_TO_UNDER is set and 1 while it is clear: selects one motion of each
     * pair below. */
    int variant = m_diablon->m_flags.Test(Diablon::FLAG_TO_UNDER) ? 0 : 1;
    m_flags.Reset(FLAG_TURN_BLEND);

    switch (action.m_type) {
    case Action::TYPE_IDLE:
        PlayMotion(MOTION_FLY + variant, 20.0f);
        break;
    case Action::TYPE_MOVE:
        switch (static_cast<const ActionMove &>(action).m_direction) {
        case ActionMove::DIRECTION_APPROACH:
            PlayMotion(MOTION_FLY_FORWARD, 30.0f);
            AudioManager::Instance()->Play(SE_ZE058_VERNIER2, &m_diablon->m_position, 0,
                                           SE_OPTION_POSITION);
            break;
        case ActionMove::DIRECTION_RETREAT:
            PlayMotion(MOTION_FLY_BACK, 30.0f);
            AudioManager::Instance()->Play(SE_ZE059_VERNIER3, &m_diablon->m_position, 0,
                                           SE_OPTION_POSITION);
            break;
        case ActionMove::DIRECTION_TURN_RIGHT:
            PlayBlend(MOTION_FLY + variant, MOTION_TURN_RIGHT + variant, 10.0f);
            m_flags.Set(FLAG_TURN_BLEND);
            m_blendRatio = 0.0f;
            break;
        default:
            PlayBlend(MOTION_FLY + variant, MOTION_TURN_LEFT + variant, 10.0f);
            m_flags.Set(FLAG_TURN_BLEND);
            m_blendRatio = 0.0f;
            break;
        }
        break;
    case Action::TYPE_WIPE_START:
        PlayMotion(MOTION_WIPE_START, 10.0f);
        break;
    case Action::TYPE_WIPE_ATTACK:
        PlayMotion(MOTION_WIPE_ATTACK, 0.0f);
        break;
    case Action::TYPE_WIPE_END:
        PlayMotion(MOTION_WIPE_END, 0.0f);
        break;
    case Action::TYPE_BEAM_START:
        PlayMotion(MOTION_BEAM_START + variant, 10.0f);
        CreateBeam(this, m_diablon, GetFrameMatrix(5));
        break;
    case Action::TYPE_BEAM_AIM:
        PlayMotion(MOTION_BEAM_AIM + variant, 0.0f);
        break;
    case Action::TYPE_BEAM_END:
        PlayMotion(MOTION_FLY + variant, 32.0f);
        break;
    case Action::TYPE_BOMB_START:
        PlayMotion(MOTION_BOMB_START + variant, 10.0f);
        CreateBomb(this, m_diablon, GetFrameMatrix(8));
        break;
    case Action::TYPE_BOMB_EXPLODE:
        PlayMotion(MOTION_BOMB_EXPLODE + variant, 0.0f);
        break;
    case Action::TYPE_BOMB_END:
        PlayMotion(MOTION_FLY + variant, 32.0f);
        break;
    case Action::TYPE_DAMAGE:
        PlayNodeBlend(MOTION_HIT, 4030);
        m_diablon->AddHp(-static_cast<const ActionDamage &>(action).m_damage);
        if (!m_diablon->m_flags.Test(Diablon::FLAG_FIRST_DAMAGE)) {
            m_diablon->m_flags.Set(Diablon::FLAG_FIRST_DAMAGE);
            MessageManager *manager = MessageManager::Instance();
            manager->EntryMessage(m_diablon->m_params->firstDamageMessageId1, 0, 1, 0);
            manager->EntryMessage(m_diablon->m_params->firstDamageMessageId2, 0, 0, 0);
        }
        CreateMaterialBlink(m_diablon->m_controller, &m_diablon->m_materialParam, 1.0f, 0.0f, 0.0f,
                            1.0f);
        break;
    case Action::TYPE_DEFEAT_START:
        m_defeatEffect =
            LaunchEffectFollowingMatrix(EFFECT_LAUNCHER_COMMON, GetFrameMatrix(8),
                                        COMMON_EFFECT_BOSS_END, &m_diablon->GetFrameTime()->scale);
        AudioManager::Instance()->Play(SE_ZE066_DAMAGE3, &m_diablon->m_position, 0,
                                       SE_OPTION_POSITION);
        break;
    case Action::TYPE_EVENT_INTRO:
        PlayMotion(MOTION_START, 0.0f);
        break;
    case Action::TYPE_EVENT_TO_UNDER:
        PlayMotion(MOTION_TO_UNDER, 0.0f);
        ReplaceColliders();
        break;
    case Action::TYPE_EVENT_DEFEAT:
        PlayMotion(MOTION_DEFEAT, 0.0f);
        break;
    }
}

/* The last attack window in this update selects the group of colliders.
 * Without one, SetAttackGroup receives -1. The play work and the payloads
 * of both event types must be present. */
void Body::HandleMotionEvents() {
    _stMtnPlayWork *control = GetPlayWork();
    int group = -1;
    unsigned short eventId;
    void *payload;
    while (stMtnGetEvent(control, 0, &eventId, &payload, 0)) {
        /* A null control continues with the same player's next event. */
        control = 0;
        switch (eventId) {
        case MOTION_EVENT_ATTACK_WINDOW:
            group = static_cast<const EnemyAttackWindow *>(payload)->group;
            break;
        case MOTION_EVENT_DISPLAY_FRAME:
            switch (static_cast<const EnemyDisplayEvent *>(payload)->id) {
            case EnemyDisplayEvent::DIABLON_DAMAGE:
                AudioManager::Instance()->Play(SE_ZE065_DAMAGE2, &m_diablon->m_position, 0,
                                               SE_OPTION_POSITION);
                Vibration::Start(12, Vibration::PAD_ALL);
                break;
            case EnemyDisplayEvent::DIABLON_WIPE_0:
                break;
            case EnemyDisplayEvent::DIABLON_WIPE_1:
                AudioManager::Instance()->Play(SE_ZE054_DOWN, &m_diablon->m_position, 0,
                                               SE_OPTION_POSITION);
                Vibration::StartWithPos(8, &m_diablon->m_position, Vibration::PAD_ALL);
                break;
            case EnemyDisplayEvent::DIABLON_WIPE_2:
                AudioManager::Instance()->Play(SE_ZE055_INMOTION, &m_diablon->m_position, 0,
                                               SE_OPTION_POSITION);
                break;
            case EnemyDisplayEvent::BOSS_END_VIBRATION:
                Vibration::Start(12, Vibration::PAD_ALL);
                break;
            }
            break;
        }
    }
    SetAttackGroup(group);
}

/* m_diablon and its m_effect must be live. */
void Body::StartEffects() {
    for (int i = 0; i < 4; i++) {
        Matrix34 *matrix = GetFrameMatrix(i + 9);
        m_effects[i] = m_diablon->m_effect->RequestEffect(matrix, DIABLON_EFFECT_JET);
    }
    m_sound = PlayLoopFollowing(SE_ZE056_VERNIER1_LP, &m_diablon->m_position, this);
}

/* As in the destructor, a locked effect that has not expired is trusted to be non-null. */
void Body::StopEffects() {
    for (int i = 0; i < 4; i++) {
        if (!m_effects[i].expired()) {
            m_effects[i].lock()->RequestStop();
            m_effects[i].reset();
        }
    }
    m_sound.Stop();
}

/* Moves each existing collider to the matrix of its frame. */
void Body::UpdateColliders() {
    /* The original fetches the manager here without using it. */
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    for (int i = 0; i < 8; i++) {
        if (m_colliders[i]) {
            Matrix34 *matrix = GetFrameMatrix(i + 13);
            Vector3 position = GetTranslation(matrix);
            m_colliders[i]->SetPosition(position);
        }
    }
}

/* m_diablon must be live: it becomes each collider's owner. */
void Body::CreateColliders() {
    /* The original fetches the resource manager here without using it. */
    ResourceManager *resources = ResourceManager::Instance();
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    for (int i = 0; i < 8; i++) {
        m_colliders[i] = manager->CreateSphere(g_zeroVector, s_colliders[i].radius, 0x202,
                                               CULLING_GROUP_BOSS, 0, m_diablon, g_zeroVector);
        if (m_colliders[i]) {
            m_colliders[i]->SetWantsHitInfo(true);
            m_attacks[i] = CreateAttack(m_colliders[i], s_colliders[i]);
        }
    }
}

/* Replaces the sphere collider of each entry whose replaceOnToUnder is set with the capsule that
 * CreateCapsule creates (rotated a quarter turn about x, offset by 80 along z, with 80 and the
 * entry's radius as its dimensions), and its attack object. */
void Body::ReplaceColliders() {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    for (int i = 0; i < 8; i++) {
        if (s_colliders[i].replaceOnToUnder) {
            m_colliders[i] = manager->CreateCapsule(
                g_zeroVector, 80.0f, s_colliders[i].radius,
                Angle3(DegreesToRadians(90.0f), DegreesToRadians(0.0f), DegreesToRadians(0.0f)),
                ROTATE_ORDER_XYZ, 0x202, CULLING_GROUP_BOSS, 0, m_diablon,
                Vector3(0.0f, 0.0f, 80.0f), g_zeroRotation, ROTATE_ORDER_XYZ);
            if (m_colliders[i].get()) {
                m_colliders[i]->SetWantsHitInfo(true);
                m_attacks[i] = CreateAttack(m_colliders[i], s_colliders[i]);
            }
        }
    }
}

/* Creates the attack object of collider and returns it. When the attack exists, an entry whose
 * receivesDamage is set reports hits to OnDamage, and both entries get the two empty callbacks
 * and m_diablon as the attack's owner. The callbacks hold the raw this pointer: the attack must
 * not invoke them after the Body is destroyed. */
boost::weak_ptr<CharaColliAttack>
Body::CreateAttack(const boost::shared_ptr<CharaColliBase> &collider, const ColliderDesc &desc) {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    boost::weak_ptr<CharaColliAttack> attack = manager->CreateAttack(collider);
    boost::shared_ptr<CharaColliAttack> locked = attack.lock();
    if (locked) {
        if (desc.receivesDamage) {
            locked->SetDamageCallback(ATTACK_LEVEL_1,
                                      AttackCallback(boost::bind(&Body::OnDamage, this, _1)));
        }
        locked->SetAttack(ATTACK_LEVEL_1, 1.0f, ATTACK_KIND_BODY,
                          AttackCallback(boost::bind(&Body::OnHitBefore, this, _1)),
                          AttackCallback(boost::bind(&Body::OnHitAfter, this, _1)));
        locked->m_owner = m_diablon;
    }
    return attack;
}

/* Gives the attack of each collider whose entry's attackGroup is group the m_strength 4, and the
 * others 1. A locked attack that has not expired is trusted to be non-null (unchecked). */
void Body::SetAttackGroup(int group) {
    for (int i = 0; i < 8; i++) {
        if (!m_attacks[i].expired()) {
            boost::shared_ptr<CharaColliAttack> attack = m_attacks[i].lock();
            if (s_colliders[i].attackGroup == group) {
                attack->m_strength = ATTACK_LEVEL_4;
            } else {
                attack->m_strength = ATTACK_LEVEL_1;
            }
        }
    }
}

void Body::OnHitBefore(AttackCallbackParam &param) {}

void Body::OnHitAfter(AttackCallbackParam &param) {}

/* Broadcasts the hit's damage to the parts as an ActionDamage through Executer::SendAction when the
 * diablon's m_executer is set, marks the hit (ATTACK_RESULT_DAMAGED), starts the hit effect at the
 * hit's position, calls AddScore with SCORE_GUN_BOSS_DAMAGE for the owner of the attacking object
 * when both still exist, and plays the hit sound. The damage is converted to s32, so it must be in
 * s32's range; m_diablon and its m_frameTime must be live (the hit effect gets the scale), and a
 * locked attack that has not expired is trusted to be non-null (unchecked). */
void Body::OnDamage(AttackCallbackParam &param) {
    if (m_diablon->m_executer) {
        m_diablon->m_executer->SendAction(ActionDamage(static_cast<s32>(param.m_damage)));
    }
    param.m_result = ATTACK_RESULT_DAMAGED;
    LaunchEffectAtDirection(EFFECT_LAUNCHER_COMMON, param.m_point, &param.m_normal,
                            COMMON_EFFECT_HIT_C, &m_diablon->GetFrameTime()->scale);
    if (!param.m_attacker.expired()) {
        boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock();
        boost::shared_ptr<CharInfo> owner = attack->m_owner.lock();
        if (owner) {
            AddScore(owner, SCORE_GUN_BOSS_DAMAGE);
        }
    }
    AudioManager::Instance()->Play(SE_ZE060_DAMAGE1, &m_diablon->m_position, 0, SE_OPTION_POSITION);
}

PartsBase *CreateBody(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                      Matrix34 *rootMatrix) {
    return new Body(parent, diablon, rootMatrix);
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss
