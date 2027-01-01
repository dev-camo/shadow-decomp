/* The ElecSearchLight gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The character info's command handler, the model's collision callback and the draw layer's
 * callback are boost::function objects built with boost::bind(&ElecSearchLight::OnCommand, this,
 * _1) and its siblings; their managers, invokers and copy functions come from the boost headers. */
#include <cmath>
#include <cstdint>
#include "Game/Gadget/Cyber/ElecSearchLight.h"
#include "Game/Math/AdjustAngle.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Math/SharedConstants.h"
#include "Game/GameState/GameState.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/System/MaterialState.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Sound/AudioManager.h"
#include "Game/System/ClumpUtility.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Line;

/* The most the beam turns per second towards its target, in radians (inferred). */
static const float s_turnSpeed = 2.0f * g_pi;
/* The colours that FadeIn blends the model's materials through: (0, 0, 0, 0), (0xFF, 0xFF, 0x33, 0)
 * and (0xFF, 0xFF, 0xFF, 0xFF) (names inferred). */
static const ColorARGB s_fadeColor0(0x00, 0x00, 0x00, 0x00);
static const ColorARGB s_fadeColor1(0xFF, 0xFF, 0x33, 0x00);
static const ColorARGB s_fadeColor2(0xFF, 0xFF, 0xFF, 0xFF);

/* What OnCollision passes to OnHitChar, which reads neither (name inferred): the gadget's character
 * info and its parameters. */
struct ElecSearchLightHitContext {
    ElecSearchLightHitContext() : m_params(0) {}

    /* 0x0 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x8 */ const ElecSearchLightParams *m_params;
};
CHECK_SIZEOF(ElecSearchLightHitContext, 0xC);

/* The touch of a player: does nothing (name inferred). */
static void OnHitChar(boost::shared_ptr<CharInfo> hit, void *context) {}

const char *ElecSearchLight::s_name = "ElecSearchLight";

/* The part callback (name inferred; ElecBomb's has the same body): for a part whose bit (1 << its
 * id) is set in the mask passed as the user data, calls objRpClumpForAllAtomicsToRender on its
 * clump when bit 0x8000 of the mask is set and objRpClumpForAllAtomicsToHide otherwise. Those set
 * and clear the render flag (0x4) of the clump's atomics, so the comments at the calls say "shows"
 * and "hides". */
static GadgetModelPart *SetPartVisibility(GadgetModelPart *part, void *userData);

ElecSearchLight::ElecSearchLight(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));

    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_SPRING, CharInfo::CATEGORY_GADGET, "ElecSearchLight");
    m_charInfo->m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&ElecSearchLight::OnCommand, this, _1));

    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "LIGHT.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableMaterialSetting("mat1");
    m_model->EnableMaterialSetting("mat2");
    m_model->EnableMaterialSetting("mat3");
    m_model->EnableMaterialSetting("mat4");
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&ElecSearchLight::OnCollision, this, _1));

    CopyFromOwner(m_owner);
    m_timer = 0.0f;
    m_state = STATE_SEARCHING;
    m_pitch = 0.0f;
    m_yaw = 0.0f;
    m_switchState = SwitchManager::Instance()->GetState(m_comId);

    /* Shows parts 0 to 2. */
    m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(0x8007));
    m_brightness = 1.0f;
    UpdateModelMatrix();

    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Glare));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&ElecSearchLight::OnDraw, this, _1));
}

ElecSearchLight::~ElecSearchLight() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

static GadgetModelPart *SetPartVisibility(GadgetModelPart *part, void *userData) {
    /* userData carries the bit mask, not a pointer. */
    u32 mask = static_cast<u32>(reinterpret_cast<std::uintptr_t>(userData));

    if ((1 << part->id) & mask) {
        if (mask & 0x8000) {
            objRpClumpForAllAtomicsToRender(part->clump);
        } else {
            objRpClumpForAllAtomicsToHide(part->clump);
        }
        return part;
    }
    return part;
}

