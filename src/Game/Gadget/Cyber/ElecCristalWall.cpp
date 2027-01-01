/* The ElecCristalWall gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The model attack object's callback is a boost::function object built with
 * boost::bind(&ElecCristalWall::OnDamage, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/Gadget/Cyber/ElecCristalWall.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/System/MaterialState.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Math/Random.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The colours of the "mat" part (names inferred), each applied only when the part is found: during
 * the appearance the colour is set along a fade from the first to the second, and while the flash
 * timer is not running its last three bytes are then overwritten with the health colour, which goes
 * from the second (6 health) through the third (3 health) towards the fourth. */
static const ColorARGB s_appearColorStart(0xFF, 0x00, 0x00, 0x00);
static const ColorARGB s_appearColorEnd(0xFF, 0x00, 0x33, 0x00);
static const ColorARGB s_damageColorMiddle(0xFF, 0x26, 0x26, 0x00);
static const ColorARGB s_damageColorEnd(0xFF, 0x33, 0x00, 0x00);

const char *ElecCristalWall::s_name = "ElecCristalWall";

ElecCristalWall::ElecCristalWall(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ELEC_CIRCUIT, CharInfo::CATEGORY_GADGET,
                                      "ElecCristalWall");
    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "WALL.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableMaterialSetting("mat");
    m_model->EnableCollisionSetting("col", m_charInfo);

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->SetDamageCallback(
            ATTACK_LEVEL_1, AttackCallback(boost::bind(&ElecCristalWall::OnDamage, this, _1)));
    }

    CopyFromOwner(m_owner);
    m_state = STATE_RESET;
    m_health = 6;

    switch (RandomInt(3)) {
    case 0:
        m_rotateOrder = ROTATE_ORDER_XYZ;
        break;
    case 1:
        m_rotateOrder = ROTATE_ORDER_YXZ;
        break;
    case 2:
        m_rotateOrder = ROTATE_ORDER_ZXY;
        break;
    }

    m_appearRotation.x = g_pi * (RandomInt(2) != 0 ? 1.0f : -1.0f);
    m_appearRotation.y = g_pi * (RandomInt(2) != 0 ? 1.0f : -1.0f);
    m_appearRotation.z = g_pi * (RandomInt(2) != 0 ? 1.0f : -1.0f);
    UpdateModelMatrix();
}

ElecCristalWall::~ElecCristalWall() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void ElecCristalWall::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_RESET:
        m_state = STATE_WAITING;
        /* The result is not used. */
        m_model->GetMaterialState("mat");
        break;

    case STATE_WAITING:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = STATE_APPEARING;
            m_appearTime = 0.0f;
            m_appearOffset.x = m_appearOffset.y = 0.0f;
            m_appearOffset.z = -75.0f;

            m_appearOffset = RotateX(m_appearOffset, DegreesToRadians(m_params.appearAngleX));
            m_appearOffset = RotateY(m_appearOffset, DegreesToRadians(m_params.appearAngleY));

            m_owner->GetPosition(&m_position);
            m_position += m_appearOffset;
            AudioManager::Instance()->Play(SE_Z2063_CWALL_APPEAR, &m_position, 0,
                                           SE_OPTION_POSITION);
        }
        break;

    case STATE_APPEARING: {
        m_appearTime += dt;
        if (m_appearTime > 1.0f) {
            m_appearTime = 1.0f;
            m_state = STATE_APPEARED;

            MaterialState *material = m_model->GetMaterialState("mat");
            if (material) {
                material->SetColorRed(0xC8);
                material->SetColorGreen(0xFF);
                material->SetColorBlue(0xFF);
            }
            m_flashTime = 0.25f;
        }

        MaterialState *material = m_model->GetMaterialState("mat");
        if (material) {
            InterpolateMaterialColor(material, m_appearTime, 0.0f, 1.0f, s_appearColorStart,
                                     s_appearColorEnd);
        }

        /* The remaining part of the offset and of the spin: cos^3 of a quarter turn times the
         * appear time, from 1 down to 0. */
        float cosine = std::cos(m_appearTime * g_pi * 0.5f);
        float remaining = cosine * cosine * cosine;

        m_owner->GetPosition(&m_position);
        m_position += m_appearOffset * remaining;
        m_rotation.x = m_appearRotation.x * remaining;
        m_rotation.y = m_appearRotation.y * remaining;
        m_rotation.z = m_appearRotation.z * remaining;
        break;
    }

    case STATE_HEALTH_USED_UP:
        if (m_health <= 0) {
            ShowBreakEffect();
            Deactivate();
            Finish();
            return;
        }
        break;
    }

    UpdateModelMatrix();

    if (m_flashTime > 0.0f) {
        m_flashTime -= dt;
        if (m_flashTime < 0.0f) {
            m_flashTime = 0.0f;
        }
    } else {
        MaterialState *material = m_model->GetMaterialState("mat");
        if (material) {
            /* The original divides by the health in the lower half, so t passes 1 below 2 health
             * and the blend extrapolates: at 1 health, byte 2 is 0 * 2 + 0x26 * -1 = -38, which the
             * original converts and stores as its low byte, 0xDA (USA 0x801F94B0-0x801F94BC). */
            if (m_health <= 3) {
                float t = (float)(3 - m_health) / m_health;

                material->SetColorRed(s_damageColorEnd.red * t +
                                      s_damageColorMiddle.red * (1.0f - t));
                material->SetColorGreen(s_damageColorEnd.green * t +
                                        s_damageColorMiddle.green * (1.0f - t));
                material->SetColorBlue(s_damageColorEnd.blue * t +
                                       s_damageColorMiddle.blue * (1.0f - t));
            } else {
                float t = (float)(6 - m_health) / 3.0f;

                material->SetColorRed(s_damageColorMiddle.red * t +
                                      s_appearColorEnd.red * (1.0f - t));
                material->SetColorGreen(s_damageColorMiddle.green * t +
                                        s_appearColorEnd.green * (1.0f - t));
                material->SetColorBlue(s_damageColorMiddle.blue * t +
                                       s_appearColorEnd.blue * (1.0f - t));
            }
        }
    }
}

