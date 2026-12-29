/* BkChaos, the BK_CHAOS enemy (class names from RTTI); original filename unknown. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The chibis' command handler and the callbacks of their attack objects are boost::function objects
 * built with boost::bind(&BkChibiChaos::method, this, _1); their managers, invokers and copy
 * functions come from the boost headers. */
/* Matching workaround: CharaColliBaseCharInfo.h and TNumEdit.h are included only for the RTTI
 * records that their never-called stand-in functions emit (see the notes there); no code in this
 * file uses them. CharaColliBaseCharInfo.h comes first, in the order their names appear in the
 * unit's .rodata (USA (GUPE8P) 0x804FD518: CharaColliBase, then TNumEdit). Revisit when the
 * original inline functions or their real callers are recovered. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/BkChaos.h"
#include "Game/AdjustAngle.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/EffectElement.h"
#include "Game/AngleConversion.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyEffect.h"
#include "Game/EnemyMotionEventArg.h"
#include "Game/EnemyVacuumObject.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/MotionUtility.h"
#include "Game/CharCommonCommand.h"
#include "Game/ResourceOneFile.h"
#include "Game/TextureUVAnimManager.h"
#include "Game/ResourceManager.h"
#include "Game/EnemyRender.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/Target.h"
#include "Game/RangeCylinderShape.h"
#include "Game/RangeSphereShape.h"
#include "Game/CharaColliManager.h"
#include "Game/EnemyModel.h"
#include "Game/EnemyMotion.h"
#include "Game/EnemyMotionId.h"
#include "Game/fn_8041116C_matrix_stack.h"
#include "Game/MotionControl.h"
#include "Game/NearZero.h"
#include "Game/Random.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

#include <cmath>
#include <cstdio>

using SonicteamUSA::System::Range::RangeCylinderShape;
using SonicteamUSA::System::Range::RangeDesc;
using SonicteamUSA::System::Range::RangeSphereShape;

namespace BkChaos {

/* The motion sequences of the enemy, in the order of its MOTION_ constants (names inferred). */
const MotionSequenceEntry s_waitMotions[1] = {
    {CHAOS_WATER, -1, -1, 10, MOTION_LOOP},
};
const MotionSequenceEntry s_damageMotions[1] = {
    {CHAOS_WATER, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_attackRollingMotions[1] = {
    {CHAOS_ROT, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_attackStrechMotions[1] = {
    {CHAOS_ATTACK, -1, -1, 10, MOTION_ONCE},
};
const MotionSequence s_motionSequences[4] = {
    {s_waitMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_damageMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_attackRollingMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_attackStrechMotions, 1, NEXT_SEQUENCE_DEFAULT},
};
const MotionSequenceTable s_motionTable = {s_motionSequences, 4};

/* Scales m_bodyScale into the distance within which IsTargetInRollingRange picks AttackRolling
 * (name inferred). */
static const float s_rollingRange = MetersToUnits(5.0f);

/* Clump index and parent frame ID for each part of the chibi. The last two parts attach
 * to frame 2000 on the first. */
const EnemyModelPartDesc s_chibiModelParts[3] = {
    {9, -1},
    {10, 2000},
    {6, 2000},
};

/* Creates the character info (type 0xA3) with OnCommand as its command handler at the owner's
 * position, the model (resource key RESOURCE_BK_CHAOS), and, with the collision data 0xD of that
 * key, the collision probe with OnHitBefore, OnHitAfter and OnDamage as its attack object's
 * callbacks, then the target, and adds itself to the owner's list. With the owner's shape type
 * SHAPE_CHIBI it starts in STATE_FLOAT at a random point around the owner (PlaceAtRandomPosition);
 * with SHAPE_OYA it starts joined to the owner (STATE_IN_BODY, hidden, collision and target
 * off). */
BkChibiChaos::BkChibiChaos(BkChaos *owner) : m_owner(owner), m_flags(0) {
    m_charInfo = CreateEnemyCharInfo(CharInfo::ID_BK_CHAOS);
    m_charInfo->SetCommandHandler(
        CharCommandHandler(boost::bind(&BkChibiChaos::OnCommand, this, _1)));
    m_charInfo->m_position = m_owner->GetHomePosition();
    m_model = EnemyRender::Create(RESOURCE_BK_CHAOS, EnemyModelDesc(s_chibiModelParts, 3));
    if (m_model) {
        m_model->SetModelPose(m_charInfo->m_position, m_charInfo->m_rotation);
        m_model->UpdateModel();
    }
    /* BKCHIBICHAOS.CCL */
    const RangeDesc *ranges = GetEnemyCollisionData(RESOURCE_BK_CHAOS, 0xD);
    if (m_model && m_charInfo && ranges != 0) {
        m_colli = CharaColliManagerSingleton::Instance()->Create(m_charInfo, ranges,
                                                                 CULLING_GROUP_ENEMY, 0);
        m_colli->SetWantsHitInfo(true);

        boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attackWeak =
            CharaColliManagerSingleton::Instance()->CreateAttack(m_colli);
        if (boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
                attackWeak.lock()) {
            attack->SetAttack(ATTACK_LEVEL_1, 1.0f, ATTACK_KIND_BODY,
                              AttackCallback(boost::bind(&BkChibiChaos::OnHitBefore, this, _1)),
                              AttackCallback(boost::bind(&BkChibiChaos::OnHitAfter, this, _1)));
            attack->SetDamageCallback(
                ATTACK_LEVEL_1, AttackCallback(boost::bind(&BkChibiChaos::OnDamage, this, _1)));
        }
    }
    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                              Target::Status::Vacuum | Target::Status::Homing |
                                  Target::Status::Weapon | Target::Status::GroupBk);
    m_owner->m_chibis.push_back(this);
    if (m_owner->m_setData.shapeType == BkChaos::SHAPE_CHIBI) {
        m_state = STATE_FLOAT;
        PlaceAtRandomPosition();
        m_destination = Vector3(RandomRange(10.0f, m_owner->GetMoveRange()), 0.0f, 0.0f);
        m_destination = RotateY(m_destination, RandomRange(0.0f, 2.0f * g_pi));
        m_destination.y = RandomRange(m_owner->m_moveHeightMin, m_owner->m_moveHeightMax);
        m_colli->Enable(-1);
        m_target->SetFlags(Target::Status::Enabled);
        m_model->Show();
    } else {
        m_state = STATE_IN_BODY;
        m_colli->Disable(-1);
        m_target->ClearFlags(Target::Status::Enabled);
        m_model->Hide();
        m_owner->m_combinedCount++;
    }
}

/* Removes the chibi from its owner's list. */
BkChibiChaos::~BkChibiChaos() {
    m_owner->m_chibis.remove(this);
}

Vector3 BkChibiChaos::GetRandomPosition() {
    Vector3 position(RandomRange(10.0f, m_owner->GetMoveRange()), 0.0f, 0.0f);
    position = RotateY(position, RandomRange(0.0f, 2.0f * g_pi));
    position.x += m_owner->GetHomePosition().x;
    position.y = RandomRange(m_owner->m_moveHeightMin, m_owner->m_moveHeightMax);
    position.z += m_owner->GetHomePosition().z;
    return position;
}

void BkChibiChaos::PlaceAtRandomPosition() {
    m_charInfo->m_position = GetRandomPosition();
    Angle2 angles = ForwardToAngles(m_charInfo->m_position - m_owner->GetHomePosition());
    m_charInfo->m_rotation.x = angles.x;
    m_charInfo->m_rotation.y = angles.y;
}

/* The chibi's update (behaviour inferred). FLAG_VACUUMED (a vacuum took it) deletes it.
 * STATE_FLOAT drifts around the owner near m_destination, kept apart from the other chibis, within
 * the owner's move range and between its two heights. FLAG_COMBINE (set by
 * BkChaos::StartCombine) moves it to STATE_COMBINE. STATE_COMBINE flies to the owner's frame
 * 0x1773 within the set data's CombineTime; on arrival the chibi is hidden, its collision and
 * target are turned off, the owner counts it in m_combinedCount and it waits in STATE_IN_BODY. In
 * STATE_IN_BODY, FLAG_RELEASE (BkChaos::ReleaseChibis) releases it at frame 0x1773 towards a new
 * point (STATE_RELEASE), from which it moves on to STATE_COMBINE once within 5 units of that
 * point. STATE_DEAD (hit, or set by BkChaos::OnDamage when the enemy dies) ends it with effect
 * 0x2D0. */
void BkChibiChaos::Update(float dt) {
    if (m_flags & FLAG_VACUUMED) {
        delete this;
        return;
    }
    switch (m_state) {
    case STATE_FLOAT: {
        float turn = dt * DegreesToRadians(0.5f);
        m_destination = RotateY(m_destination, RandomRange(-turn, turn));
        m_destination.y = 0.8f * m_destination.y +
                          0.2f * RandomRange(m_owner->m_moveHeightMin, m_owner->m_moveHeightMax);
        Vector3 target(m_owner->GetHomePosition());
        target.x += m_destination.x;
        target.y = m_destination.y;
        target.z += m_destination.z;
        m_charInfo->m_acceleration = target - m_charInfo->m_position;
        m_charInfo->m_acceleration *= RandomRange(0.0f, 1.0f);
        for (std::list<BkChibiChaos *>::iterator it = m_owner->m_chibis.begin();
             it != m_owner->m_chibis.end();) {
            BkChibiChaos *other = *it++;
            if (other == this) {
                continue;
            }
            Vector3 offset(m_charInfo->m_position - other->m_charInfo->m_position);
            float distance = offset.Length();
            if (distance > 0.1f && distance < 50.0f) {
                m_charInfo->m_acceleration += offset.Normalized() * 10.0f / distance;
            }
        }
        IntegrateMotion(&m_charInfo->m_position, &m_charInfo->m_velocity,
                        &m_charInfo->m_acceleration, 0.1f, dt);
        Angle2 angles = ForwardToAngles(m_charInfo->m_velocity);
        m_charInfo->m_rotation.x = LerpAngle(m_charInfo->m_rotation.x, angles.x, 0.1f);
        m_charInfo->m_rotation.y = LerpAngle(m_charInfo->m_rotation.y, angles.y, 0.1f);
        Vector3 fromOwner(m_charInfo->m_position - m_owner->GetHomePosition());
        fromOwner.y = 0.0f;
        if (fromOwner.Length() > m_owner->GetMoveRange()) {
            Vector3 position(fromOwner.Normalized() * m_owner->GetMoveRange() +
                             m_owner->GetHomePosition());
            m_charInfo->m_position.x = position.x;
            m_charInfo->m_position.z = position.z;
        }
        if (m_charInfo->m_position.y < m_owner->m_moveHeightMin) {
            m_charInfo->m_position.y = m_owner->m_moveHeightMin;
            m_charInfo->m_velocity.y = 0.0f;
        }
        if (m_owner->m_moveHeightMax < m_charInfo->m_position.y) {
            m_charInfo->m_position.y = m_owner->m_moveHeightMax;
            m_charInfo->m_velocity.y = 0.0f;
        }
        if (m_flags & FLAG_COMBINE) {
            m_state = STATE_COMBINE;
        }
        break;
    }
    case STATE_COMBINE: {
        Vector3 toOwner(m_owner->GetBodyPosition() - m_charInfo->m_position);
        Vector3 velocity(toOwner.Normalized() * m_owner->GetMoveRange() /
                         m_owner->GetCombineTime());
        m_charInfo->m_velocity = velocity;
        IntegrateMotion(&m_charInfo->m_position, &m_charInfo->m_velocity, &g_zeroVector, 0.1f, dt);
        Angle2 angles = ForwardToAngles(m_charInfo->m_velocity);
        m_charInfo->m_rotation.x = LerpAngle(m_charInfo->m_rotation.x, angles.x, 0.1f);
        m_charInfo->m_rotation.y = LerpAngle(m_charInfo->m_rotation.y, angles.y, 0.1f);
        if (toOwner.Length() < dt * velocity.Length()) {
            m_colli->Disable(-1);
            m_target->ClearFlags(Target::Status::Enabled);
            m_model->Hide();
            m_state = STATE_IN_BODY;
            m_owner->m_combinedCount++;
            AudioManager::Instance()->Play(SE_EN110_CHAOS2, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
        break;
    }
    case STATE_RELEASE: {
        Vector3 toPoint(m_destination - m_charInfo->m_position);
        float distance = toPoint.Length();
        if (distance > 0.01f) {
            float speed = distance / 0.9f;
            speed = Min(speed, m_owner->GetMoveRange() / m_owner->GetCombineTime());
            Vector3 velocity(toPoint * speed / distance);
            if (!IsZero(dt)) {
                m_charInfo->m_acceleration = (velocity - m_charInfo->m_velocity) / dt;
            } else {
                m_charInfo->m_acceleration.Clear();
            }
        } else {
            m_charInfo->m_acceleration.Clear();
        }
        IntegrateMotion(&m_charInfo->m_position, &m_charInfo->m_velocity,
                        &m_charInfo->m_acceleration, 0.1f, dt);
        Angle2 angles = ForwardToAngles(m_charInfo->m_velocity);
        m_charInfo->m_rotation.x = LerpAngle(m_charInfo->m_rotation.x, angles.x, 0.1f);
        m_charInfo->m_rotation.y = LerpAngle(m_charInfo->m_rotation.y, angles.y, 0.1f);
        if (distance < 5.0f) {
            m_state = STATE_COMBINE;
        }
        break;
    }
    case STATE_IN_BODY:
        if (m_flags & FLAG_RELEASE) {
            m_flags &= ~FLAG_RELEASE;
            m_colli->Enable(-1);
            m_target->SetFlags(Target::Status::Enabled);
            m_model->Show();
            m_owner->m_combinedCount--;
            m_charInfo->m_position = m_owner->GetBodyPosition();
            m_destination = GetRandomPosition();
            m_state = STATE_RELEASE;
            break;
        }
        return;
    case STATE_DEAD:
        LaunchEnemyEffectAtPosition(m_charInfo->m_position, 0x2D0);
        delete this;
        return;
    }
    m_model->SetAlpha(m_owner->GetAlpha());
    m_model->SetModelPose(m_charInfo->m_position, m_charInfo->m_rotation);
    m_model->UpdateModel();
    m_target->SetPosition(m_charInfo->m_position);
}

/* Stores the hit position relative to the attacker's position in m_direction. */
void BkChibiChaos::OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    boost::shared_ptr<CharInfo> attacker = param.m_attacker.lock()->m_owner.lock();
    param.m_direction = param.m_point - attacker->m_position;
}

/* A hit with damage (m_damage above zero) counts the chibi as taken (m_killedChibiCount), damages
 * the owner through OnChibiLost and sets the chibi's state to STATE_DEAD; such a hit gets
 * ATTACK_RESULT_DAMAGED, any other is ignored (ATTACK_RESULT_IGNORED). */
void BkChibiChaos::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    if (param.m_damage > 0.0f) {
        param.m_result = ATTACK_RESULT_DAMAGED;
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
            param.m_attacker.lock();
        if (attack.get() != 0) {
            boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock();
            m_owner->m_killedChibiCount++;
            m_owner->OnChibiLost(attacker);
            m_owner->StartCombine();
        }
        m_state = STATE_DEAD;
    } else {
        param.m_result = ATTACK_RESULT_IGNORED;
    }
}

/* For a VacuumCommand the model, when there is one, is pulled in by an EnemyVacuumObject, the
 * vacuum's owner damages the BkChaos through OnChibiLost, and FLAG_VACUUMED is set. Other commands
 * are executed on the chibi's character info; one still not received after that is marked received
 * and reported. */
void BkChibiChaos::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_VACUUM: {
        VacuumCommand &vacuum = static_cast<VacuumCommand &>(command);
        if (m_model.get() != 0) {
            CreateEnemyVacuumObject(&vacuum, m_model, &m_charInfo->m_position,
                                    &m_charInfo->m_rotation, true);
            boost::shared_ptr<CharInfo> attacker = vacuum.GetOwner().lock();
            m_owner->OnChibiLost(attacker);
            m_owner->StartCombine();
            m_flags |= FLAG_VACUUMED;
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    }
    if (!(command.m_flags & CharCommand::FLAG_RECEIVED)) {
        command.Execute(boost::weak_ptr<CharInfo>(m_charInfo));
    }
    if (!(command.m_flags & CharCommand::FLAG_RECEIVED)) {
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        printf("Command isn't Received ! : (%d)%s\n", command.m_type, command.GetName());
    }
}

/* CreateRender registers this callback on frame 0x1773 with &m_bodyScale. It scales
 * the current matrix by the size factor (name inferred). */
static void ScaleChaosBody(_stMtnCallbackParam *data) {
    float size = *static_cast<float *>(data->argument);
    Vector3 scale(size, size, size);
    MatrixStack *stack = g_motionMatrixStack;
    stack->matrices[stack->top].Scale(scale);
}

/* Motion callback of model frame 0xFA0 (registered with the motion control; name inferred): moves
 * the frame to the translation of frame 0xBB8. */
static void CopyNodePosition(_stMtnCallbackParam *data) {
    MotionTransform *transform =
        stMtnGetNodeTransform(static_cast<_stMtnPlayWork *>(data->argument), 0xBB8);
    Vector3 translation;
    MotionMatrixGetTranslation(&translation, &transform->matrix);
    data->matrix->values[0][3] = translation.x;
    data->matrix->values[1][3] = translation.y;
    data->matrix->values[2][3] = translation.z;
}

/* Motion callback for arm frames 0x1776 and 0x1774 (name inferred). In display state 1,
 * turn the arm towards the destination. Clamp the target pitch to [-80, 40] degrees and
 * yaw to [-60, 60]. While m_armStretchCount counts down, the target scale along Z is the
 * distance divided by (50 * m_bodyScale), with a minimum of 1. */
static void StretchChaosArm(_stMtnCallbackParam *data) {
    BkChaos *chaos = static_cast<BkChaos *>(data->argument);
    Matrix34 node;
    MotionMatrixToMatrix34(&node, data->matrix);
    float targetScale = 1.0f;
    Angle2 angles;
    Vector3 offset(chaos->GetDestination() - chaos->GetPosition());
    float distance = offset.Length();
    float range = 50.0f * chaos->m_bodyScale;
    float ratio = 1.0f;
    if (distance > range) {
        ratio = distance / range;
    }
    u32 armIndex = data->nodeId != 0x1774 ? 1 : 0;
    if (chaos->GetMotion()->GetMotionId() == 1) {
        Vector3 local(node.Inverse() * chaos->GetDestination());
        Vector3 direction(local.Normalized());
        angles = ForwardToAngles(direction);
        float tilt = (1.0f - ratio) * (armIndex ? 0.0012f : -0.0012f);
        angles.y += tilt;
        float limit = 60.0f * (g_pi / 180.0f);
        if (angles.y > limit) {
            angles.y = limit;
        } else if (angles.y < -limit) {
            angles.y = -limit;
        }
        if (angles.x > 40.0f * (g_pi / 180.0f)) {
            angles.x = 40.0f * (g_pi / 180.0f);
        } else if (angles.x < -80.0f * (g_pi / 180.0f)) {
            angles.x = -80.0f * (g_pi / 180.0f);
        }

        if (chaos->GetArmStretchCount() > 0) {
            targetScale = ratio;
            chaos->m_armStretchCount--;
        }
    }
    float turnStep = 10.0f * chaos->GetDeltaTime();
    /* Moves the scale towards the target at six times ratio per unit of frame time, so the
     * time taken depends on the starting scale and the target. */
    float scaleStep = ratio / (1.0f / 6.0f) * chaos->GetDeltaTime();
    chaos->m_armRotations[armIndex].y =
        AdjustAngle(angles.y, chaos->m_armRotations[armIndex].y, turnStep);
    chaos->m_armRotations[armIndex].x =
        AdjustAngle(angles.x, chaos->m_armRotations[armIndex].x, turnStep);
    chaos->m_armRotations[armIndex].z =
        AdjustAngle(0.0f, chaos->m_armRotations[armIndex].z, turnStep);
    float scale = chaos->m_armScales[armIndex];
    if (targetScale > scale) {
        scale += scaleStep;
        if (scale > targetScale) {
            scale = targetScale;
        }
    } else if (targetScale < scale) {
        scale -= scaleStep;
        if (scale < targetScale) {
            scale = targetScale;
        }
    } else {
        scale = targetScale;
    }
    chaos->m_armScales[armIndex] = scale;
    Matrix34 turn;
    turn.SetIdentity();
    RotateMatrix(&turn, &chaos->m_armRotations[armIndex], ROTATE_ORDER_YXZ);
    turn.Scale(1.0f, 1.0f, chaos->m_armScales[armIndex]);
    node *= turn;
    Matrix34ToMotionMatrix(data->matrix, &node);
}

/* Registers the body and chibi drop UV animations of the enemy's resources under their names. */
BkChaos::BkChaos()
    : EnemyFlyerCommon(ENEMY_BK_CHAOS), m_moveHeightMin(0.0f), m_moveHeightMax(0.0f) {
    SetEnemy(this);
    SetMotionTable(&s_motionTable);
    m_combinedCount = 0;
    m_killedChibiCount = 0;
    m_combineStartTimer = 0.0f;
    ResourceManager *resources = ResourceManager::Instance();
    void *bodyAnimation = resources->GetData(m_resourceKey, 4);
    TextureUVAnimManager::Instance()->Register("CHAOSBODY_UVA", bodyAnimation);
    void *dropAnimation = resources->GetData(m_resourceKey, 6);
    TextureUVAnimManager::Instance()->Register("CHIBIDROP_UVA", dropAnimation);
    m_armRotations[0].Clear();
    m_armRotations[1].Clear();
    m_armScales[0] = 1.0f;
    m_armScales[1] = 1.0f;
    m_armStretchCount = 0;
    m_rolling = false;
}

/* Each chibi removes itself from m_chibis when it is deleted. */
BkChaos::~BkChaos() {
    if (!m_bodyEffect.expired()) {
        m_bodyEffect.lock()->RequestStop();
        m_bodyEffect.reset();
    }
    m_bodySound.Stop();
    m_rollingSound.Stop();
    while (m_chibis.size() != 0) {
        delete m_chibis.front();
    }
    if (m_render) {
        _stMtnPlayWork *motion = m_render->GetPlayWork();
        if (motion != 0) {
            stMtnSetNodeCallback(motion, 0x1773, 0, 0);
            stMtnSetNodeCallback(motion, 0xFA0, 0, 0);
            stMtnSetNodeCallback(motion, 0x1776, 0, 0);
            stMtnSetNodeCallback(motion, 0x1774, 0, 0);
        }
    }
    TextureUVAnimManager::Instance()->Unregister("CHIBIDROP_UVA");
    TextureUVAnimManager::Instance()->Unregister("CHAOSBODY_UVA");
}

void BkChaos::ResetFromSetData(SetAdapter *owner) {
    LoadSetData(owner);
    SetDisplayPose(GetPosition(), GetRotation());
    m_control->ResetCtrl();
}

/* Reads the set data, keeps the movement band (MoveHeight either side of the set height, raised
 * by MoveHeightOffset) and picks the starting combine state: COMBINE_ON when not SHAPE_CHIBI,
 * otherwise COMBINE_WAIT with a countdown of CombineStartTime, or COMBINE_OFF when that is not
 * positive. */
void BkChaos::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));

    /* Matching workaround: height is declared before offset and assigned after it. The original
     * reads the offset first (USA (GUPE8P) 0x802B07C4 and 0x802B07CC), and when height is declared
     * behind offset, the two exchange their registers (6 words differ). An inline function with the
     * parameters height and offset gives this code as well, but no release has a copy of one.
     * Revisit if one turns up. */
    float height;
    float offset;
    offset = m_setData.moveHeightOffset;
    height = m_setData.moveHeight;

    float y = GetPosition().y;

    m_moveHeightMax = offset + (y + height);
    m_moveHeightMin = offset + (y - height);

    if (m_setData.shapeType == SHAPE_CHIBI) {
        if (m_setData.combineStartTime > 0.0f) {
            m_combineState = COMBINE_WAIT;
            m_combineStartTimer = m_setData.combineStartTime;
        } else {
            m_combineState = COMBINE_OFF;
        }
    } else {
        m_combineState = COMBINE_ON;
    }
    m_bodyScale = m_combinedCount / 5.0f;
}

