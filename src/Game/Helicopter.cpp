/* The Helicopter gadget (class described in Game/Helicopter.h). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The character info's command handler, the callbacks of the two bar handle targets and the
 * attack callback of the model's attack object are boost::function objects built with
 * boost::bind(&Helicopter::method, this, _1); their managers, invokers and copy functions come
 * from the boost headers. */
#include <cmath>
/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h are included only for the RTTI
 * records that their never-called stand-in functions emit (see the notes there); no code in this
 * file uses TNumEdit or CharaColliBaseCharInfo. TNumEdit.h comes first, in the order their names
 * appear in the unit's .rodata (alphabetical order would reverse them). Revisit when the original
 * inline functions or their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/Helicopter.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MinMax.h"
#include "Game/PlayerCommands.h"
#include "Game/UnkEffectParams_8015F0B8.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/ResourceRequest.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* Half the length of each bar along z (name inferred): the bar segments end this far from the bar
 * centres, and the constructor passes it to fn_800C78D4 as the first float for both bar probes,
 * where the ELEC_BAR gadget passes half its bar length. */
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

Helicopter::Helicopter(Task *parent, SetAdapter *owner) : Gadget(parent, owner), m_states(0) {
    m_name = s_name;
    m_charInfo = fn_8015CD90(0x53, 4);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&Helicopter::OnCommand, this, _1));
    ReadOwner(owner);

    m_target = fn_801E7128(boost::weak_ptr<CharInfo>(m_charInfo), 0xA800);
    m_barTargetA = fn_801E7128(boost::weak_ptr<CharInfo>(m_charInfo), 0x8400);
    m_barTargetB = fn_801E7128(boost::weak_ptr<CharInfo>(m_charInfo), 0x8400);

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
            attack->fn_80096B64(1, AttackCallback(boost::bind(&Helicopter::OnAttack, this, _1)));
        }
    }
    {
        boost::shared_ptr<CharaColliBase> probeA = WorldSingleton::Instance()->fn_800C78D4(
            m_charInfo, 0x10000002, 7, 0, s_barCenterA, lbl_805E07B8, 0, s_barHalfLength, 1.0f);

        probeA->SetField0x2C(1);
        m_barHandleA = fn_8015B8C4(probeA);
        m_barHandleA->field_0x0 =
            GadgetColliDetectCallback(boost::bind(&Helicopter::OnCollisionBarA, this, _1));

        boost::shared_ptr<CharaColliBase> probeB = WorldSingleton::Instance()->fn_800C78D4(
            m_charInfo, 0x10000002, 7, 0, s_barCenterB, lbl_805E07B8, 0, s_barHalfLength, 1.0f);

        probeB->SetField0x2C(1);
        m_barHandleB = fn_8015B8C4(probeB);
        m_barHandleB->field_0x0 =
            GadgetColliDetectCallback(boost::bind(&Helicopter::OnCollisionBarB, this, _1));
    }

    UpdateModelMatrix();

    m_effectTarget = fn_80166AF4();
    {
        UnkWeakHolder_800CC6C8 weakTarget;

        weakTarget.ptr = m_effectTarget;
        m_model->ForAllParts(fn_80169D00, &weakTarget);
        m_effectTarget->PlayRefExternal(-1);
    }

    m_sound = PlayLoopFollowing(0x713B, &m_charInfo->m_position, this);
}

Helicopter::~Helicopter() {
    m_sound.Stop();
}

extern "C" void fn_802F8594(void) {
    RequestResource("HELICOPTER.BIN", REQUEST_BIN);
}

extern "C" void fn_802F8590(void) {}

void Helicopter::Create(SetAdapter *owner) {
    new Helicopter(TaskManager::Instance()->GetTaskRoot(11), owner);
}

void Helicopter::UpdateBody(float dt) {
    if (m_states.Test(STATE_DESTROYED)) {
        if (m_effectTarget.get() != 0) {
            m_effectTarget->fn_80166F88();
            m_effectTarget.reset();
        }
        m_model->Hide();
        m_model->DisableAllCollisionSettings();

        UnkEffectParams_8015F0B8 effect(m_charInfo, 0);

        effect.field_0x44 = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
            RESOURCE_STAGE_GADGET, m_model->GetPartInfo(1000)->clumpFile));
        effect.field_0x40 = m_charInfo->m_position.y;
        effect.field_0x34 = 1.0f;
        effect.field_0x4A = 0;
        effect.field_0x54 = 1;
        fn_8015D93C(&effect);

        UnkManager_80009548::Instance()->StartShake(0.7f, 1.6f, 8.0f, 0);
        ReleaseRider();
        m_sound.Stop();
        AudioManager::Instance()->Play(0x713C, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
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
        if (fn_8000A950(dt)) {
            m_charInfo->field_0x18 = lbl_805E07A0;
        } else {
            m_charInfo->field_0x18 = movement * (1.0f / dt);
        }
        UpdateTilt(dt);
    }

    if (m_states.Test(STATE_RIDDEN)) {
        boost::shared_ptr<CharInfo> rider = m_rider.lock();

        if (rider.get() != 0) {
            SendTouchHang(rider);
        } else {
            ReleaseRider();
        }
    }

    UpdateModelMatrix();
    m_model->Update(dt);
    fn_8015BE9C(m_barHandleA.get(), dt);
    fn_8015BE9C(m_barHandleB.get(), dt);
    if (m_effectTarget.get() != 0) {
        m_effectTarget->fn_8016761C(dt);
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

        DrawDebugLine(line, g_defaultDebugColor, 5.0f);
        break;
    }
    case MOVE_CIRCLE: {
        Vector3 center;

        owner->GetPosition(&center);

        DrawDebugCylinder(center, UnkRotation3(0.5f * lbl_805FAD38, 0.0f, 0.0f), 0, 2.5f,
                          m_params.moveParam0);
        break;
    }
    }
}

