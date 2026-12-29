/* The Helicopter gadget (class described in Game/Helicopter.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The character info's command handler, the callbacks of the two bars' collisions and the attack
 * callback of the model's attack object are boost::function objects built with
 * boost::bind(&Helicopter::method, this, _1); their managers, invokers and copy functions come from
 * the boost headers. */
#include <cmath>
/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h are included only for the RTTI
 * records that their never-called stand-in functions emit (see the notes there); no code in this
 * file uses TNumEdit or CharaColliBaseCharInfo. TNumEdit.h comes first, in the order their names
 * appear in the unit's .rodata (alphabetical order would reverse them). Revisit when the original
 * inline functions or their real callers are recovered. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCollision.h"
#include "Game/Helicopter.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/MinMax.h"
#include "Game/CharCommonCommand.h"
#include "Game/PlayerCommand.h"
#include "Game/CameraManager.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/NearZero.h"
#include "Game/CharaColliManager.h"
#include "Game/CollisionResultList.h"
#include "Game/ResourceRequest.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResultIterator;

/* Half the length of each bar along z (name inferred): the bar segments end this far from the bar
 * centres, and it is the half length of both bar probes. */
static const float s_barHalfLength = 13.5f;

/* The centres of the two bars and the bars as segments along z, in the model's space (names
 * inferred: the bar probes sit at the centres, the bar Targets follow them and OnCollision hangs
 * the character on the segments).
 *
 * The static initialiser uses the start of .bss (USA (GUPE8P) 0x80584B78) as its base.
 * The attack list pool's 0xC-byte registration record precedes the centres at offsets
 * 0xC and 0x18 and the segments at 0x24 and 0x3C. */
static Vector3 s_barCenterA(13.25f, -19.3f, 0.325f);
static Vector3 s_barCenterB(-13.25f, -19.3f, 0.325f);
static Line s_barA(s_barCenterA + Vector3(0.0f, 0.0f, s_barHalfLength),
                   s_barCenterA + Vector3(0.0f, 0.0f, -s_barHalfLength));
static Line s_barB(s_barCenterB + Vector3(0.0f, 0.0f, s_barHalfLength),
                   s_barCenterB + Vector3(0.0f, 0.0f, -s_barHalfLength));

const char *Helicopter::s_name = "Helicopter";

Helicopter::Helicopter(Task *parent, SetAdapter *owner) : Gadget(parent, owner), m_flags(0) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_HELICOPTER, CharInfo::CATEGORY_GADGET);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&Helicopter::OnCommand, this, _1));
    ReadOwner(owner);

    m_target =
        Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                       Target::Status::Weapon | Target::Status::LookAt | Target::Status::GroupNone);
    m_barTargetA = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                                  Target::Status::Homing | Target::Status::GroupNone);
    m_barTargetB = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                                  Target::Status::Homing | Target::Status::GroupNone);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "HELICOPTER.BIN");
    m_model->CreateModel(0, 0);
    m_model->SetupMotion(0);
    m_model->EnableMotionLoop(0);
    m_model->EnableMotionYMove();
    m_model->RequestMotion(0);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo), 0);

    {
        boost::shared_ptr<CharaColliAttack> attack = m_model->CreateAttack(0).lock();

        if (attack.get() != 0) {
            attack->SetDamageCallback(ATTACK_LEVEL_1,
                                      AttackCallback(boost::bind(&Helicopter::OnDamage, this, _1)));
        }
    }
    {
        boost::shared_ptr<CharaColliBase> probeA =
            CharaColliManagerSingleton::Instance()->CreateCapsule(
                m_charInfo, s_barHalfLength, 1.0f, 0x10000002, CULLING_GROUP_GADGET, 0,
                s_barCenterA, g_zeroRotation, ROTATE_ORDER_XYZ);

        probeA->SetWantsHitInfo(true);
        m_barCollisionA = CreateGadgetCharCollision(probeA);
        m_barCollisionA->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&Helicopter::OnCollisionBarA, this, _1));

        boost::shared_ptr<CharaColliBase> probeB =
            CharaColliManagerSingleton::Instance()->CreateCapsule(
                m_charInfo, s_barHalfLength, 1.0f, 0x10000002, CULLING_GROUP_GADGET, 0,
                s_barCenterB, g_zeroRotation, ROTATE_ORDER_XYZ);

        probeB->SetWantsHitInfo(true);
        m_barCollisionB = CreateGadgetCharCollision(probeB);
        m_barCollisionB->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&Helicopter::OnCollisionBarB, this, _1));
    }

    UpdateModelMatrix();

    m_particleCtrl = CreateGadgetParticleCtrl();
    {
        WeakGadgetParticleCtrl weakParticleCtrl;

        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        m_particleCtrl->PlayRefExternal(-1);
    }

    m_sound = PlayLoopFollowing(SE_Z1059_HELLICOPTER1, &m_charInfo->m_position, this);
}