void BkChaos::CheckAppearance() {
    m_status->SetHidden(false);
    m_status->SetAppeared(true);
}

/* The model parts and the model resource indices (name inferred). */
const EnemyModelPartDesc s_chaosModelParts[3] = {
    {8, -1},
    {4, -1},
    {7, 0x1388},
};

/* Creates the model and registers the motion callbacks: the body scale (0x1773), the frame that
 * follows frame 0xBB8 (0xFA0) and the two arms (0x1776 and 0x1774). */
void BkChaos::CreateRender() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, 11);
    u32 motionId = resources->GetMotionId(key, 14);
    m_render = EnemyRender::Create(key, EnemyModelDesc(s_chaosModelParts, 3), boneId, motionId);
    _stMtnPlayWork *motion = m_render->GetPlayWork();
    if (motion != 0) {
        stMtnSetNodeCallback(motion, 0x1773, ScaleChaosBody, &m_bodyScale);
        stMtnSetNodeCallback(motion, 0xFA0, CopyNodePosition, motion);
        stMtnSetNodeCallback(motion, 0x1776, StretchChaosArm, this);
        stMtnSetNodeCallback(motion, 0x1774, StretchChaosArm, this);
    }
}

void BkChaos::BeginStatusUpdate(float dt) {
    EnemyStatusCommon::BeginStatusUpdate(dt);
    if (m_bodyScale > 0.0f) {
        // The first range of BKCHAOS.CCL is the body sphere, with id 0x1F40 and radius 15.
        EnemyStatusCommon::m_charaColli.Enable(0x1F40);
        EnemyStatusCommon::m_charaColli.SetRadius(15.0f * m_bodyScale);
    } else {
        EnemyStatusCommon::m_charaColli.Disable(0x1F40);
    }
    switch (m_combineState) {
    case COMBINE_WAIT:
        if ((m_combineStartTimer -= dt) < 0.0f) {
            StartCombine();
        }
        break;
    case COMBINE_OFF:
        if (m_bodySound.m_owner != 0) {
            m_bodySound.Stop();
        }
        break;
    case COMBINE_ON:
        if (m_bodySound.m_owner == 0) {
            m_bodySound = PlayLoopSound(SE_EN112_CHAOS4);
        }
        break;
    }
}

