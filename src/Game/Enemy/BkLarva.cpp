/* BkLarvaGenerator, its base SetEnemyBase, and BkLarva, the BK_LARVA enemy (class names from the
 * names their constructors store); original filename unknown. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
/* FrameRotationAxes.h comes before EffectLauncher.h: the unit's .rodata starts with the zero
 * templates of ToRwV3d.h (USA (GUPE8P) 0x804C8380) and the type names of CharaColliBase.h and
 * TNumEdit.h, which all come with BkLarva.h, the axes and the zero template of EffectLauncher.h
 * (0x804C8464).
 * Matching workaround: EffectLauncher.h is included only for that template; nothing here uses the
 * header. Revisit when the header from which the original has it is found. */
#include "Game/System/AllocateMemory.h"
#include "Game/Enemy/BkLarva.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Enemy/EnemyFile.h"
#include "Game/Math/FrameRotationAxes.h"

#include "Game/Math/AngleConversion.h"
#include "Game/Common/AttackCallback.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Enemy/EnemyCharInfo.h"
#include "Game/Enemy/EnemyEffect.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyGroup.h"
#include "Game/Enemy/EnemyParamCommon.h"
#include "Game/Enemy/EnemyVacuumObject.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerManage.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/System/TBlockManage.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Common/Target.h"
#include "Game/System/Task.h"
#include "Game/Set/SetAdapter.h"
#include "Game/GameState/GameState.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionResultList.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Enemy/EnemyManager.h"
#include "Game/Enemy/EnemyMotionId.h"
#include "Game/Enemy/EnemyNode.h"
#include "Game/System/ClumpUtility.h"
#include "rw/rwcore.h"
#include "Game/Stage/StageManager.h"
#include "Game/Mission/EnemyMissionQuery.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Math/Random.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "boost/bind.hpp"
#include <cmath>
#include <cstring>
#include <cstdio>

using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionResultIterator;

_stMtnPlayWork *BkLarvaGenerator::s_motions[5];

int BkLarvaGenerator::s_count;

u32 BkLarvaGenerator::s_motionFrame;

const char *BkLarva::s_name = "BkLarva";

const char *SetEnemyBase::s_name = "SetEnemyBase";

SetEnemyBase::SetEnemyBase(Task *parent, SetAdapter *owner) : Task(parent) {
    m_name = s_name;
    m_owner = 0;
    m_blocks = 0;
    if (owner) {
        m_owner = owner;
        m_owner->AttachTask(this);
    }
}

SetEnemyBase::~SetEnemyBase() {
    if (m_blocks) {
        FreeMemory(m_blocks);
    }
    if (m_owner) {
        m_owner->DetachTask();
        m_owner = 0;
    }
}

void SetEnemyBase::Update(float dt) {
    if (m_owner) {
        if (m_owner->MustFinish()) {
            Finish();
            return;
        }
        if (m_owner->IsOutOfRange()) {
            Finish();
            return;
        }
    }
    UpdateBody(dt);
}