void ElecSearchLight::FadeIn(float dt) {
    MaterialState *material1 = m_model->GetMaterialState("mat1");
    MaterialState *material2 = m_model->GetMaterialState("mat2");
    MaterialState *material3 = m_model->GetMaterialState("mat3");
    MaterialState *material4 = m_model->GetMaterialState("mat4");
    float previous = m_timer;

    m_timer = previous + dt;
    if (previous < 0.666667f && 0.666667f <= m_timer) {
        /* Shows part 0. */
        m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(0x8001));
    } else if (previous < 1.0f && 1.0f <= m_timer) {
        /* Shows parts 1 and 2 and hides part 3. */
        m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(0x8006));
        m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(0x8));
    }

    if (m_timer < 0.666667f) {
        InterpolateMaterialColor(material4, m_timer, 0.0f, 0.666667f, s_fadeColor0, s_fadeColor1);
    } else if (m_timer < 1.0f) {
        InterpolateMaterialColor(material4, m_timer, 0.666667f, 1.0f, s_fadeColor1, s_fadeColor0);
        InterpolateMaterialColor(material1, m_timer, 0.666667f, 1.0f, s_fadeColor0, s_fadeColor2);
    } else if (m_timer < 1.5f) {
        InterpolateMaterialColor(material2, m_timer, 1.0f, 1.5f, s_fadeColor0, s_fadeColor2);
        InterpolateMaterialColor(material3, m_timer, 1.0f, 1.5f, s_fadeColor0, s_fadeColor2);
        m_brightness = 1.0f - (1.5f - m_timer) / 0.5f;
    } else {
        m_state = STATE_SEARCHING;
        m_brightness = 1.0f;
        m_timer = 0.0f;
    }
}

/* The two inner switches repeat the cases from STATE_PULLING on: the original has a separate copy
 * of each in both. */
void ElecSearchLight::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_params.type) {
    case TYPE_NORMAL:
        switch (m_state) {
        case STATE_SEARCHING:
            Sweep();
            Search();
            break;

        case STATE_PULLING:
            PullTarget();
            break;

        case STATE_RELEASED:
            /* Hides parts 0 to 2. */
            m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(0x7));
            m_brightness = 0.0f;
            m_state = STATE_BROKEN;
            m_timer = 0.0f;
            StartBreakEffect();
            m_model->DisableCollision(0, -1);
            break;

        case STATE_BROKEN:
            m_timer += dt;
            if (m_timer >= 3.0f) {
                boost::shared_ptr<CharInfo> nearest(
                    PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position));

                if (nearest) {
                    /* The copy of the difference is the argument, here and for TYPE_ENEMY_ID below
                     * (spelling inferred): the original calls Vector3::LengthSquared with the
                     * pointer that the copy constructor returns (USA (GUPE8P) calls at 0x801547D0
                     * and 0x801549EC). */
                    if (Vector3(m_charInfo->m_position - nearest->m_position).LengthSquared() >
                        10000.0f) {
                        m_state = STATE_FADING_IN;
                        m_timer = 0.0f;
                        m_yaw = 0.0f;
                        /* Shows part 3. */
                        m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(0x8008));
                    }
                }
            }
            break;

        case STATE_FADING_IN:
            FadeIn(dt);
            m_model->EnableCollision(0, -1);
            break;
        }
        break;

    case TYPE_ENEMY_ID:
        switch (m_state) {
        case STATE_SEARCHING:
            Sweep();
            if (SwitchManager::Instance()->GetState(m_comId) == 1 && m_switchState != 1) {
                boost::shared_ptr<CharInfo> nearest(PlayerManager::Instance()->GetNearestPlayer(
                    Line(m_charInfo->m_position, m_beamEnd)));

                if (nearest) {
                    m_target = nearest;
                    m_state = STATE_TURNING;
                }
            }
            m_switchState = SwitchManager::Instance()->GetState(m_comId);
            break;

        case STATE_TURNING:
            TurnToTarget(dt);
            break;

        case STATE_PULLING:
            PullTarget();
            break;

        case STATE_RELEASED:
            /* Hides parts 0 to 2. */
            m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(0x7));
            m_brightness = 0.0f;
            m_state = STATE_BROKEN;
            m_timer = 0.0f;
            StartBreakEffect();
            m_model->DisableCollision(0, -1);
            break;

        case STATE_BROKEN:
            m_timer += dt;
            if (m_timer >= 3.0f) {
                boost::shared_ptr<CharInfo> nearest(
                    PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position));

                if (nearest) {
                    if (Vector3(m_charInfo->m_position - nearest->m_position).LengthSquared() >
                        10000.0f) {
                        m_state = STATE_FADING_IN;
                        m_timer = 0.0f;
                        m_yaw = 0.0f;
                        /* Shows part 3. */
                        m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(0x8008));
                    }
                }
            }
            break;

        case STATE_FADING_IN:
            FadeIn(dt);
            m_model->EnableCollision(0, -1);
            break;
        }
        break;
    }

    UpdateModelMatrix();
}