void Helicopter::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    m_charInfo->m_rotation.x = 0.0f;
    m_charInfo->m_rotation.z = 0.0f;
    m_charInfo->field_0x18.Clear();
    owner->GetParams(&m_params, sizeof(m_params));

    if (m_params.moveType == MOVE_CIRCLE) {
        Vector3 offset = Vector3(0.0f, 0.0f, -m_params.moveParam0);

        offset = RotateY(offset, DegreesToRadians(m_params.moveParam2));
        m_charInfo->m_position += offset;

        if (!fn_8000A950(m_params.moveParam0) && !fn_8000A950(m_params.moveParam1)) {
            Vector3 forward = Cross(offset, Vector3(0.0f, 1.0f, 0.0f));

            forward.Normalize();
            if (m_params.moveParam1 < 0.0f) {
                forward *= -1.0f;
            }

            UnkRotation3 angles = fn_8040F7F8(&forward);

            m_charInfo->m_rotation.y = angles.y;
        }
    }

    m_states.Clear();
    m_moveState = 0;
    m_moveBack = 0;
    m_moveTimer = 0.0f;
    m_health = 10.0f;
    m_turnSpeed = 0.0f;
}

void Helicopter::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = lbl_805E0720;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    m_model->SetMatrix(&matrix);

    fn_800CCE38(m_target.get(), m_charInfo->m_position);
    fn_800CCE38(m_barTargetA.get(), matrix * s_barCenterA);
    fn_800CCE38(m_barTargetB.get(), matrix * s_barCenterB);

    if (m_states.Test(STATE_RIDDEN)) {
        m_hangPosition = matrix * m_hangOffset;

        Vector3 direction = m_hangPosition - m_charInfo->m_position;

        direction.y = 0.0f;
        direction.Normalize();
        m_hangAngles = fn_8040F7F8(&direction);
    }
}

void Helicopter::MoveStraight(float dt) {
    m_moveTimer += dt;

    switch (m_moveState) {
    case 0:
        if (m_moveTimer < m_params.moveSec && !fn_8000A950(m_params.moveSec)) {
            float phase = m_moveTimer / m_params.moveSec;
            float wave = std::cos(phase * lbl_805FAD38);
            float progress = 0.5f * (1.0f - wave);
            Vector3 move(m_params.moveParam0, m_params.moveParam1, m_params.moveParam2);

            m_owner->GetPosition(&m_charInfo->m_position);
            if (m_moveBack == 0) {
                m_charInfo->m_position += move * progress;
            } else {
                m_charInfo->m_position = m_charInfo->m_position + move * (1.0f - progress);
            }
        } else {
            m_moveTimer = 0.0f;
            m_moveState = 1;
        }
        break;

    case 1:
        if (m_moveTimer > m_params.pauseSec) {
            m_moveTimer = 0.0f;
            if (m_moveBack == 0) {
                m_moveBack = 1;
            } else {
                m_moveBack = 0;
            }
            m_moveState = 0;
        }
        break;
    }
}