BkLarva::BkLarva(BkLarvaGenerator *generator, int index) : Task(generator), m_generator(generator) {
    m_name = s_name;
    m_index = index;
    m_motionIndex = index % 5;
    m_timer = RandomFloat();
    m_charInfo = CreateEnemyCharInfo(CharInfo::ID_BK_LARVA);
    m_charInfo->SetCommandHandler(CharCommandHandler(boost::bind(&BkLarva::OnCommand, this, _1)));
    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                              Target::Status::Vacuum | Target::Status::Homing |
                                  Target::Status::Weapon | Target::Status::GroupBk);
    m_target->SetFlags(Target::Status::Enabled);
    if (GetEnemyMissionMask() & (1 << Mission::Type::Hero)) {
        m_missionTarget =
            GiMissionTarget::Create(Mission::Type::Hero, GiMissionTarget::ORIENTATION_UPRIGHT);
        if (m_missionTarget) {
            m_missionTarget->SetVisible(true);
        }
    }
    m_model.Create(RESOURCE_BK_LARVA, BkLarvaFile::BKLARVA_DFF, 0);
    MotionTransform *transform =
        stMtnGetNodeTransform(BkLarvaGenerator::s_motions[m_motionIndex], BkLarvaNode::BODY);
    MotionMatrixToRwMatrix(&m_motionMatrix, &transform->matrix);
    SetSpawnPose();
    m_collision = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_charInfo, 6.0f, 0, CULLING_GROUP_ENEMY, 0, Vector3(0.0f, 6.0f, 0.0f));
    m_collision->SetWantsHitInfo(true);
    boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attackWeak =
        CharaColliManagerSingleton::Instance()->CreateAttack(m_collision);
    if (boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
            attackWeak.lock()) {
        attack->m_damage = 1.0f;
        attack->m_strength = ATTACK_LEVEL_1;
        attack->m_defense = ATTACK_LEVEL_1;
        attack->m_kindFlags = ATTACK_KIND_BODY;
        attack->m_attackEnabled = true;
        attack->m_hitBeforeCallback = AttackCallback(boost::bind(&BkLarva::OnHitBefore, this, _1));
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&BkLarva::OnDamage, this, _1));
    }
    if (m_generator->m_setData.appearType == BkLarvaSetData::APPEAR_DROP) {
        objRpClumpForAllAtomicsToHide(m_model.GetClump());
        if (m_missionTarget) {
            m_missionTarget->SetVisible(false);
        }
        m_useGravity = true;
        m_state = STATE_HIDDEN;
    } else {
        m_useGravity = false;
        m_state = STATE_WAIT;
    }
}

/* Stops the movement sound if it still plays, releasing its place in the generator's count. */
BkLarva::~BkLarva() {
    if (m_moveSound.m_owner) {
        m_generator->m_soundCount--;
        m_moveSound.Stop();
    }
}

/* Places the larva at a random point of the generator's disc: up to AppearRange from its centre
 * in a random direction, raised by Offset_Y for DROP, turned by the generator's rotation; the
 * larva takes the generator's rotation and starts at rest (behaviour inferred). */
void BkLarva::SetSpawnPose() {
    float range = m_generator->m_setData.appearRange;
    float distance = range * RandomFloat();
    float height = 0.0f;
    if (m_generator->m_setData.appearType == BkLarvaSetData::APPEAR_DROP) {
        height = m_generator->m_setData.offsetY;
    }
    Vector3 offset(distance, height, 0.0f);
    offset = RotateY(offset, RandomRange(0.0f, 2.0f * g_pi));
    offset = m_generator->m_rotationMatrix * offset;
    m_charInfo->m_position = m_generator->m_position + offset;
    m_charInfo->m_rotation = m_generator->m_rotation;
    m_charInfo->m_velocity.Clear();
}

/* Consume the movement delta once. Reaching or crossing the movement radius restores the
 * previous position but keeps the new velocity. The model follows the shared motion's body node,
 * shifted down by 2 before rotation. The target is at (0, 5, 0) in the model's frame. */
void BkLarva::UpdateMovement(float dt) {
    Vector3 previous(m_charInfo->m_position);
    m_charInfo->m_position += m_charInfo->m_velocity * dt;
    m_charInfo->m_position += m_charInfo->m_movementDelta;
    m_charInfo->m_movementDelta.Clear();
    if (m_useGravity) {
        m_charInfo->m_velocity.y -= g_enemyMoveParams[ENEMY_BK_LARVA].gravity * dt;
    }
    if (!m_generator->m_boundary.IsInMoveSphere(m_charInfo->m_position)) {
        m_charInfo->m_position = previous;
    }
    RwV3d position;
    position.x = m_charInfo->m_position.x;
    position.y = m_charInfo->m_position.y;
    position.z = m_charInfo->m_position.z;
    MotionTransform *transform =
        stMtnGetNodeTransform(BkLarvaGenerator::s_motions[m_motionIndex], BkLarvaNode::BODY);
    MotionMatrixToRwMatrix(&m_motionMatrix, &transform->matrix);
    RwMatrix *modelling = &m_model.GetFrame()->modelling;
    *modelling = m_motionMatrix;
    RwV3d lower;
    lower.x = 0.0f;
    lower.y = -2.0f;
    lower.z = 0.0f;
    RwMatrixTranslate(modelling, &lower, rwCOMBINEPOSTCONCAT);
    RwMatrixRotate(modelling, &s_zAxis, RadiansToDegrees(m_charInfo->m_rotation.z),
                   rwCOMBINEPOSTCONCAT);
    RwMatrixRotate(modelling, &s_xAxis, RadiansToDegrees(m_charInfo->m_rotation.x),
                   rwCOMBINEPOSTCONCAT);
    RwMatrixRotate(modelling, &s_yAxis, RadiansToDegrees(m_charInfo->m_rotation.y),
                   rwCOMBINEPOSTCONCAT);
    RwMatrixTranslate(modelling, &position, rwCOMBINEPOSTCONCAT);
    RwFrameUpdateObjects(m_model.GetFrame());
    RwV3d top;
    top.x = 0.0f;
    top.y = 5.0f;
    top.z = 0.0f;
    RwV3dTransformPoint(&top, &top, modelling);
    Vector3 targetPosition(top.x, top.y, top.z);
    m_target->SetPosition(targetPosition);
}