void ElecSearchLight::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    Sweep();
    UpdateModelMatrix();

    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }
}

void ElecSearchLight::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
}

void ElecSearchLight::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix(g_identityMatrix);

        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        matrix.RotateY(m_yaw);
        matrix.RotateX(m_pitch);

        m_beamEnd =
            matrix.TransformPoint(Vector3(0.0f, 0.0f, MetersToUnits(-m_params.lightLength)));
        m_model->SetMatrix(&matrix);
        UpdateCone(&matrix);
    }
}

void ElecSearchLight::OnCollision(ColliDetectArgs &args) {
    ElecSearchLightHitContext context;

    context.m_charInfo = m_charInfo;
    context.m_params = &m_params;
    ForEachPlayerHit(args, OnHitChar, &context);
}

void ElecSearchLight::OnCommand(CharCommand &command) {}

float ElecSearchLight::GetSegmentDistance(const Vector3 *point, const Line *segment,
                                          Vector3 *closest, float *fraction) {
    Vector3 direction = segment->end - segment->start;
    Vector3 offset = *point - segment->start;

    float projection = Dot(offset, direction);

    if (projection > 0.0f) {
        float lengthSquared = Dot(direction, direction);

        if (projection >= lengthSquared) {
            if (closest) {
                *closest = segment->end;
            }
            if (fraction) {
                *fraction = 0.0f;
            }
            return DistanceSquared(*point, segment->end);
        }

        projection /= lengthSquared;

        Vector3 nearest = segment->start + direction * projection;
        if (closest) {
            *closest = nearest;
        }
        if (fraction) {
            *fraction = projection;
        }
        return DistanceSquared(*point, nearest);
    }

    if (closest) {
        *closest = segment->start;
    }
    if (fraction) {
        *fraction = 1.0f;
    }
    return offset.LengthSquared();
}

void ElecSearchLight::Search() {
    Line beam(m_charInfo->m_position, m_beamEnd);
    boost::shared_ptr<CharInfo> nearest(PlayerManager::Instance()->GetNearestPlayer(beam));

    if (!nearest) {
        return;
    }

    Vector3 closest;
    float fraction;
    float distanceSquared = GetSegmentDistance(&nearest->m_position, &beam, &closest, &fraction);

    if (fraction < 0.0f || 1.0f < fraction) {
        return;
    }

    /* Matching workaround: MWCC folds const radii into the expression. That swaps the
     * registers for 25 and 1 - fraction, and reverses the operands of the multiply by 50.
     * Revisit if the original interpolation code is found. */
    float startRadius = 25.0f;
    float endRadius = 50.0f;
    float radius = (1.0f - fraction) * startRadius + fraction * endRadius;

    if (distanceSquared < radius * radius) {
        m_target = nearest;
        Catch(&closest);
    }
}

void ElecSearchLight::Catch(const Vector3 *position) {
    Angle3 angles;

    GetBeamAngles(&angles);
    m_target->ReceiveCommand(new ClrVelocityCommand(4));
    m_target->ReceiveCommand(new Player::StartExternalControlCommand(0, 2));
    m_target->ReceiveCommand(
        new Player::SetMotionCommand(Player::PlayerMotion::STATE_LAUNCH, 0.0f, 2));
    m_target->ReceiveCommand(new SetPositionCommand(*position, 4));
    m_target->ReceiveCommand(new SetAngleCommand(angles, ROTATE_ORDER_ZXY, 4));
    m_state = STATE_PULLING;
}