/* Creates ChibiNum chibis; each one adds itself to m_chibis. */
void BkChaos::SetupDisplay() {
    EnemyDispCommon::SetupDisplay();
    for (int i = 0; i < GetChibiNum(); i++) {
        new BkChibiChaos(this);
    }
}

/* The chibis are updated through a copy of the iterator, so a chibi may leave the list during its
 * own update. */
void BkChaos::UpdateDisplay(float dt) {
    UpdateBodyScale();
    EnemyDispCommon::UpdateDisplay(dt);
    if (m_bodyScale > 0.2f) {
        if (m_bodyEffect.expired()) {
            m_bodyEffect = LaunchEnemyEffectFollowingMatrix(GetNodeMatrix(0x1F40), 0x2AB);
        }
    } else if (!m_bodyEffect.expired()) {
        m_bodyEffect.lock()->RequestStop();
        m_bodyEffect.reset();
    }
    if (m_rolling) {
        m_rolling = false;
        if (m_rollingSound.m_owner == 0) {
            m_rollingSound = PlayLoopSound(SE_EN115_CHAOS7);
        }
    } else {
        m_rollingSound.Stop();
    }
    m_attack.Update();
    std::list<BkChibiChaos *>::iterator it = m_chibis.begin();
    while (it != m_chibis.end()) {
        (*it++)->Update(dt);
    }
}