Helicopter::~Helicopter() {
    m_sound.Stop();
}

void Helicopter::Initialize() {
    RequestResource("HELICOPTER.BIN", REQUEST_BIN);
}

void Helicopter::Finalize() {}

void Helicopter::Create(SetAdapter *owner) {
    new Helicopter(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void Helicopter::UpdateBody(float dt) {
    if (m_flags.Test(FLAG_DESTROYED)) {
        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->Stop();
            m_particleCtrl.reset();
        }
        m_model->Hide();
        m_model->DisableAllCollisionSettings();

        EffectCrash3DRParams effect(m_charInfo, 0);

        effect.clump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
            RESOURCE_STAGE_GADGET, m_model->GetPartInfo(1000)->clumpFile));
        effect.groundY = m_charInfo->m_position.y;
        effect.speed = 1.0f;
        effect.bounce = 0;
        effect.playsEffects = 1;
        SetEffectCrash3D_R(&effect);

        CameraManager::Instance()->StartShake(0.7f, 1.6f, 8.0f, 0);
        ReleaseRider();
        m_sound.Stop();
        AudioManager::Instance()->Play(SE_Z1060_HELLICOPTER2, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        m_owner->DeactivateUntilOutOfRange();
        Finish();
    } else {
        Vector3 movement = m_charInfo->m_position;

        switch (m_params.moveType) {
        case MOVE_STRAIGHT:
            MoveStraight(dt);
            break;
        case MOVE_CIRCLE:
            MoveCircle(dt);
            break;
        }

        movement = m_charInfo->m_position - movement;
        if (IsNearZero(dt)) {
            m_charInfo->m_velocity = g_zeroVector;
        } else {
            m_charInfo->m_velocity = movement * (1.0f / dt);
        }
        UpdateTilt(dt);
    }

    if (m_flags.Test(FLAG_RIDDEN)) {
        boost::shared_ptr<CharInfo> rider = m_rider.lock();

        if (rider.get() != 0) {
            SendTouchHang(rider);
        } else {
            ReleaseRider();
        }
    }

    UpdateModelMatrix();
    m_model->Update(dt);
    m_barCollisionA->Update(dt);
    m_barCollisionB->Update(dt);
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }
}

void Helicopter::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();

    switch (m_params.moveType) {
    case MOVE_STRAIGHT: {
        Line line(m_charInfo->m_position,
                  m_charInfo->m_position +
                      Vector3(m_params.moveParam0, m_params.moveParam1, m_params.moveParam2));

        DrawDebugLine(line, 5.0f, g_defaultDebugColor);
        break;
    }
    case MOVE_CIRCLE: {
        Vector3 center;

        owner->GetPosition(&center);

        DrawDebugCylinder(center, 2.5f, m_params.moveParam0, Angle3(0.5f * g_pi, 0.0f, 0.0f),
                          ROTATE_ORDER_XYZ);
        break;
    }
    }
}

void Helicopter::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    m_charInfo->m_rotation.x = 0.0f;
    m_charInfo->m_rotation.z = 0.0f;
    m_charInfo->m_velocity.Clear();
    owner->GetParams(&m_params, sizeof(m_params));

    if (m_params.moveType == MOVE_CIRCLE) {
        Vector3 offset = Vector3(0.0f, 0.0f, -m_params.moveParam0);

        offset = RotateY(offset, DegreesToRadians(m_params.moveParam2));
        m_charInfo->m_position += offset;

        if (!IsNearZero(m_params.moveParam0) && !IsNearZero(m_params.moveParam1)) {
            Vector3 forward = Cross(offset, Vector3(0.0f, 1.0f, 0.0f));

            forward.Normalize();
            if (m_params.moveParam1 < 0.0f) {
                forward *= -1.0f;
            }

            Angle3 angles = ZAxisToRotation(&forward);

            m_charInfo->m_rotation.y = angles.y;
        }
    }

    m_flags.Clear();
    m_movePhase = MOVE_PHASE_MOVING;
    m_moveDirection = DIRECTION_FORWARD;
    m_moveTimer = 0.0f;
    m_health = 10.0f;
    m_turnSpeed = 0.0f;
}

