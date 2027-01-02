/* ElecAccessPanel (class name from RTTI; the gadget's descriptor is "ELEC_ACCESS"): a panel of the
 * electric circuit area that shows ACCESS.BIN with a mission target (GiMissionTarget::Create) above
 * it. When a character hits it while the state of its com id is not 1, it sets that state to 1,
 * switches the model's parts and fades the colour of the model's material setting "mat" from 0 to
 * FF over half a second; it then adds one to the count of the hero mission (of the normal one when
 * g_gameState.sequence.isHardMode is set) if there is one, releases the mission target and keeps
 * passing SE_Z2073_ACCESSPANEL_LP to AudioManager::Play. The owner's ElecAccessPanelData keeps the
 * state between creations (behaviour inferred). File name inferred from the class. Method names
 * marked "(name inferred)" are not original. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The model's collision callback is a boost::function object built with
 * boost::bind(&ElecAccessPanel::OnCollision, this, _1); its manager, invoker and copy functions
 * come from the boost headers. */
#include "Game/Gadget/Cyber/ElecAccessPanel.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/ColorARGB.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Set/SetAdapter.h"
#include "Game/GameState/GameState.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/System/MaterialState.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/System/ClumpUtility.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

/* The two colours of the fade (names inferred). */
static const ColorARGB s_fadeColorStart(0x00, 0x00, 0x00, 0x00);
static const ColorARGB s_fadeColorEnd(0xFF, 0xFF, 0xFF, 0xFF);

const char *ElecAccessPanel::s_name = "ElecAccessPanel";

/* The part callback (name inferred): calls objRpClumpForAllAtomicsToRender on the part's clump
 * when userData is not null and objRpClumpForAllAtomicsToHide otherwise. */
static GadgetModelPart *SetPartVisibility(GadgetModelPart *part, void *userData);

/* The touch of a player (name inferred): unless the state of the panel's com id is 1, sets it to 1
 * and activates the panel. arg is the address of the panel pointer that OnCollision passes. */
static void OnHitChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    ElecAccessPanel **panel = static_cast<ElecAccessPanel **>(arg);

    if (panel) {
        const u8 comId = (*panel)->m_comId;
        if (SwitchManager::Instance()->GetState(comId) != 1) {
            const u8 panelComId = (*panel)->m_comId;
            SwitchManager::Instance()->SetState(panelComId, 1);
            (*panel)->Activate();
        }
    }
}

ElecAccessPanel::ElecAccessPanel(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ELEC_ACCESS_PANEL, CharInfo::CATEGORY_GADGET,
                                      "ElecAccessPanel");
    ReadOwner(owner);

    if (owner->m_adapterState == 0) {
        ElecAccessPanelData *data = new ElecAccessPanelData;

        owner->SetState(data);
        data->m_state = STATE_WAITING;
        m_state = STATE_WAITING;
    } else if (dynamic_cast<ElecAccessPanelData *>(m_owner->m_adapterState)->m_state ==
               STATE_ACTIVE) {
        const u8 comId = m_comId;

        SwitchManager::Instance()->SetState(comId, 1);
    }

    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "ACCESS.BIN");
    m_model->CreateModel(0, 0);
    m_missionTarget =
        GiMissionTarget::Create(Mission::Type::Hero, GiMissionTarget::ORIENTATION_UPRIGHT);
    m_missionTarget->SetFarDistance(1200.0f);
    m_missionTarget->SetVisible(true);
    m_model->EnableMaterialSetting("mat"); /* applies the "mat" entry; the result is unused */

    ElecAccessPanelData *data = dynamic_cast<ElecAccessPanelData *>(m_owner->m_adapterState);

    if (SwitchManager::Instance()->GetState(m_comId) != 1) {
        m_state = STATE_WAITING;
        data->m_state = STATE_WAITING;
        m_model->ForAllParts(SetPartVisibility, 0);
        m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));
        m_model->m_collisionCallback =
            ColliDetectCallback(boost::bind(&ElecAccessPanel::OnCollision, this, _1));
    } else {
        m_state = STATE_ACTIVE;
        data->m_state = STATE_ACTIVE;

        MaterialState *material = m_model->GetMaterialState("mat");

        material->SetColor(0xFF, 0xFF, 0xFF, 0xFF);
        m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(1));
    }
}