/* The attack is centred between model frames 0x177A and 0x1784. Attack 1 uses
 * a sphere and adds 2 to m_armStretchCount. Attack 0 uses an upright cylinder.
 * A nonpositive m_bodyScale suppresses both. */
void BkChaos::OnMotionEvent(EnemyMotionEventArg &event) {
    EnemyDispCommon::OnMotionEvent(event);
    if (m_bodyScale > 0.0f && event.eventId == EnemyMotionEventArg::ATTACK_WINDOW) {
        const EnemyAttackWindow *attack = static_cast<const EnemyAttackWindow *>(event.payload);
        Vector3 first(GetMatrixTranslation(*GetNodeMatrix(0x177A)));
        Vector3 second(GetMatrixTranslation(*GetNodeMatrix(0x1784)));
        Vector3 center((first + second) * 0.5f);
        switch (attack->id) {
        case 1: {
            m_armStretchCount += 2;
            RangeSphereShape sphere(g_zeroVector, MetersToUnits(0.5f * m_bodyScale));
            m_attack.Request(EnemyAttackParams(attack->id, ATTACK_KIND_BODY,
                                               EnemyAttackShape(RANGE_SPHERE, &sphere),
                                               GetCharInfo()),
                             &center);
            break;
        }
        case 0: {
            m_rolling = true;
            RangeCylinderShape cylinder(g_zeroVector, Angle3(DegreesToRadians(90.0f), 0.0f, 0.0f),
                                        ROTATE_ORDER_XYZ, m_bodyScale * MetersToUnits(0.5f),
                                        m_bodyScale * MetersToUnits(3.0f));
            m_attack.Request(EnemyAttackParams(attack->id, ATTACK_KIND_BODY,
                                               EnemyAttackShape(RANGE_CYLINDER, &cylinder),
                                               GetCharInfo()),
                             &center);
            break;
        }
        }
    }
}

