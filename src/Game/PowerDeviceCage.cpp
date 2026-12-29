/* The POWER_DEVICE_CAGE gadget (classes described in Game/PowerDeviceCage.h). File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The model's collision callback and the attack object's callback are boost::function objects
 * built with boost::bind(&PowerDeviceCage::method, this, _1); their managers, invokers and copy
 * functions come from the boost headers. */
/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h are included only for the RTTI
 * records that their never-called stand-in functions emit (see the notes there); no code in this
 * file uses them. TNumEdit.h comes first, in the order their names appear in the unit's .rodata
 * (alphabetical order would reverse them). Revisit when the original inline functions or their
 * real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetCollision.h"
#include "Game/PowerDeviceCage.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/MetersToUnits.h"
#include "Game/SetAdapter.h"
#include "Game/GadgetCharCollision.h"
#include "Game/CameraManager.h"
#include "Game/SwitchManager.h"
#include "Game/GiMissionTarget.h"
#include "Game/AudioManager.h"
#include "Game/GadgetParticleCtrl.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/MissionManager.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The height of m_object above the character info and the distance beyond which it is not drawn
 * (names inferred from their uses). */
static const float s_objectHeight = MetersToUnits(5.8f);
static const float s_objectFarDistance = MetersToUnits(20.0f);

const char *PowerDeviceCage::s_name = "PowerDeviceCage";

/* The touch of a player: sets FLAG_TOUCHED of the cage, which OnCollision passes as the context
 * (name inferred). */
static void OnHitChar(boost::shared_ptr<CharInfo> hit, void *context) {
    PowerDeviceCage *cage = static_cast<PowerDeviceCage *>(context);

    if (cage != 0) {
        cage->m_flags.Set(PowerDeviceCage::FLAG_TOUCHED);
    }
}

void PowerDeviceCage::Initialize() {
    RequestResource("POWERDEVICECAGE.BIN", REQUEST_BIN);
}

void PowerDeviceCage::Finalize() {}

void PowerDeviceCage::Create(SetAdapter *owner) {
    new PowerDeviceCage(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

PowerDeviceCage::PowerDeviceCage(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_state(STATE_IDLE), m_flags(0) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_POWER_DEVICE_CAGE, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "POWERDEVICECAGE.BIN");
    m_model->CreateModel(m_params.model, 0);
    m_model->EnableMaterialSetting(0);
    m_model->EnableMaterialSetting(1);
    m_model->EnableCollisionSetting("AllColli", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&PowerDeviceCage::OnCollision, this, _1));

    {
        boost::shared_ptr<CharaColliAttack> attack = m_model->CreateAttack("AllColli").lock();

        if (attack.get() != 0) {
            attack->SetDamageCallback(
                ATTACK_LEVEL_1, AttackCallback(boost::bind(&PowerDeviceCage::OnDamage, this, _1)));
        }
    }

    UpdateModelMatrix();

    if (owner->m_adapterState == 0) {
        owner->SetState(new PowerDeviceCageSetState);
    }

    /* The original reads the flag here without a dynamic_cast (there is no __dynamic_cast call). */
    if (static_cast<PowerDeviceCageSetState *>(owner->m_adapterState)->m_triggered) {
        m_state = STATE_ACTIVE;
    } else {
        m_state = STATE_IDLE;
    }

    EnterState(m_state);
    UpdateModelMatrix();
}

PowerDeviceCage::~PowerDeviceCage() {
    m_idleSound.Stop();
    m_activeSound.Stop();
}

