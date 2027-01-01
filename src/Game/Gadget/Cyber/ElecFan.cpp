/* ElecFan (class name from RTTI; the gadget's descriptor is "ELEC_FAN"): a fan that blows the
 * nearest character info upwards while it stands inside a cylinder above the fan (the parameters
 * "height" and "radius") and the fan runs. A fan with a com id runs while that switch is on. Each
 * frame the fan runs it also starts an ElecFanDraw task, which draws a rising, fading clump at a
 * random point of the rim (behaviour inferred). File name inferred from the class. Method names
 * marked "(name inferred)" are not original. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first); the ElecFanDraw functions come first in the
 * original's .text, so they are defined last. */
#include <cmath>
#include "Game/Gadget/Cyber/ElecFan.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Math/FrameRotationAxes.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Math/SharedConstants.h"
#include "Game/GameState/GameState.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/System/RpAtomicMCC.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/ScaledSinCos.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Math/Random.h"
#include "Game/Common/TaskManager.h"
#include "rw/rpworld.h"
#include "boost/bind.hpp"
#include <cstdint>

using Sonicteam::System::Geometry::Line;

const char *ElecFan::s_name = "ElecFan";

ElecFan::ElecFan(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_FAN, CharInfo::CATEGORY_GADGET);
    CopyFromOwner(m_owner);
}

ElecFan::~ElecFan() {
    boost::shared_ptr<CharInfo> target = m_target.lock();

    if (target && IsPlayerInStream(target)) {
        target->ReceiveCommand(new Player::StreamCommand(false, 4));
    }
}

void ElecFan::UpdateBody(float dt) {
    m_flags.Reset(FLAG_BLOWING);

    if (m_comId != 0) {
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_flags.Set(FLAG_RUNNING);
        } else {
            m_flags.Reset(FLAG_RUNNING);
        }
    } else {
        m_flags.Set(FLAG_RUNNING);
    }

    if (m_flags.Test(FLAG_RUNNING)) {
        BlowCharacter();
    }

    boost::shared_ptr<CharInfo> target = m_target.lock();

    if (target && IsPlayerInStream(target)) {
        Vector3 offset = target->m_position - m_charInfo->m_position;

        const float horizontalDistanceSquared = offset.x * offset.x + offset.z * offset.z;

        if (horizontalDistanceSquared > m_params.radius * m_params.radius ||
            ((offset.y < 0.0f || m_params.height < offset.y) && IsPlayerOnGround(target))) {
            target->ReceiveCommand(new Player::StreamCommand(false, 4));
            m_target.reset();
        } else if (m_params.height < offset.y) {
            Player::PlayerBase *player = dynamic_cast<Player::PlayerBase *>(target.get());

            if (player) {
                target->ReceiveCommand(new AccelerateCommand(player->m_worldUp * -30.0f, 4));
            }
        }
    }

    if (m_flags.Test(FLAG_RUNNING)) {
        float angle = RandomRange(-g_pi, g_pi);
        Vector3 position;

        //! @bug ScaledSinCos sets only x and z. The addition below also reads y, so the draw task
        //! starts at the fan's height plus an unset stack value.
        /* Matching workaround: portable builds use zero vertical offset. The store adds
         * two instructions to UpdateBody. Revisit if an earlier write is found. */
#ifndef SHADOW_MATCHING
        position.y = 0.0f;
#endif
        ScaledSinCos(&position.x, &position.z, angle, m_params.radius);
        position += m_charInfo->m_position;
        new ElecFanDraw(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), position, angle,
                        m_params.radius, 0.5f * m_params.height);
    }
}

void ElecFan::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
}

void ElecFan::UpdateDebug(float) {
    DrawDebugCylinder(m_charInfo->m_position + Vector3(0.0f, 0.5f * m_params.height, 0.0f),
                      0.5f * m_params.height, m_params.radius, Angle3(0.5f * g_pi, 0.0f, 0.0f),
                      ROTATE_ORDER_XYZ);
}

void ElecFan::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetComId(&m_comId);
    owner->GetParams(&m_params, sizeof(m_params));
}