/* While hidden, a DROP larva counts down and falls only when the player is in search range. Once
 * visible it lands at the generator's height and starts the same wait and move cycle as a NORMAL
 * larva. It heads towards the player when in range and picks a random direction otherwise. Up to
 * three larvae per generator play their movement sounds at once. A hit makes the larva spin until
 * its timer expires, then it explodes (COMMON_EFFECT_BK_DEAD). */
void BkLarva::Update(float dt) {
    switch (m_state) {
    case STATE_HIDDEN:
        if (!m_generator->m_playerInSearchRange) {
            return;
        }
        if (m_timer < 0.0f) {
            objRpClumpForAllAtomicsToRender(m_model.GetClump());
            if (m_missionTarget) {
                m_missionTarget->SetVisible(true);
            }
            m_state = STATE_FALL;
        }
        break;
    case STATE_FALL:
        AccumulateCollisionPush();
        if (m_charInfo->m_position.y < m_generator->m_position.y) {
            m_charInfo->m_position.y = m_generator->m_position.y;
            m_charInfo->m_velocity.y = 0.0f;
            m_timer = RandomRange(1.0f, 2.0f);
            m_useGravity = false;
            m_state = STATE_WAIT;
        }
        break;
    case STATE_WAIT:
        AccumulateCollisionPush();
        if (m_timer < 0.0f) {
            m_timer = RandomRange(1.0f, 2.0f);
            if (m_generator->m_playerInSearchRange) {
                boost::weak_ptr<CharInfo> player =
                    PlayerManager::Instance()->GetPlayer(g_player1Id);
                boost::shared_ptr<CharInfo> character = player.lock();
                Vector3 direction(0.0f, 0.0f, 0.0f);
                if (character) {
                    direction = character->m_position - m_charInfo->m_position;
                }
                direction = m_generator->m_inverseRotation * direction;
                direction.y = 0.0f;
                direction.Normalize();
                float minSpeed = m_generator->GetMinMoveSpeed();
                direction = direction * RandomRange(minSpeed, m_generator->GetMaxMoveSpeed());
                direction = RotateY(direction,
                                    RandomRange(-10.0f * (g_pi / 180.0f), 10.0f * (g_pi / 180.0f)));
                m_charInfo->m_velocity = m_generator->m_rotationMatrix * direction;
            } else {
                float maxSpeed = m_generator->GetMaxMoveSpeed();
                Vector3 velocity(RandomRange(m_generator->GetMinMoveSpeed(), maxSpeed), 0.0f, 0.0f);
                velocity = RotateY(velocity, g_pi * (2.0f * RandomFloat()));
                m_charInfo->m_velocity = m_generator->m_rotationMatrix * velocity;
            }
            if (m_generator->m_soundCount < 3) {
                m_generator->m_soundCount++;
                m_moveSound =
                    PlayLoopFollowingByTable(SE_EN036_BKLARVA, &m_charInfo->m_position, this);
            }
            m_state = STATE_MOVE;
        }
        break;
    case STATE_MOVE:
        AccumulateCollisionPush();
        if (m_timer < 0.0f) {
            m_timer = RandomRange(0.5f, 1.0f);
            m_charInfo->m_velocity.Clear();
            if (m_moveSound.m_owner) {
                m_generator->m_soundCount--;
                m_moveSound.Stop();
            }
            m_state = STATE_WAIT;
        }
        break;
    case STATE_HIT:
        m_timer = 0.5f;
        m_useGravity = true;
        m_target->ClearFlags(Target::Status::Enabled);
        m_collision->Disable(-1);
        if (m_missionTarget) {
            m_missionTarget->SetVisible(false);
        }
        m_spinX = g_pi * (2.0f * (1.0f + RandomFloat()));
        m_spinZ = g_pi * (0.2f * (RandomFloat() - 0.5f));
        m_generator->m_larvaCount--;
        m_state = STATE_SPIN;
        break;
    case STATE_SPIN:
        if (m_timer < 0.0f) {
            RwMatrix *modelling = &m_model.GetFrame()->modelling;
            if (modelling) {
                Matrix34 matrix = ToMatrix34(modelling);
                AudioManager::Instance()->Play(SE_EN009_BKEXPLOSION, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                LaunchEnemyEffectAtMatrix(&matrix, COMMON_EFFECT_BK_DEAD);
            }
            Finish();
            return;
        }
        m_charInfo->m_rotation.x += m_spinX * dt;
        m_charInfo->m_rotation.z += m_spinZ * dt;
        if (g_gameState.clock.stageFrameCount & 1) {
            objRpClumpForAllAtomicsToHide(m_model.GetClump());
        } else {
            objRpClumpForAllAtomicsToRender(m_model.GetClump());
        }
        break;
    }
    UpdateMovement(dt);
    if (m_missionTarget && m_missionTarget->IsVisible()) {
        const Vector3 &position = m_charInfo->m_position + Vector3(0.0f, 10.0f, 0.0f);
        m_missionTarget->SetPosition(position);
    }
    m_timer -= dt;
}

/* The push direction includes the depth of the overlap. */
struct BkLarvaPush {
    BkLarvaPush() {}

    float depth;
    Vector3 direction;
};

/* Remove the component along the generator's up axis and weight each push by its share of
 * the total depth. Add half the sum to the movement delta. Only the first 15 accepted hits
 * contribute pushes. Later hits overwrite slot 15 and still add to the total (USA 0x8018A92C). */
void BkLarva::AccumulateCollisionPush() {
    if (!m_collision) {
        return;
    }
    SonicteamUSA::System::Collision::CollisionResultList *hits = m_collision->GetHits();
    if (hits && hits->Size() > 0) {
        CollisionResultIterator it(hits->Begin());
        static BkLarvaPush s_pushes[16];
        static int s_count = 0;
        s_count = 0;
        float total = 0.0f;
        for (; it != hits->End(); ++it) {
            CollisionDetail *detail = (*it)->GetDetail();
            if (!detail || (*it)->GetRangeFlags() == 0 ||
                ((*it)->GetRangeFlags() & 0x140000) != 0) {
                continue;
            }
            Vector3 direction = detail->GetFaceNormal();
            direction = m_generator->m_inverseRotation * direction;
            direction.y = 0.0f;
            float depth = detail->m_info.GetSeparation();
            direction *= -depth;
            direction = m_generator->m_rotationMatrix * direction;
            total += depth;
            s_pushes[s_count].depth = depth;
            s_pushes[s_count].direction = direction;
            if (++s_count >= 16) {
                s_count = 15;
            }
        }
        if (s_count != 0) {
            for (int i = 0; i < s_count; i++) {
                m_charInfo->m_movementDelta +=
                    s_pushes[i].direction * (s_pushes[i].depth / total) * 0.5f;
            }
        }
    }
}

/* The model a vacuumed larva leaves behind: its single part. */
static const EnemyModelPartDesc s_vacuumModelParts[1] = {
    {BkLarvaFile::BKLARVA_DFF, -1},
};

/* A VacuumCommand passes the model to CreateEnemyVacuumObject when creation succeeds. It reports
 * the death for the generator's owner, adding ENEMY_COUNT_BY_PLAYER when IsPlayerOrOption holds for
 * the attacker, lowers the remaining count and finishes the larva. Every command is then marked
 * received, so the original's fallback never runs. */
void BkLarva::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_VACUUM: {
        VacuumCommand &vacuum = static_cast<VacuumCommand &>(command);
        ResourceManager *resources = ResourceManager::Instance();
        unsigned int boneId = resources->GetBoneId(RESOURCE_BK_LARVA, BkLarvaFile::BKLARVA_BON);
        u32 motionId = resources->GetMotionId(RESOURCE_BK_LARVA, BkLarvaFile::BKLARVA_MTP);
        boost::shared_ptr<EnemyRender> model = EnemyRender::Create(
            RESOURCE_BK_LARVA, EnemyModelDesc(s_vacuumModelParts, 1), boneId, motionId);
        if (model) {
            model->PlayMotion(BKLARVA_MOVE, 30.0f);
            CreateEnemyVacuumObject(&vacuum, model, &m_charInfo->m_position,
                                    &m_charInfo->m_rotation, true);
        }
        unsigned int flags = ENEMY_COUNT_DEAD;
        if (boost::shared_ptr<CharInfo> attacker = vacuum.GetOwner().lock()) {
            AddScore(attacker, SCORE_BK_LARVA);
            if (IsPlayerOrOption(attacker)) {
                flags |= ENEMY_COUNT_BY_PLAYER;
            }
        }
        EnemyManager::Instance()->UpdateCounts(m_generator->m_owner, ENEMY_GROUP_BK, flags);
        m_generator->m_larvaCount--;
        Finish();
        break;
    }
    }
    command.m_flags |= CharCommand::FLAG_RECEIVED;
    if (!(command.m_flags & CharCommand::FLAG_RECEIVED)) {
        command.Execute(boost::weak_ptr<CharInfo>(m_charInfo));
    }
    if (!(command.m_flags & CharCommand::FLAG_RECEIVED)) {
        printf("Command isn't Received ! : (%d)%s\n", command.m_type, command.GetName());
    }
}