bool BkChaos::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    switch (event->id) {
    case EnemyDisplayEvent::BK_CHAOS_ATTACK:
        PlaySound(SE_EN114_CHAOS6);
        break;
    }
    return true;
}

void BkChaos::PlayDeathEffect() {
    Matrix34 *matrix = GetNodeMatrix(0x1388);
    if (matrix != 0) {
        LaunchEnemyEffectAtMatrix(matrix, 0x72);
    }
    matrix = GetNodeMatrix(0x1F40);
    if (matrix != 0) {
        LaunchEnemyEffectAtMatrix(matrix, 0x1F3);
    }
    PlaySound(SE_EN007_MECHEXPLOSION);
}

void BkChaos::OnChibiLost(boost::shared_ptr<CharInfo> attacker) {
    m_hp -= GetDamagePerChibi();
    if (m_hp <= 0.0f) {
        m_lethalDamage = true;
        if (attacker) {
            AddKillScore(attacker);
            if (IsPlayerOrOption(attacker)) {
                m_statusFlags.Set(BIT_COUNT_BY_PLAYER);
            }
        }
    }
}

float BkChaos::GetDamagePerChibi() const {
    int remaining = GetChibiNum() - m_killedChibiCount;
    if (remaining > 0) {
        return GetHp() / remaining;
    }
    return m_setData.maxLife;
}

