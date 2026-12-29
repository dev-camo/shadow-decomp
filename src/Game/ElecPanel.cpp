/* The ELEC_PANEL gadget (class described in Game/ElecPanel.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The attack and collision callbacks are boost::function objects built with
 * boost::bind(&ElecPanel::method, this, _1); their managers, invokers and copy functions come from
 * the boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/ElecPanel.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/DebugDisp.h"
#include "Game/ElecPanelManagerTask.h"
#include "Game/GadgetCharCollision.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/PlayerBase.h"
#include "Game/Singleton.h"
#include "Game/SetAdapter.h"
#include "Game/PlayerManager.h"
#include "Game/SwitchManager.h"
#include "Game/MaterialState.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/TaskManager.h"
#include "Game/CharaColliManager.h"
#include "Game/CharaColliMoveRecord.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResultIterator;

const char *ElecPanel::s_name = "ElecPanel";

ElecPanel::ElecPanel(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_FOOTING_MOVABLE, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);

    if (m_type == TYPE_SWITCH) {
        if (owner->m_adapterState == 0) {
            ElecPanelData *data = new ElecPanelData;
            owner->SetState(data);
            data->m_colour = m_params.colour;
            m_colour = m_params.colour;
        } else {
            m_colour = dynamic_cast<ElecPanelData *>(m_owner->m_adapterState)->m_colour;
        }
    } else {
        m_colour = m_params.colour;
    }

    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "PANEL.BIN");
    m_model->CreateModel(m_colour, 0);
    m_model->EnableMaterialSetting("mat");
    m_activeFade = 0.0f;
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->SetDamageCallback(ATTACK_LEVEL_1,
                                  AttackCallback(boost::bind(&ElecPanel::OnDamage, this, _1)));
    }

    Vector3 size(7.5f, 1.0f, 7.5f);
    boost::shared_ptr<CharaColliBase> probe = CharaColliManagerSingleton::Instance()->CreateBox(
        m_charInfo, size, 0x40000, CULLING_GROUP_TRIGGER, 0, Vector3(0.0f, -1.0f, 0.0f),
        g_zeroRotation, ROTATE_ORDER_XYZ);
    m_charCollision = CreateGadgetCharCollision(probe);
    m_charCollision->m_collisionCallback =
        GadgetColliDetectCallback(boost::bind(&ElecPanel::OnCollision, this, _1));
    m_charCollision->m_collisionEndCallback =
        GadgetColliDetectCallback(boost::bind(&ElecPanel::OnCollisionEnd, this, _1));
    m_charCollision->EnableCollisionCallbacks();

    UpdateModelMatrix();
    ElecPanelManagerSingleton::Instance()->RegisterPanel(this);
    m_cooldownTimer = 0.0f;
    //! @bug m_changedThisFrame is never initialised. OnDamage and OnCollision test it before
    //! anything clears it, and for a move panel (TYPE_MOVE) the first UpdateBody runs
    //! MOVE_STATE_INIT, which does not clear it either; only MOVE_STATE_WAIT and the fixed panel's
    //! path store false.
#ifndef SHADOW_MATCHING
    m_changedThisFrame = false;
#endif
}

ElecPanel::~ElecPanel() {
    if (m_type == TYPE_MOVE) {
        SwitchManager::Instance()->SetState(m_comId, 0);
    }
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
    ElecPanelManagerSingleton::Instance()->UnregisterPanel(this);
    m_touchingChars.clear();
}

void ElecPanel::UpdateBody(float dt) {
    if (m_model != 0) {
        m_model->Update(dt);
    }

    if (m_type == TYPE_MOVE) {
        switch (m_moveState) {
        case MOVE_STATE_INIT: {
            Vector3 move(m_params.moveVectorX, m_params.moveVectorY, m_params.moveVectorZ);
            m_moveDistance = move.LengthSquared();
            m_velocity = Vector3(0.0f, 0.0f, 0.0f);
            m_acceleration = move.Normalized() * m_params.accel;
            m_moveState = MOVE_STATE_WAIT;
            break;
        }
        case MOVE_STATE_WAIT:
            if (SwitchManager::Instance()->GetState(m_comId) == 1) {
                m_moveState = MOVE_STATE_MOVING;
            } else {
                if (m_cooldownTimer == 0.0f) {
                    m_touchingChars.clear();
                } else {
                    m_cooldownTimer -= dt;
                    if (m_cooldownTimer < 0.0f) {
                        m_cooldownTimer = 0.0f;
                    }
                }
                m_changedThisFrame = false;
            }
            break;
        case MOVE_STATE_MOVING: {
            Vector3 start;
            m_owner->GetPosition(&start);
            IntegrateMotion(&m_charInfo->m_position, &m_velocity, &m_acceleration, 0.0f, dt);
            AudioManager::Instance()->Play(SE_Z2055_PANEL_MOVING_LP, &m_charInfo->m_position, this,
                                           SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 5);
            if ((m_charInfo->m_position - start).LengthSquared() >= m_moveDistance) {
                Vector3 move(m_params.moveVectorX, m_params.moveVectorY, m_params.moveVectorZ);
                m_charInfo->m_position = start + move;
                m_moveState = MOVE_STATE_ARRIVED;
            }
            break;
        }
        case MOVE_STATE_ARRIVED:
            break;
        }
    } else {
        if (m_cooldownTimer == 0.0f) {
            m_touchingChars.clear();
        } else {
            m_cooldownTimer -= dt;
            if (m_cooldownTimer < 0.0f) {
                m_cooldownTimer = 0.0f;
            }
        }
        m_changedThisFrame = false;
    }

    UpdateModelMatrix();

    u8 comId = m_comId;
    if (comId != 0 && SwitchManager::Instance()->GetState(comId) == 1) {
        if (m_type == TYPE_SWITCH && m_activeFade == 0.0f) {
            ElecPanelData *data = dynamic_cast<ElecPanelData *>(m_owner->m_adapterState);
            data->m_colour = m_colour;
        }
        if (m_activeFade < 1.0f) {
            m_activeFade += dt;
            if (m_activeFade > 1.0f) {
                m_activeFade = 1.0f;
            }
            MaterialState *material = m_model->GetMaterialState("mat");
            material->SetColorAlpha(255.0f * m_activeFade);
            material->SetColorRed(255.0f * m_activeFade);
            material->SetColorGreen(255.0f * m_activeFade);
            material->SetColorBlue(255.0f * m_activeFade);
        }
    }

    m_charCollision->Update(dt);
}

void ElecPanel::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);

    if (m_model != 0) {
        m_model->UpdateMotion();
        UpdateModelMatrix();

        if (m_params.colour != m_colour) {
            m_colour = m_params.colour;
            m_model->DisableAllMaterialSettings();
            m_model->DeleteAllModels();
            m_model->CreateModel(m_colour, 0);
            m_model->EnableMaterialSetting("mat");
        }

        /* Draws the move vector from the panel's position as a debug line. */
        Vector3 start(m_charInfo->m_position);
        Vector3 move(m_params.moveVectorX, m_params.moveVectorY, m_params.moveVectorZ);
        move += start;
        DrawDebugLine(Line(start, move), g_defaultDebugColor);
        m_model->DrawDebug();
    }

    ElecPanelManagerSingleton::Instance()->RemoveOwner(owner);
}