void ElecFan::BlowCharacter() {
    if (m_flags.Test(FLAG_RUNNING)) {
        boost::shared_ptr<CharInfo> target(
            PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position));

        if (target) {
            float dy = target->m_position.y - m_charInfo->m_position.y;

            if (0.0f <= dy && dy < m_params.height) {
                float dx = target->m_position.x - m_charInfo->m_position.x;
                float dz = target->m_position.z - m_charInfo->m_position.z;

                if (dx * dx + dz * dz <= m_params.radius * m_params.radius) {
                    if (!IsPlayerInStream(target)) {
                        target->ReceiveCommand(new ClrVelocityCommand(4));
                        target->ReceiveCommand(new Player::StreamCommand(true, 4));
                    }

                    Vector3 acceleration(0.0f, 1.0f, 0.0f);
                    acceleration *= m_params.power;

                    float above = target->m_position.y - m_charInfo->m_position.y;
                    if (above < 0.0f) {
                        above = 0.0f;
                    }
                    float top = 5.0f * std::cos(g_gameState.clock.totalTime) + m_params.height;
                    acceleration *= (top - above) / top;
                    target->ReceiveCommand(new AccelerateCommand(acceleration, 4));

                    m_target = target;
                    m_flags.Set(FLAG_BLOWING);
                    AudioManager::Instance()->Play(SE_Z2069_ELECWIND_LP, 0, this, SE_OPTION_RENEW,
                                                   0, 5);
                }
            }

            if (!m_flags.Test(FLAG_BLOWING)) {
                Vector3 segmentEnd = target->m_position;
                segmentEnd.y += m_params.height;

                Line segment(target->m_position, segmentEnd);
                /* The original measures from the character info's own position to a segment that
                 * starts there, so the distance is always 0 (kept as in the original). */
                float distance = DistanceToSegment(&target->m_position, &segment, 0);
                if (distance < 10.0f + m_params.radius) {
                    /* At radius 25 and distance 0 the value is 317; storing it in s8 keeps its low
                     * byte, 61 (USA (GUPE8P) 0x802669F4). */
                    const s8 soundValue =
                        static_cast<int>(-127.0f * ((distance - m_params.radius) / 10.0f));
                    AudioManager::Instance()->Play(SE_Z2069_ELECWIND_LP, 0, this, SE_OPTION_RENEW,
                                                   soundValue, 5);
                }
            }
        }
    }
}

void ElecFan::Initialize() {
    RequestResource("DE0403DENSIRYUU.DFF", REQUEST_FILE);
}

void ElecFan::Finalize() {}

void ElecFan::Create(SetAdapter *owner) {
    new ElecFan(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "height", 0, 0, 0, 15.0f, 0.1f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "radius", 0, 0, 0, 25.0f, 0.1f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "power", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_elecFanGadgetTypeInfo = {
    "ELEC_FAN", ElecFan::Initialize, ElecFan::Finalize, ElecFan::Create, 0, 0, 0x7DA, 1, 0,
    10,         s_paramInfo,
};

const char *ElecFanDraw::s_name = "ElecFanDraw";

ElecFanDraw::ElecFanDraw(Task *parent, Vector3 position, float angle, float radius,
                         float halfHeight)
    : Task(parent), m_radius(radius), m_halfHeight(halfHeight), m_position(position),
      m_angle(angle) {
    m_name = s_name;
    m_clump = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "DE0403DENSIRYUU.DFF"));
    m_layer =
        CreateNamedRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Glare), "ElecFan");
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&ElecFanDraw::OnDraw, this, _1));
    m_timer = 0.0f;

    float extent = 300.0f + halfHeight;
    m_boundRadius = std::sqrt(radius * radius + extent * extent);
}

ElecFanDraw::~ElecFanDraw() {}

void ElecFanDraw::Update(float dt) {
    m_timer += dt;
    if (m_timer >= 0.333333f) {
        Finish();
    }
}

void ElecFanDraw::OnDraw(RednerDrawArgs &args) {
    RwSphere sphere;

    sphere.radius = m_boundRadius;
    sphere.center.x = m_position.x;
    sphere.center.y = m_position.y + m_halfHeight;
    sphere.center.z = m_position.z;

    if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, &sphere)) {
        RwRGBA color = {255, 255, 255, 255};

        /* The clump fades out from 0.25 until the end of the task's time (0.333333) and rises 600
         * units over that time: the original's constants are the float values of these
         * expressions. */
        if (m_timer >= 0.25f) {
            float level = 1.0f - (m_timer - 0.25f) / (0.333333f - 0.25f);
            if (level < 0.0f) {
                level = 0.0f;
            } else if (level > 1.0f) {
                level = 1.0f;
            }
            color.red = color.green = color.blue = 255.0f * level;
        }
        SetClumpRenderColor(m_clump, &color);

        RwV3d position = {m_position.x, (600.0f / 0.333333f) * m_timer + m_position.y,
                          m_position.z};
        RwFrame *frame = static_cast<RwFrame *>(m_clump->object.parent);

        RotateY(frame, rwCOMBINEREPLACE, m_angle);
        RwFrameTranslate(frame, &position, rwCOMBINEPOSTCONCAT);
        RwRenderStateSet(rwRENDERSTATECULLMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
        RpClumpRender(m_clump);
        RwRenderStateSet(rwRENDERSTATECULLMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLBACK)));
    }
}