float BkChaos::GetMaxHp() const {
    return m_setData.maxLife;
}

int BkChaos::GetWaitMotion() const {
    return MOTION_WAIT;
}

int BkChaos::GetMoveMotion() {
    return GetWaitMotion();
}

int BkChaos::GetCautionMotion() const {
    return GetWaitMotion();
}

int BkChaos::GetDamageMotion() const {
    return MOTION_DAMAGE;
}

/* True when the target's height has magnitude below 20 and, measured flat, it is closer than
 * s_rollingRange times m_bodyScale. */
bool BkChaos::IsTargetInRollingRange() {
    Vector3 target(m_enemy->m_control->GetTargetPosition());
    if (std::fabs(target.y) < 20.0f) {
        target.y = 0.0f;
        if (GetHorizontalDistance(target) < s_rollingRange * m_bodyScale) {
            return true;
        }
    }
    return false;
}

int BkChaos::GetAttackMotion() {
    return IsTargetInRollingRange() ? MOTION_ATTACK_ROLLING : MOTION_ATTACK_STRECH;
}

void BkChaos::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param) {
    EnemyStatusCommon::OnDamage(param);
    if (m_lethalDamage) {
        for (std::list<BkChibiChaos *>::iterator it = m_chibis.begin(); it != m_chibis.end();
             ++it) {
            (*it)->m_state = BkChibiChaos::STATE_DEAD;
        }
    } else {
        StartCombine();
        ReleaseChibis();
    }
}