/* Records where the hit came from: param.m_direction = the hit point minus the attacker's
 * position. */
void BkLarva::OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> attacker = param.m_attacker.lock()->m_owner.lock();
    param.m_direction = param.m_point - attacker->m_position;
}

/* The larva is hit: it is knocked away (away from the hit and up when the generator's up direction
 * points mostly up, along that up direction otherwise unless it points below -0.001), faces the
 * hit, plays one of two sounds and COMMON_EFFECT_HIT_AA, reports the kill as the VacuumCommand does
 * and enters STATE_HIT. Parameter row 9 of the enemy tables is the larva's. */
void BkLarva::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;
    Vector3 velocity(0.0f, 0.0f, 0.0f);
    if (m_generator->m_up.y > 0.8f) {
        velocity = param.m_direction;
        velocity.y = 0.0f;
        velocity *= g_enemyKnockbackParams[ENEMY_BK_LARVA].speed;
        velocity.y = 0.5f * (g_enemyMoveParams[ENEMY_BK_LARVA].gravity *
                             g_enemyKnockbackParams[ENEMY_BK_LARVA].verticalScale);
    } else if (m_generator->m_up.y >= -0.001f) {
        velocity = m_generator->m_up;
        velocity *= 20.0f;
    }
    m_charInfo->m_velocity = velocity;
    m_charInfo->m_rotation.y = std::atan2(param.m_direction.x, param.m_direction.z);
    if (static_cast<int>(2.0f * RandomFloat()) != 0) {
        AudioManager::Instance()->Play(SE_EN004_BKDAMAGE1, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
    } else {
        AudioManager::Instance()->Play(SE_EN005_BKDAMAGE2, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
    }
    LaunchEnemyEffectAtDirection(param.m_point, &param.m_normal, COMMON_EFFECT_HIT_AA);
    unsigned int flags = ENEMY_COUNT_DEAD;
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
        param.m_attacker.lock();
    if (attack) {
        boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock();
        if (attacker) {
            AddScore(attacker, SCORE_BK_LARVA);
            if (IsPlayerOrOption(attacker)) {
                flags |= ENEMY_COUNT_BY_PLAYER;
            }
        }
    }
    EnemyManager::Instance()->UpdateCounts(m_generator->m_owner, ENEMY_GROUP_BK, flags);
    m_state = STATE_HIT;
}

const char *BkLarvaGenerator::s_name = "BkLarvaGenerator";

BkLarvaGenerator::BkLarvaGenerator(Task *parent, SetAdapter *owner)
    : SetEnemyBase(parent, owner), m_moveSpeedRange(20.0f), m_spawnCount(0), m_soundCount(0) {
    m_name = s_name;
    m_charInfo = CreateEnemyCharInfo(CharInfo::ID_BK_LARVA);
    m_owner->SetCharInfo(m_charInfo);
    m_owner->KeepState();
    m_charInfo->SetCommandHandler(
        CharCommandHandler(boost::bind(&BkLarvaGenerator::OnCommand, this, _1)));
    m_state = STATE_WAIT_RESOURCES;
    m_playerInSearchRange = false;
    if (s_count == 0) {
        ResourceManager *resources = ResourceManager::Instance();
        unsigned int boneId = resources->GetBoneId(RESOURCE_BK_LARVA, BkLarvaFile::BKLARVA_BON);
        u16 motion = resources->GetMotionId(RESOURCE_BK_LARVA, BkLarvaFile::BKLARVA_MTP);
        for (int i = 0; i < 5; i++) {
            _stMtnPlayWork *work = stMtnCreatePlayWork(boneId, 1);
            if (work) {
                stMtnRequestCurrentFrame(work, 0, 12.0f * i);
                stMtnRequestFrameSpeed(work, 0, 1.0f + (0.2f * RandomFloat() - 0.1f));
                stMtnRequestSingleMotion(work, motion);
                s_motions[i] = work;
            }
        }
    }
    s_count++;
    ReadOwner(m_owner);
}

BkLarvaGenerator::~BkLarvaGenerator() {
    SaveState();
    if (m_owner && m_larvaCount <= 0) {
        m_owner->ClearFlags(SetAdapter::FLAG_SAVED);
        m_owner->SetFlags(SetAdapter::FLAG_KEEP_STATE_ON_CONTINUE);
        m_owner->DeactivateAndKeepState();
    }
    FinishDescendants();
    if (--s_count == 0) {
        for (int i = 4; i >= 0; i--) {
            stMtnDestroyPlayWork(s_motions[i]);
        }
    }
}

/* ReadOwner uses this count as Num the next time the generator is loaded. */
void BkLarvaGenerator::SaveState() {
    if (!m_owner) {
        return;
    }
    if (m_owner->m_adapterState == 0) {
        SBkLarvaStateData *state = new SBkLarvaStateData(m_larvaCount);
        if (state) {
            m_owner->SetState(state);
        }
    } else {
        SBkLarvaStateData *state = dynamic_cast<SBkLarvaStateData *>(m_owner->m_adapterState);
        if (state) {
            state->larvaCount = m_larvaCount;
        }
    }
}

void BkLarvaGenerator::UpdateBody(float dt) {
    int index;

    SaveState();
    switch (m_state) {
    case STATE_WAIT_RESOURCES:
        if (ResourceManager::Instance()->GetLoadState(RESOURCE_BK_LARVA) ==
                Resource::LOAD_FINISHED &&
            IsStageInitialized()) {
            Vector3 position;
            m_owner->GetPosition(&position);
            m_blockCount = TBlockManage::s_instances[0]->FindBlocks(&m_blocks, &position);
            m_state = STATE_WAIT_BLOCKS;
        }
        break;
    case STATE_WAIT_BLOCKS: {
        bool loaded = false;
        for (int i = 0; i < m_blockCount; i++) {
            if (TBlockManage::s_instances[0]->IsLoaded(m_blocks[i])) {
                loaded = true;
                break;
            }
        }
        if (!loaded) {
            break;
        }
        if (m_blocks) {
            FreeMemory(m_blocks);
            m_blocks = 0;
        }
        m_state = STATE_SPAWN;
    }
    // Fall through and spawn the first larva in the same update.
    case STATE_SPAWN:
        index = m_spawnCount;
        m_spawnCount++;
        new BkLarva(this, index);
        if (m_spawnCount >= m_setData.num) {
            m_state = STATE_WATCH;
        }
        break;
    case STATE_WATCH: {
        if ((g_gameState.clock.stageFrameCount & 7) == 0) {
            boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
            boost::shared_ptr<CharInfo> character = player.lock();
            if (character) {
                m_playerInSearchRange = m_boundary.IsInSearchRange(character->m_position);
            }
        }
        if (s_motionFrame != g_gameState.clock.stageFrameCount) {
            s_motionFrame = g_gameState.clock.stageFrameCount;
            float speed = 60.0f * dt + 0.000001f;
            for (int i = 0; i < 5; i++) {
                stMtnRequestFrameSpeed(s_motions[i], 0, speed);
                stMtnUpdatePlayWork(s_motions[i]);
            }
        }
        int count = 0;
        CountDescendants(&count);
        if (count == 0) {
            Finish();
        }
        break;
    }
    }
}

void BkLarvaGenerator::ResetFromOwner(SetAdapter *owner) {
    FinishDescendants();
    ReadOwner(owner);
    m_spawnCount = 0;
    m_state = STATE_WAIT_RESOURCES;
}

void BkLarvaGenerator::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_position);
    owner->GetRotation(&m_rotation);
    owner->GetParams(&m_setData, sizeof(m_setData));
    m_boundary.Setup(m_position, m_rotation, m_setData);
    m_charInfo->m_position = m_position;
    m_charInfo->m_rotation = m_rotation;
    if (owner->m_adapterState != 0) {
        SBkLarvaStateData *state = dynamic_cast<SBkLarvaStateData *>(owner->m_adapterState);
        if (state) {
            m_setData.num = state->larvaCount;
        }
    }
    m_larvaCount = m_setData.num;
    m_rotationMatrix.SetIdentity();
    m_rotationMatrix.RotateZ(m_rotation.z);
    m_rotationMatrix.RotateX(m_rotation.x);
    m_rotationMatrix.RotateY(m_rotation.y);
    m_up = m_rotationMatrix * Vector3(0.0f, 1.0f, 0.0f);
    m_inverseRotation = m_rotationMatrix.Inverse();
}