void ElecSearchLight::PullTarget() {
    Vector3 toLight = m_charInfo->m_position - m_target->m_position;
    Vector3 position = m_target->m_position + toLight.Normalized() * 20.0f;
    m_target->ReceiveCommand(new SetPositionCommand(position, 4));
    AudioManager::Instance()->Play(SE_Z2048_LIGHTSPEED_LP, 0, this, SE_OPTION_RENEW, 0, 5);

    if (toLight.LengthSquared() < 2500.0f) {
        m_target->ReceiveCommand(new Player::EndExternalControlCommand(4));
        m_target->ReceiveCommand(new ClrVelocityCommand(4));
        m_target->ReceiveCommand(new Player::HomingJumpCommand(Vector3(0.0f, 1.5f, 0.0f), 4));
        m_state = STATE_RELEASED;
    }
}

void ElecSearchLight::GetBeamAngles(Angle3 *angles) {
    Matrix34 matrix(g_identityMatrix);

    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    matrix.RotateY(m_yaw);
    matrix.RotateX(m_pitch);
    matrix.RotateY(g_pi);
    GetRotZXY(angles, &matrix);
}

void ElecSearchLight::Sweep() {
    m_timer += g_gameState.frameTime.playFrameTime;

    m_yaw = std::sin(DegreesToRadians(m_params.rotateSpeed) * m_timer) *
            DegreesToRadians(m_params.rotateRange);
}