ScoreId BkChaos::GetScoreId() {
    return SCORE_BK_CHAOS;
}

/* Passes the attacker on once per chibi (ChibiNum times). */
void BkChaos::AddKillScore(boost::shared_ptr<CharInfo> &attacker) {
    if (attacker) {
        for (int i = 0; i < GetChibiNum(); i++) {
            EnemyStatusCommon::AddKillScore(attacker);
        }
    }
}

void BkChaos::StartCombine() {
    m_combineState = COMBINE_ON;
    for (std::list<BkChibiChaos *>::iterator it = m_chibis.begin(); it != m_chibis.end(); ++it) {
        (*it)->m_flags |= BkChibiChaos::FLAG_COMBINE;
    }
}

void BkChaos::ReleaseChibis() {
    for (std::list<BkChibiChaos *>::iterator it = m_chibis.begin(); it != m_chibis.end(); ++it) {
        BkChibiChaos *chibi = *it;
        if (chibi->m_state == BkChibiChaos::STATE_IN_BODY) {
            chibi->m_flags |= BkChibiChaos::FLAG_RELEASE;
        }
    }
    PlaySound(SE_EN109_CHAOS1);
}

Vector3 BkChaos::GetBodyPosition() {
    Matrix34 *matrix = m_render->GetNodeMatrix(0x1773);
    if (matrix != 0) {
        return GetMatrixTranslation(*matrix);
    }
    return g_zeroVector;
}