void ElecCristalWall::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    m_state = STATE_RESET;
    UpdateModelMatrix();
    if (m_model) {
        m_model->UpdateMotion();
    }
}

void ElecCristalWall::UpdateDebug(float) {
    m_owner->GetPosition(&m_position);
    m_rotation.x = m_rotation.y = m_rotation.z = 0.0f;

    Vector3 direction(0.0f, 0.0f, -30.0f);

    direction = RotateX(direction, DegreesToRadians(m_params.appearAngleX));
    direction = RotateY(direction, DegreesToRadians(m_params.appearAngleY));
    Line line(m_charInfo->m_position, m_charInfo->m_position + direction);

    DrawDebugLine(line, 3.0f, g_defaultDebugColor);
    if (m_model) {
        m_model->DrawDebug();
    }
}

void ElecCristalWall::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    if (m_params.type == TYPE_VERTICAL) {
        Matrix34 matrix;

        SetRotationMatrix(&matrix, &m_charInfo->m_rotation, ROTATE_ORDER_ZXY);
        matrix.RotateX(0.5f * g_pi);
        GetRotZXY(&m_charInfo->m_rotation, &matrix);
    }
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
}

void ElecCristalWall::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_position);
        RotateMatrix(&matrix, &m_rotation, m_rotateOrder);
        RotateMatrix(&matrix, &m_charInfo->m_rotation, ROTATE_ORDER_ZXY);
        m_model->SetMatrix(&matrix);
    }
}

void ElecCristalWall::OnDamage(AttackCallbackParam &param) {
    if (m_flashTime == 0.0f && m_state == STATE_APPEARED) {
        MaterialState *material = m_model->GetMaterialState("mat");
        if (material) {
            material->SetColorRed(0xC8);
            material->SetColorGreen(0xC8);
            material->SetColorBlue(0);
        }
        m_flashTime = 0.125f;

        m_health--;
        if (m_health <= 0) {
            param.m_result = ATTACK_RESULT_DESTROYED;
            m_state = STATE_HEALTH_USED_UP;
            AudioManager::Instance()->Play(SE_Z2065_CWALL_BREAK, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        } else {
            param.m_result = ATTACK_RESULT_DAMAGED;
            AudioManager::Instance()->Play(SE_Z2064_CWALL_DAMAGE, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
    } else {
        param.m_result = ATTACK_RESULT_DAMAGED;
    }
}

void ElecCristalWall::ShowBreakEffect() {
    if (m_model) {
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(1);

        if (partInfo) {
            ResourceManager *resources = ResourceManager::Instance();
            EffectCrash3DRParams parameters(m_charInfo, 0);

            parameters.speed = 1.5f;
            parameters.clump = static_cast<RpClump *>(
                resources->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
            parameters.playsEffects = 0;
            parameters.time = 150;
            SetEffectCrash3D_R(&parameters);
        }
    }
}

void ElecCristalWall::Initialize() {
    RequestResource("WALL.BIN", REQUEST_BIN);
}

void ElecCristalWall::Finalize() {}

void ElecCristalWall::Create(SetAdapter *owner) {
    new ElecCristalWall(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static const char *s_typeLabels[ElecCristalWall::TYPE_COUNT] = {"type< Horizontal >",
                                                                "type< Vertical   >"};

/* The label callback of the descriptor's first parameter (name inferred). */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    switch (cursor->m_index) {
    case 0:
        return s_typeLabels[cursor->m_value];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "", ElecCristalWall::TYPE_HORIZONTAL, ElecCristalWall::TYPE_HORIZONTAL,
     ElecCristalWall::TYPE_VERTICAL, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "AppearAngleX", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "AppearAngleY", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_elecCristalWallGadgetTypeInfo = {
    "ELEC_WALL",
    ElecCristalWall::Initialize,
    ElecCristalWall::Finalize,
    ElecCristalWall::Create,
    0,
    0,
    0x7D7,
    1,
    0,
    10,
    s_paramInfo,
};