void ElecPanel::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_type = m_params.type;
    m_moveState = MOVE_STATE_INIT;
}

void ElecPanel::UpdateModelMatrix() {
    if (m_model != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);
    }
}

void ElecPanel::OnCollision(ColliDetectArgs &args) {
    if (SwitchManager::Instance()->GetState(m_comId) != 1) {
        std::set<boost::weak_ptr<CharInfo> >::iterator found;
        std::set<boost::weak_ptr<CharInfo> > touching;

        /* A player still standing on the panel restarts the pause after a colour change. */
        for (found = m_touchingChars.begin(); found != m_touchingChars.end(); found++) {
            boost::shared_ptr<CharInfo> info(*found);
            if (info && info->GetId() == CharInfo::ID_PLAYER &&
                info->GetCategory() == CharInfo::CATEGORY_PLAYER) {
                m_cooldownTimer = 0.3333f;
            }
        }

        CollisionResultIterator hit;
        for (hit = args.m_hits->Begin(); hit != args.m_hits->End(); hit++) {
            boost::shared_ptr<CharInfo> info(
                CharaColliManagerSingleton::Instance()->GetOwner((*hit)->GetTarget()));
            if (info && info->GetId() == CharInfo::ID_PLAYER &&
                info->GetCategory() == CharInfo::CATEGORY_PLAYER) {
                if (m_cooldownTimer == 0.0f) {
                    found = m_touchingChars.find(boost::weak_ptr<CharInfo>(info));
                    if (found == m_touchingChars.end() && !m_changedThisFrame) {
                        NextColour();
                        m_changedThisFrame = true;
                        m_cooldownTimer = 0.3333f;
                    }
                }
                touching.insert(boost::weak_ptr<CharInfo>(info));
            }
        }

        m_touchingChars = touching;
    }
}

void ElecPanel::OnCollisionEnd(ColliDetectArgs &args) {
    if (SwitchManager::Instance()->GetState(m_comId) != 1) {
        m_cooldownTimer = 0.3333f;
    }
}