void PowerDeviceCage::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_ACTIVE:
        break;

    case STATE_IDLE:
        if (m_flags.Test(FLAG_TOUCHED)) {
            ExitState(m_state);
            m_state = STATE_ACTIVE;
            EnterState(m_state);
            CameraManager::Instance()->StartShake(4.0f, 1.0f, 20.0f, 0);
            /* As in the constructor, no dynamic_cast. */
            static_cast<PowerDeviceCageSetState *>(m_owner->m_adapterState)->m_triggered = true;
            m_owner->KeepState();
            SwitchManager::Instance()->SetStateAndKeep(m_comId, 1);

            {
                boost::shared_ptr<Mission::Mission> mission =
                    MissionManager::Instance()->GetMission(Mission::Type::Dark).lock();

                if (mission.get() != 0) {
                    mission->AddCount(1, Mission::Counter::Success);
                }
            }

            m_flags.Reset(FLAG_TOUCHED);
        }
        break;
    }

    UpdateModelMatrix();
    m_model->Update(dt);

    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }
}

void PowerDeviceCage::ResetFromOwner(SetAdapter *owner) {
    PowerDeviceCageParams previous = m_params;

    ReadOwner(owner);

    if (m_params.model != previous.model) {
        m_model->DeleteAllModels();
        m_model->CreateModel(m_params.model, 0);
        ExitState(m_state);
        EnterState(m_state);
    }

    UpdateModelMatrix();
    m_model->DrawDebug();
    m_model->UpdateMotion();
}

void PowerDeviceCage::ExitState(State state) {
    switch (state) {
    case STATE_ACTIVE:
        m_model->ReleaseAllMotions();
        m_particleCtrl.reset();
        m_activeSound.Stop();
        break;

    case STATE_IDLE:
        m_idleSound.Stop();
        break;
    }
}

void PowerDeviceCage::EnterState(State state) {
    switch (state) {
    case STATE_ACTIVE:
        m_model->SetupMotion("CoreMtn");
        m_model->EnableMotionLoop("CoreMtn");
        m_model->EnableMotionYMove();
        m_model->RequestMotion("CoreMtn");
        m_model->SetupMotion(m_params.model);
        m_model->EnableMotionLoop(m_params.model);
        m_model->EnableMotionYMove();
        m_model->RequestMotion(m_params.model);
        m_particleCtrl = CreateGadgetParticleCtrl();

        {
            WeakGadgetParticleCtrl weakParticleCtrl;

            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
            m_particleCtrl->PlayRefExternal(0);
        }

        m_activeSound = PlayLoopAt(SE_Z3058_POWEROTATE, &m_charInfo->m_position, this);
        m_object.reset();
        break;

    case STATE_IDLE: {
        m_idleSound = PlayLoopAt(SE_Z3056_POWERIDLE, &m_charInfo->m_position, this);
        m_object = GiMissionTarget::Create(Mission::Type::Dark, 0);
        m_object->SetFarDistance(s_objectFarDistance);
        m_object->SetVisible(true);

        Vector3 above(0.0f, s_objectHeight, 0.0f);

        const Vector3 &objectPosition = above + m_charInfo->m_position;
        m_object->SetPosition(objectPosition);
        break;
    }
    }
}

void PowerDeviceCage::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
}

void PowerDeviceCage::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

void PowerDeviceCage::OnCollision(ColliDetectArgs &args) {
    if (m_state == STATE_IDLE) {
        ForEachPlayerHit(args, OnHitChar, this);
    }
}

void PowerDeviceCage::OnDamage(AttackCallbackParam &param) {
    if (IsAttackedByPlayerOrNpc(param)) {
        boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock();

        if (attack.get() != 0 && !(attack->m_kindFlags & ATTACK_KIND_JUMP)) {
            AudioManager::Instance()->Play(SE_Z3060_POWERBARRIER, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
    }

    param.m_result = ATTACK_RESULT_BLOCKED;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "MODEL 0:Out 1:In", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_powerDeviceCageGadgetTypeInfo = {
    "POWER_DEVICE_CAGE",
    PowerDeviceCage::Initialize,
    PowerDeviceCage::Finalize,
    PowerDeviceCage::Create,
    0,
    0,
    0x839,
    1,
    0,
    10,
    s_paramInfo,
};