ElecAccessPanel::~ElecAccessPanel() {
    if (m_model) {
        delete m_model;
        m_model = 0;
    }
}

void ElecAccessPanel::UpdateBody(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_WAITING:
        break;
    case STATE_ACTIVATING:
        m_model->DisableAllCollisionSettings();
        m_state = STATE_FADING;
        break;
    case STATE_FADING:
        m_timer += dt;
        if (m_timer >= 0.5f) {
            m_timer = 0.5f;
            /* The original repeats the lookup in each branch (one lookup with the id chosen
             * first compiles to different code). */
            if (g_gameState.sequence.isHardMode) {
                boost::shared_ptr<Mission::Mission> mission =
                    MissionManager::Instance()->GetMission(Mission::Type::Normal).lock();

                if (mission) {
                    mission->AddCount(1, Mission::Counter::Success);
                }
            } else {
                boost::shared_ptr<Mission::Mission> mission =
                    MissionManager::Instance()->GetMission(Mission::Type::Hero).lock();

                if (mission) {
                    mission->AddCount(1, Mission::Counter::Success);
                }
            }
            m_missionTarget.reset();
            m_state = STATE_ACTIVE;
        }
        {
            MaterialState *material = m_model->GetMaterialState("mat");
            InterpolateMaterialColor(material, m_timer, 0.0f, 0.5f, s_fadeColorStart,
                                     s_fadeColorEnd);
        }
        break;
    case STATE_ACTIVE:
        AudioManager::Instance()->Play(SE_Z2073_ACCESSPANEL_LP, &m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 5);
        break;
    }

    UpdateModelMatrix();
}

void ElecAccessPanel::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
}

void ElecAccessPanel::UpdateDebug(float) {
    UpdateModelMatrix();
    if (m_model) {
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }
}

void ElecAccessPanel::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix(Matrix34::Translation(m_charInfo->m_position));
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }

    if (m_missionTarget) {
        Vector3 above(0.0f, 34.0f, 0.0f);
        m_missionTarget->SetPosition(above + m_charInfo->m_position);
    }
}

void ElecAccessPanel::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
}

static GadgetModelPart *SetPartVisibility(GadgetModelPart *part, void *userData) {
    if (userData) {
        objRpClumpForAllAtomicsToRender(part->clump);
    } else {
        objRpClumpForAllAtomicsToHide(part->clump);
    }
    return part;
}

void ElecAccessPanel::Activate() {
    m_state = STATE_ACTIVATING;
    m_timer = 0.0f;
    m_model->ForAllParts(SetPartVisibility, reinterpret_cast<void *>(1));

    MaterialState *material = m_model->GetMaterialState("mat");

    material->SetColor(0, 0, 0, 0);

    ElecAccessPanelData *data = dynamic_cast<ElecAccessPanelData *>(m_owner->m_adapterState);

    data->m_state = STATE_ACTIVE;
    m_owner->KeepState();
}

void ElecAccessPanel::OnCollision(ColliDetectArgs &args) {
    ElecAccessPanel *panel = this;

    ForEachPlayerHit(args, OnHitChar, &panel);
}

void ElecAccessPanel::Initialize() {
    RequestResource("ACCESS.BIN", REQUEST_BIN);
}

void ElecAccessPanel::Finalize() {}

void ElecAccessPanel::Create(SetAdapter *owner) {
    new ElecAccessPanel(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_elecAccessPanelGadgetTypeInfo = {
    "ELEC_ACCESS",
    ElecAccessPanel::Initialize,
    ElecAccessPanel::Finalize,
    ElecAccessPanel::Create,
    0,
    0,
    0x7DD,
    1,
    0,
    10,
    0,
};