void ElecPanel::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;

    if (SwitchManager::Instance()->GetState(m_comId) != 1) {
        std::set<boost::weak_ptr<CharInfo> >::iterator found;
        bool riddenByPlayer = false;

        /* Whether the nearest player rides a vehicle whose character info is this panel's. */
        boost::shared_ptr<CharInfo> nearest(
            PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position));
        if (nearest) {
            boost::shared_ptr<Player::PlayerBase> player =
                boost::dynamic_pointer_cast<Player::PlayerBase>(nearest);
            if (player) {
                CharaColliMoveRecord *record = player->GetMoveRecord();
                if (record != 0 && record->IsValid()) {
                    boost::shared_ptr<CharInfo> vehicle = record->m_charInfo.lock();
                    if (vehicle == m_charInfo) {
                        riddenByPlayer = true;
                    }
                }
            }
        }

        if (m_cooldownTimer > 0.0f) {
            return;
        }

        boost::shared_ptr<CharaColliAttack> attack(param.m_attacker);
        if (attack &&
            (attack->m_kindFlags & (ATTACK_KIND_BULLET | ATTACK_KIND_STICK | ATTACK_KIND_LASER |
                                    ATTACK_KIND_EXPLOSION | ATTACK_KIND_HOMING_BULLET))) {
            boost::shared_ptr<CharInfo> attacker(attack->m_owner);
            if (attacker && attacker->GetCategory() == CharInfo::CATEGORY_PLAYER) {
                found = m_touchingChars.find(boost::weak_ptr<CharInfo>(attacker));
                if (found == m_touchingChars.end()) {
                    if (!m_changedThisFrame && !riddenByPlayer) {
                        NextColour();
                        m_changedThisFrame = true;
                    }
                    m_touchingChars.insert(boost::weak_ptr<CharInfo>(attacker));
                }
            }
        }
    }
}

void ElecPanel::NextColour() {
    if (++m_colour >= COLOUR_COUNT) {
        m_colour = COLOUR_RED;
    }
    m_model->DisableAllMaterialSettings();
    m_model->DeleteAllModels();
    m_model->CreateModel(m_colour, 0);
    m_model->EnableMaterialSetting("mat");
    ElecPanelManagerSingleton::Instance()->QueueGroupCheck(m_comId);

    switch (m_colour) {
    case COLOUR_RED:
        AudioManager::Instance()->Play(SE_Z2050_COLORPANEL_C, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;
    case COLOUR_YELLOW:
        AudioManager::Instance()->Play(SE_Z2051_COLORPANEL_D, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;
    case COLOUR_GREEN:
        AudioManager::Instance()->Play(SE_Z2052_COLORPANEL_E, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;
    case COLOUR_BLUE:
        AudioManager::Instance()->Play(SE_Z2053_COLORPANEL_F, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;
    }
}

/* The descriptor's load callback: loads the model file and creates the manager task once. */
void ElecPanel::Initialize() {
    RequestResource("PANEL.BIN", REQUEST_BIN);
    ElecPanelManagerSingleton::Instance()->CollectOwners();
    if (ElecPanelManagerSingleton::Instance()->m_task == 0) {
        ElecPanelManagerSingleton::Instance()->m_task =
            new ElecPanelManagerTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::PostManager));
    }
}

/* The descriptor's release callback: deletes the manager task and empties the panel data. */
void ElecPanel::Finalize() {
    ElecPanelManagerTask *manager = ElecPanelManagerSingleton::Instance()->m_task;
    delete manager;
    ElecPanelManagerSingleton::Instance()->Clear();
}

/* The descriptor's create callback. */
void ElecPanel::Create(SetAdapter *owner) {
    new ElecPanel(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static const char *s_colourLabels[ElecPanel::COLOUR_COUNT] = {"Color : Red", "Color : Yellow",
                                                              "Color : Green", "Color : Blue"};
static const char *s_typeLabels[2] = {"Type : switch", "Type : move"};

/* The descriptor's label callback: names the values of the colour (entry 0) and type (entry 1)
 * parameters. */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    if (cursor->m_index == 0) {
        return s_colourLabels[cursor->m_value];
    } else if (cursor->m_index == 1) {
        return s_typeLabels[cursor->m_value];
    }
    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "Color", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "Type", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "Accell", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveVectorX", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveVectorY", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveVectorZ", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_elecPanelGadgetTypeInfo = {
    "ELEC_PANEL", ElecPanel::Initialize, ElecPanel::Finalize, ElecPanel::Create, 0, 0, 0x7D2, 1, 0,
    10,           s_paramInfo,
};