void BkChaos::UpdateBodyScale() {
    float target = m_combinedCount / 5.0f;
    if (target >= m_bodyScale) {
        if ((m_bodyScale += 3.0f * GetDeltaTime()) > target) {
            m_bodyScale = target;
        }
    } else {
        if ((m_bodyScale -= 4.0f * GetDeltaTime()) < target) {
            m_bodyScale = target;
        }
    }
}

const char *BkChaosTask::s_name = "BkChaos";

BkChaosTask::BkChaosTask(Task *parent, SetAdapter *owner)
    : EnemyTemplate<BkChaos, BkChaosAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
}

BkChaosTask::~BkChaosTask() {}

/* The two shape type labels (the ShapeType entry's values SHAPE_CHIBI and SHAPE_OYA). */
static const char *s_shapeTypeNames[2] = {"ShapeType : CHIBI", "ShapeType : OYA"};

/* Label callback of the ShapeType and CombineStartTime entries (name inferred). ShapeType shows
 * its value's name and remembers the value; CombineStartTime shows "Not Combine !" for a negative
 * time while the remembered shape type is SHAPE_CHIBI, and its own name otherwise. */
const char *GetBkChaosParamLabel(GadgetParamCursor *cursor) {
    static int shapeType = 0;
    switch (cursor->m_index) {
    case 7:
        shapeType = cursor->m_value;
        return s_shapeTypeNames[cursor->m_value];
    case 11:
        if (shapeType == BkChaos::SHAPE_CHIBI) {
            if (cursor->m_floatValue < 0.0f) {
                return "Not Combine !";
            }
            return cursor->m_params[cursor->m_index].name;
        }
    default:
        return "";
    }
}

void BkChaosTask::Initialize() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_BK_CHAOS, new ResourceOneFile("enemy/BkChaosData.one", false));
}

void BkChaosTask::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BK_CHAOS);
}

void BkChaosTask::Create(SetAdapter *owner) {
    new BkChaosTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MaxLife", 0, 0, 0, 20.0f, 1.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "ShapeType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetBkChaosParamLabel, 0},
    {PARAM_SINT32, "ChibiNum", 2, 2, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "CombineStartTime", 0, 0, 0, 1.0f, -65536.0f, 65536.0f, GetBkChaosParamLabel, 0},
    {PARAM_SINGLE, "CombineTime", 0, 0, 0, 1.0f, 0.1f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

/* Descriptor for the "BK_CHAOS" gadget type (name inferred). */
GadgetTypeInfo g_bkChaosGadgetTypeInfo = {
    "BK_CHAOS",
    BkChaosTask::Initialize,
    BkChaosTask::Finalize,
    BkChaosTask::Create,
    0,
    0,
    0x92,
    2,
    0,
    5,
    s_paramInfo,
};

} // namespace BkChaos