void BkLarvaGenerator::OnCommand(CharCommand &command) {
    if (command.m_type == CharCommand::TYPE_GENERATE) {
        command.m_flags |= CharCommand::FLAG_RECEIVED;
    }
}

float BkLarvaGenerator::GetMinMoveSpeed() const {
    return 12.5f * m_setData.moveSpeedRatio;
}

static const char *s_appearTypeLabels[2] = {
    "AppearType : NORMAL",
    "AppearType : DROP",
};

/* Label callback of the AppearType (9) and Offset_Y (10) entries (name inferred): AppearType's
 * label records its value, and Offset_Y is labelled only for DROP (1); other entries get an empty
 * label. */
const char *GetBkLarvaParamLabel(GadgetParamCursor *cursor) {
    static int s_appearType = BkLarvaSetData::APPEAR_NORMAL;
    switch (cursor->m_index) {
    case 9:
        s_appearType = cursor->m_value;
        return s_appearTypeLabels[cursor->m_value];
    case 10:
        if (s_appearType == BkLarvaSetData::APPEAR_DROP) {
            return "Offset_Y";
        }
        break;
    }
    return "";
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "Num", 10, 1, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "AppearRange", 0, 0, 0, 30.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetBkLarvaParamLabel, 0},
    {PARAM_SINGLE, "Offset_Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetBkLarvaParamLabel, 0},
    {PARAM_END},
};

void BkLarvaGenerator::Initialize() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_BK_LARVA, new ResourceOneFile("enemy/BkLarvaData.one", false));
}

void BkLarvaGenerator::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BK_LARVA);
}

void BkLarvaGenerator::Create(SetAdapter *owner) {
    new BkLarvaGenerator(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

/* Descriptor for the "BK_LARVA" gadget type (name inferred). */
GadgetTypeInfo g_bkLarvaGadgetTypeInfo = {
    "BK_LARVA",
    BkLarvaGenerator::Initialize,
    BkLarvaGenerator::Finalize,
    BkLarvaGenerator::Create,
    0,
    0,
    0x91,
    2,
    0,
    5,
    s_paramInfo,
};