void Helicopter::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    m_model->SetMatrix(&matrix);

    m_target->SetPosition(m_charInfo->m_position);
    m_barTargetA->SetPosition(matrix * s_barCenterA);
    m_barTargetB->SetPosition(matrix * s_barCenterB);

    if (m_flags.Test(FLAG_RIDDEN)) {
        m_hangPosition = matrix * m_hangOffset;

        Vector3 direction = m_hangPosition - m_charInfo->m_position;

        direction.y = 0.0f;
        direction.Normalize();
        m_hangAngles = ZAxisToRotation(&direction);
    }
}

void Helicopter::MoveStraight(float dt) {
    m_moveTimer += dt;

    switch (m_movePhase) {
    case MOVE_PHASE_MOVING:
        if (m_moveTimer < m_params.moveSec && !IsNearZero(m_params.moveSec)) {
            float phase = m_moveTimer / m_params.moveSec;
            float wave = std::cos(phase * g_pi);
            float progress = 0.5f * (1.0f - wave);
            Vector3 move(m_params.moveParam0, m_params.moveParam1, m_params.moveParam2);

            m_owner->GetPosition(&m_charInfo->m_position);
            if (m_moveDirection == DIRECTION_FORWARD) {
                m_charInfo->m_position += move * progress;
            } else {
                m_charInfo->m_position = m_charInfo->m_position + move * (1.0f - progress);
            }
        } else {
            m_moveTimer = 0.0f;
            m_movePhase = MOVE_PHASE_PAUSED;
        }
        break;

    case MOVE_PHASE_PAUSED:
        if (m_moveTimer > m_params.pauseSec) {
            m_moveTimer = 0.0f;
            if (m_moveDirection == DIRECTION_FORWARD) {
                m_moveDirection = DIRECTION_BACK;
            } else {
                m_moveDirection = DIRECTION_FORWARD;
            }
            m_movePhase = MOVE_PHASE_MOVING;
        }
        break;
    }
}

void Helicopter::MoveCircle(float dt) {
    if (!IsNearZero(m_params.moveParam1)) {
        Vector3 center;

        m_owner->GetPosition(&center);

        float angle = m_params.moveParam1 * dt / m_params.moveParam0;
        Vector3 offset = m_charInfo->m_position - center;

        offset.Normalize();
        offset = RotateY(offset, angle);
        offset *= m_params.moveParam0;
        m_charInfo->m_position = center + offset;
    }
}

void Helicopter::UpdateTilt(float dt) {
    if (!IsNearZero(m_charInfo->m_velocity)) {
        Vector3 horizontal;
        Vector3 up(0.0f, 1.0f, 0.0f);

        SplitVector(0, &horizontal, m_charInfo->m_velocity, up);
        if (!IsNearZero(horizontal)) {
            Vector3 forward(0.0f, 0.0f, 1.0f);

            forward = RotateY(forward, m_charInfo->m_rotation.y);

            float angle = AngleBetween(&forward, &horizontal);

            if (!IsNearZero(angle)) {
                m_turnSpeed += dt * DegreesToRadians(10.0f);
                m_turnSpeed = Clamp(m_turnSpeed, 0.0f, DegreesToRadians(15.0f));
                angle = Clamp(angle, 0.0f, m_turnSpeed * dt);

                Vector3 axis = Cross(forward, horizontal);

                if (IsNearZero(axis)) {
                    axis = up;
                }

                forward = AxisAngleToMatrix(axis, angle) * forward;
                m_charInfo->m_rotation.y = ZAxisToRotation(&forward).y;
            } else {
                m_turnSpeed = 0.0f;
            }

            float lean = horizontal.Length() / 60.0f;

            lean = Clamp(lean, 0.0f, 1.0f);
            m_charInfo->m_rotation.x = lean * DegreesToRadians(16.0f);
        } else {
            m_charInfo->m_rotation.x = 0.0f;
        }
    }
}

void Helicopter::SendTouchHang(boost::shared_ptr<CharInfo> rider) {
    rider->ReceiveCommand(new Player::TouchHangCommand(
        boost::weak_ptr<CharInfo>(m_charInfo), &m_hangPosition, &m_hangAngles,
        Player::TouchHangCommand::HANG_CAN_JUMP | Player::TouchHangCommand::HANG_CAN_USE_WEAPON,
        4));
}

void Helicopter::OnCollisionBarA(ColliDetectArgs &args) {
    OnCollision(args, true);
}

void Helicopter::OnCollisionBarB(ColliDetectArgs &args) {
    OnCollision(args, false);
}