void ElecSearchLight::StartBreakEffect() {
    if (m_model) {
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(4);

        if (partInfo) {
            ResourceManager *resources = ResourceManager::Instance();
            EffectCrash3DRParams parameters(m_charInfo, 0);

            parameters.speed = 1.3f;
            parameters.clump = static_cast<RpClump *>(
                resources->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
            parameters.playsEffects = 0;
            parameters.time = 150;
            SetEffectCrash3D_R(&parameters);
        }
    }

    AudioManager::Instance()->Play(SE_Z2049_SEARCHLIGHT, 0, 0);
}

void ElecSearchLight::TurnToTarget(float dt) {
    Vector3 direction = m_charInfo->m_position - m_target->m_position;
    Angle3 angles = g_zeroRotation;
    GetAngleXY(direction, &angles.x, &angles.y);

    Matrix34 matrix(g_identityMatrix);

    matrix.RotateZ(-m_charInfo->m_rotation.z);
    matrix.RotateX(-m_charInfo->m_rotation.x);
    matrix.RotateY(-m_charInfo->m_rotation.y);
    matrix.RotateY(angles.y);
    matrix.RotateX(angles.x);
    GetRotZXY(&angles, &matrix);

    m_pitch = AdjustAngle(angles.x, m_pitch, s_turnSpeed * dt);
    m_yaw = AdjustAngle(angles.y, m_yaw, s_turnSpeed * dt);
    if (m_pitch == angles.x && m_yaw == angles.y) {
        Catch(&m_target->m_position);
    }
}

void ElecSearchLight::UpdateCone(const Matrix34 *matrix) {
    float angleStep = 2.0f * g_pi / 12.0f;
    Matrix34 rotation(*matrix);

    for (int i = 0; i < 12; i++) {
        Vector3 point;
        Vector3 normal;
        point = rotation * Vector3(0.0f, MetersToUnits(2.5f), -40.0f);
        RwIm3DVertexSetPos(&m_cone[i * 2], point.x, point.y, point.z);

        point = rotation * Vector3(0.0f, MetersToUnits(5.0f), MetersToUnits(-m_params.lightLength));
        RwIm3DVertexSetPos(&m_cone[i * 2 + 1], point.x, point.y, point.z);

        normal = rotation.TransformDirection(Vector3(0.0f, 1.0f, 0.0f));
        RwIm3DVertexSetNormal(&m_cone[i * 2], normal.x, normal.y, normal.z);
        RwIm3DVertexSetNormal(&m_cone[i * 2 + 1], normal.x, normal.y, normal.z);

        /* The last pair repeats the first one and closes the strip. */
        if (i == 0) {
            point = rotation * Vector3(0.0f, MetersToUnits(2.5f), -40.0f);
            RwIm3DVertexSetPos(&m_cone[24], point.x, point.y, point.z);

            point =
                rotation * Vector3(0.0f, MetersToUnits(5.0f), MetersToUnits(-m_params.lightLength));
            RwIm3DVertexSetPos(&m_cone[25], point.x, point.y, point.z);

            RwIm3DVertexSetNormal(&m_cone[24], normal.x, normal.y, normal.z);
            RwIm3DVertexSetNormal(&m_cone[25], normal.x, normal.y, normal.z);
        }

        rotation.RotateZ(angleStep);
    }

    RwUInt8 nearRed = 128.0f * m_brightness;
    RwUInt8 nearGreen = 96.0f * m_brightness;
    RwUInt8 nearBlue = 64.0f * m_brightness;
    RwUInt8 nearAlpha = 32.0f * m_brightness;
    RwUInt8 farRed = 96.0f * m_brightness;
    RwUInt8 farGreen = 64.0f * m_brightness;
    RwUInt8 farBlue = 48.0f * m_brightness;
    RwUInt8 farAlpha = 48.0f * m_brightness;

    for (int i = 0; i < 12; i++) {
        RwIm3DVertexSetRGBA(&m_cone[i * 2], nearRed, nearGreen, nearBlue, nearAlpha);
        RwIm3DVertexSetRGBA(&m_cone[i * 2 + 1], farRed, farGreen, farBlue, farAlpha);

        if (i == 0) {
            RwIm3DVertexSetRGBA(&m_cone[24], nearRed, nearGreen, nearBlue, nearAlpha);
            RwIm3DVertexSetRGBA(&m_cone[25], farRed, farGreen, farBlue, farAlpha);
        }
    }
}

void ElecSearchLight::OnDraw(RednerDrawArgs &args) {
    RwBool zWrite;
    RwBool fog;
    RwInt32 cullMode;

    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWrite);
    RwRenderStateGet(rwRENDERSTATEFOGENABLE, &fog);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);
    RwRenderStateSet(rwRENDERSTATECULLMODE,
                     reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    RwRenderStateSet(rwRENDERSTATESRCBLEND,
                     reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(TRUE)));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

    RwMatrix matrix;

    RwMatrixSetIdentity(&matrix);
    if (RwIm3DTransform(m_cone, 26, &matrix, rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA)) {
        RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
        RwIm3DEnd();
    }

    RwRenderStateSet(rwRENDERSTATECULLMODE, reinterpret_cast<void *>(std::uintptr_t(cullMode)));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, reinterpret_cast<void *>(std::uintptr_t(zWrite)));
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(fog)));
}

void ElecSearchLight::Initialize() {
    RequestResource("LIGHT.BIN", REQUEST_BIN);
}

void ElecSearchLight::Finalize() {}

void ElecSearchLight::Create(SetAdapter *owner) {
    new ElecSearchLight(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

/* The names of the values of the "Type" parameter. */
static const char *s_typeLabels[ElecSearchLight::TYPE_COUNT] = {"NORMAL", "ENEMY_ID"};

/* The label callback of the descriptor's "Type" entry (name inferred). */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    switch (cursor->m_index) {
    case 0:
        return s_typeLabels[cursor->m_value];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "Type", ElecSearchLight::TYPE_NORMAL, ElecSearchLight::TYPE_NORMAL,
     ElecSearchLight::TYPE_ENEMY_ID, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "RotateRange", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "RotateSpeed", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "LightLength", 0, 0, 0, 100.0f, 40.0f, 1000.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_elecSearchLightGadgetTypeInfo = {
    "ELEC_LIGHT",
    ElecSearchLight::Initialize,
    ElecSearchLight::Finalize,
    ElecSearchLight::Create,
    0,
    0,
    0x7D1,
    1,
    0,
    10,
    s_paramInfo,
};