void Helicopter::MoveCircle(float dt) {
    if (!fn_8000A950(m_params.moveParam1)) {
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

/* Whether the squared length of vector is below 0.0001 (name inferred).
 * Matching workaround: this inline function stands for an unknown original helper. The original
 * computes this test in place but keeps the character info pointer's operator-> out of line where
 * UpdateTilt reads field_0x18 for it (USA (GUPE8P) 0x802F79C8), as an inline call that takes the
 * vector does; written as an expression on the member, the operator is expanded in place and
 * UpdateTilt is 2 words shorter. Revisit when the original helper is identified. */
static inline bool IsShort(const Vector3 &vector) {
    return vector.x * vector.x + vector.y * vector.y + vector.z * vector.z < 0.0001f;
}

void Helicopter::UpdateTilt(float dt) {
    if (!IsShort(m_charInfo->field_0x18)) {
        /* Matching workaround: horizontal is declared before up. The original keeps up at the
         * lower stack offset (0x60, horizontal at 0x6C), which this compiler gives to the
         * later-declared local; declared the other way round, 12 words of UpdateTilt differ (the
         * stack offsets). Revisit if the original order of these declarations is found. */
        Vector3 horizontal;
        Vector3 up(0.0f, 1.0f, 0.0f);

        fn_8040F990(0, &horizontal, m_charInfo->field_0x18, up);
        if (!IsShort(horizontal)) {
            Vector3 forward(0.0f, 0.0f, 1.0f);

            forward = RotateY(forward, m_charInfo->m_rotation.y);

            float angle = fn_8040F8FC(&forward, &horizontal);

            if (!fn_8000A950(angle)) {
                m_turnSpeed += dt * DegreesToRadians(10.0f);
                m_turnSpeed = Clamp(m_turnSpeed, 0.0f, DegreesToRadians(15.0f));
                angle = Clamp(angle, 0.0f, m_turnSpeed * dt);

                Vector3 axis = Cross(forward, horizontal);

                if (IsShort(axis)) {
                    axis = up;
                }

                forward = fn_8040FD8C(axis, angle) * forward;
                m_charInfo->m_rotation.y = fn_8040F7F8(&forward).y;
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

    for (UnkProbeIterator_80027374 iterator(args.m_hits->Begin()); iterator != args.m_hits->End();
         iterator++) {
        boost::shared_ptr<CharInfo> charInfo =
            WorldSingleton::Instance()->fn_800C4568(iterator.node->GetTarget()).lock();

        if (charInfo.get() != 0 && player == charInfo) {
            Matrix34 matrix;

            matrix = lbl_805E0720;
            matrix.Translate(m_charInfo->m_position);
            matrix.RotateY(m_charInfo->m_rotation.y);
            matrix.RotateX(m_charInfo->m_rotation.x);

            /* The bar in the gadget's current placement. */
            const Line &bar = barA ? s_barA : s_barB;
            /* Copy-initialised: the original copies the constructed segment with the segment's
             * out-of-line copy constructor. */
            Line line = Line(matrix * bar.start, matrix * bar.end);

            m_hangPosition = fn_8040FC3C(&line, &m_charInfo->m_position);

            /* The original copies Matrix34::Inverse's result into a second stack matrix
             * (Matrix34::Copy at USA (GUPE8P) 0x802F77AC) and transforms with the copy. */
            Matrix34 inverse = matrix.Inverse();

            m_hangOffset = inverse * m_hangPosition;
            SendTouchHang(player);
            m_states.Set(STATE_TOUCHED);
            return;
        }
    }
}

void Helicopter::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case 11:
        if (m_states.Test(STATE_TOUCHED)) {
            m_states.Reset(STATE_TOUCHED);
            m_rider = static_cast<RideCommand &>(command).m_rider;
            m_barHandleA->SetFlags(2);
            m_barHandleB->SetFlags(2);
            m_states.Set(STATE_RIDDEN);
        }
        break;
    case 12:
        ReleaseRider();
        break;
    }
    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

void Helicopter::ReleaseRider() {
    m_states.Reset(STATE_RIDDEN);
    m_states.Reset(STATE_TOUCHED);
    m_barHandleA->ClearFlags(2);
    m_barHandleB->ClearFlags(2);
    m_barHandleA->SuspendProbe(1.0f);
    m_barHandleB->SuspendProbe(1.0f);
    m_rider.reset();
}

void Helicopter::OnAttack(AttackCallbackParam &param) {
    param.field_0x54 = 5;

    boost::shared_ptr<CharaColliAttack> attack = param.field_0x0.lock();

    if (attack.get() != 0 && (attack->field_0x40 & 2) == 0) {
        param.field_0x54 = 1;
        if (!m_states.Test(STATE_DESTROYED)) {
            m_health -= param.m_damage;
            if (m_health < 0.0f || fn_8000A950(m_health)) {
                param.field_0x54 = 3;

                boost::shared_ptr<CharInfo> attacker = fn_8015D570(&param);

                if (attacker.get() != 0) {
                    AddScore(attacker, SCORE_CITY_HELICOPTER);
                }
                m_states.Set(STATE_DESTROYED);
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

/* The label callback of the descriptor's entries: the labels of the parameters after "MoveType"
 * follow the value of the last "MoveType" label request (behaviour inferred). */
static const char *fn_802F72A4(UnkParamCursor_800CBC20 *cursor) {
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
    {2, "MoveType", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_802F72A4, 0},
    {4, "MoveParam0", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_802F72A4, 0},
    {4, "MoveParam1", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_802F72A4, 0},
    {4, "MoveParam2", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_802F72A4, 0},
    {4, "MoveSec", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_802F72A4, 0},
    {4, "PauseSec", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_802F72A4, 0},
    {0},
};

GadgetTypeInfo lbl_8055A508 = {
    "Helicopter", fn_802F8594, fn_802F8590, Helicopter::Create, 0, 0, 0xFA2, 1, 0, 10, s_paramInfo,
};