void Helicopter::OnCollision(ColliDetectArgs &args, bool barA) {
    if (args.m_hits == 0) {
        return;
    }

    boost::shared_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

    for (CollisionResultIterator iterator(args.m_hits->Begin()); iterator != args.m_hits->End();
         iterator++) {
        boost::shared_ptr<CharInfo> charInfo =
            CharaColliManagerSingleton::Instance()->GetOwner((*iterator)->GetTarget()).lock();

        if (charInfo.get() != 0 && player == charInfo) {
            Matrix34 matrix;

            matrix = g_identityMatrix;
            matrix.Translate(m_charInfo->m_position);
            matrix.RotateY(m_charInfo->m_rotation.y);
            matrix.RotateX(m_charInfo->m_rotation.x);

            /* The bar in the gadget's current placement. */
            const Line &bar = barA ? s_barA : s_barB;
            /* Copy-initialised: the original copies the constructed segment with the segment's
             * out-of-line copy constructor. */
            Line line = Line(matrix * bar.start, matrix * bar.end);

            m_hangPosition = GetClosestPointOnSegment(&line, &m_charInfo->m_position);

            /* The original copies Matrix34::Inverse's result into a second stack matrix
             * (Matrix34::Copy at USA (GUPE8P) 0x802F77AC) and transforms with the copy. */
            Matrix34 inverse = matrix.Inverse();

            m_hangOffset = inverse * m_hangPosition;
            SendTouchHang(player);
            m_flags.Set(FLAG_TOUCHED);
            return;
        }
    }
}

void Helicopter::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_RIDE:
        if (m_flags.Test(FLAG_TOUCHED)) {
            m_flags.Reset(FLAG_TOUCHED);
            m_rider = static_cast<RideCommand &>(command).m_rider;
            m_barCollisionA->DisableCollisionCallbacks();
            m_barCollisionB->DisableCollisionCallbacks();
            m_flags.Set(FLAG_RIDDEN);
        }
        break;
    case CharCommand::TYPE_LEAVE:
        ReleaseRider();
        break;
    }
    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

void Helicopter::ReleaseRider() {
    m_flags.Reset(FLAG_RIDDEN);
    m_flags.Reset(FLAG_TOUCHED);
    m_barCollisionA->EnableCollisionCallbacks();
    m_barCollisionB->EnableCollisionCallbacks();
    m_barCollisionA->DisableCollisionCallbacks(1.0f);
    m_barCollisionB->DisableCollisionCallbacks(1.0f);
    m_rider.reset();
}

void Helicopter::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;

    boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock();

    if (attack.get() != 0 && (attack->m_kindFlags & ATTACK_KIND_JUMP) == 0) {
        param.m_result = ATTACK_RESULT_DAMAGED;
        if (!m_flags.Test(FLAG_DESTROYED)) {
            m_health -= param.m_damage;
            if (m_health < 0.0f || IsNearZero(m_health)) {
                param.m_result = ATTACK_RESULT_DESTROYED;

                boost::shared_ptr<CharInfo> attacker = GetAttacker(param);

                if (attacker.get() != 0) {
                    AddScore(attacker, SCORE_CITY_HELICOPTER);
                }
                m_flags.Set(FLAG_DESTROYED);
            }
        }
    }
}

/* The labels of "MoveType" and of the parameters after it, for "Straight" and "Circle". */
static const char *s_moveTypeLabels[2] = {"Straight", "Circle"};
static const char *s_moveParam0Labels[2] = {"MoveLengthX", "CircleRadius"};
static const char *s_moveParam1Labels[2] = {"MoveLengthY", "MoveSpd (point/sec)"};
static const char *s_moveParam2Labels[2] = {"MoveLengthZ", "InitPos (deg)"};
static const char *s_moveSecLabels[2] = {"MoveSec", "Not Used"};
static const char *s_pauseSecLabels[2] = {"PauseSec", "Not Used"};

/* The label callback of the descriptor's entries (name inferred): the labels of the parameters
 * after "MoveType" follow the value of the last "MoveType" label request. */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    static s32 s_moveType = 0;

    if (cursor->m_index == 0) {
        s_moveType = cursor->m_value;
        return s_moveTypeLabels[s_moveType];
    } else if (cursor->m_index == 1) {
        return s_moveParam0Labels[s_moveType];
    } else if (cursor->m_index == 2) {
        return s_moveParam1Labels[s_moveType];
    } else if (cursor->m_index == 3) {
        return s_moveParam2Labels[s_moveType];
    } else if (cursor->m_index == 4) {
        return s_moveSecLabels[s_moveType];
    } else if (cursor->m_index == 5) {
        return s_pauseSecLabels[s_moveType];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "MoveType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "MoveParam0", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "MoveParam1", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "MoveParam2", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "MoveSec", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "PauseSec", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_helicopterGadgetTypeInfo = {
    "Helicopter",
    Helicopter::Initialize,
    Helicopter::Finalize,
    Helicopter::Create,
    0,
    0,
    0xFA2,
    1,
    0,
    10,
    s_paramInfo,
};
