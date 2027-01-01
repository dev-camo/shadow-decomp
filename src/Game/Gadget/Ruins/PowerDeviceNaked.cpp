/* PowerDeviceNaked (class name from RTTI): the gadget of a power device (model file
 * POWERDEVICENAKED.BIN) built from two models, a base and a core. The core takes damage from
 * attacks, shows its damage level in its colours and breaks when its health runs out; the health
 * and the broken flag are kept in a PowerDeviceNakedSetState (class name from RTTI, derived from
 * SetAdapterState) that the owner remembers (behaviour inferred). File name inferred from the
 * class. Method and member names marked "(name inferred)" are not original. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Math/ColorARGB.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Set/SetAdapterState.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/Set/SetAdapter.h"
#include "Game/GameState/GameState.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/System/MaterialState.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The gadget parameters in the order of the descriptor's table ("MODEL 0:Out 1:In"). */
struct PowerDeviceNakedParams {
    /* 0x0 */ u32 model; /* 0 Out or 1 In; passed to the base model's CreateModel */
};
CHECK_SIZEOF(PowerDeviceNakedParams, 0x4);

class PowerDeviceNaked : public Gadget {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_INTACT = 0, /* the core can be attacked */
        STATE_BROKEN = 1
    };

    /* Flag bits (names inferred). */
    enum Flag {
        FLAG_BREAK = 0,        /* the core has no health left: the next update breaks it */
        FLAG_BLINKING = 1,     /* the core blinks after a hit */
        FLAG_LEVEL_CHANGED = 2 /* the next update shows the core's new damage level */
    };

    PowerDeviceNaked(Task *parent, SetAdapter *owner);
    virtual ~PowerDeviceNaked();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests POWERDEVICENAKED.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position, the rotation, the parameters and the com id from the owner (name
     * inferred). */
    void ReadOwner(SetAdapter *owner);
    /* When both models exist, places them at the character info, m_target above it and, while there
     * is one, m_missionTarget above it (name inferred). */
    void UpdateModelMatrix();
    /* Gives each core part that GadgetModelInfo::GetMaterialState finds the colour of the damage
     * level and passes the level's id to m_particleCtrl when there is one (name inferred). */
    void ApplyDamageLevel();
    /* Sets up what a state shows (name inferred). */
    void EnterState(State state);
    /* The core attack object's callback (behaviour inferred): an accepted attack takes the attack's
     * damage from the core's health. */
    void OnDamage(AttackCallbackParam &param);

    static const char *s_name;

    /* The names of the members below are inferred. */
    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<Target> m_target;
    /* Present while the core is intact. */
    /* 0x40 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x48 */ boost::shared_ptr<GadgetModelInfo> m_model; /* the base */
    /* 0x50 */ boost::shared_ptr<GadgetModelInfo> m_coreModel;
    /* 0x58 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x60 */ float m_flashTimer; /* seconds of blinking left after a hit */
    /* 0x64 */ State m_state;
    /* 0x68 */ BitSet32 m_flags; /* Flag bits */
    /* 0x6C */ PowerDeviceNakedParams m_params;
    /* 0x70 */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
    /* 0x74 */ AudioLoopHandle m_sound;
};
CHECK_SIZEOF_GC(PowerDeviceNaked, 0x90);
CHECK_SIZEOF_PS2(PowerDeviceNaked, 0xB0);

/* The state that the owner remembers between the creations of the gadget (class name from RTTI,
 * derived from SetAdapterState; member names inferred): the core's health, 12 when full, and
 * whether the core has been broken. */
class PowerDeviceNakedSetState : public SetAdapterState {
  public:
    PowerDeviceNakedSetState() : m_health(12.0f), m_broken(false) {}

    virtual ~PowerDeviceNakedSetState() {}

    /* 0x4 */ float m_health;
    /* 0x8 */ bool m_broken;
};
CHECK_SIZEOF(PowerDeviceNakedSetState, 0xC);

/* The height of m_target above the character info and the colours of the two core parts for each
 * damage level (names inferred from their uses). */
static const float s_targetHeight = MetersToUnits(3.5f);
static const ColorARGB s_part0Colors[4] = {
    ColorARGB(0xFF, 0x13, 0xFF, 0x68),
    ColorARGB(0xFF, 0xFF, 0xFC, 0x00),
    ColorARGB(0xFF, 0xFF, 0x71, 0x00),
    ColorARGB(0xFF, 0xFF, 0x00, 0x00),
};
static const ColorARGB s_part1Colors[4] = {
    ColorARGB(0xFF, 0x08, 0x79, 0x32),
    ColorARGB(0xFF, 0x7E, 0x76, 0x05),
    ColorARGB(0xFF, 0x7E, 0x3B, 0x00),
    ColorARGB(0xFF, 0x7E, 0x03, 0x00),
};

/* The numbers that ApplyDamageLevel passes to m_particleCtrl for each damage level (name
 * inferred). */
static const s32 s_levelEmitterNums[4] = {0, 1, 2, 3};

/* The height of m_missionTarget above the character info and the distance beyond which it is not
 * drawn (names inferred from their uses). */
static const float s_missionTargetHeight = MetersToUnits(5.4f);
static const float s_missionTargetFarDistance = MetersToUnits(20.0f);

/* The damage level for the core's health (name inferred): 0 from three quarters of the full
 * health of 12 up, 3 below one quarter. */
static inline u32 GetDamageLevel(float health) {
    float ratio = health / 12.0f;

    if (ratio < 0.25f) {
        return 3;
    }
    if (ratio < 0.5f) {
        return 2;
    }
    if (ratio < 0.75f) {
        return 1;
    }
    return 0;
}

const char *PowerDeviceNaked::s_name = "PowerDeviceNaked";

void PowerDeviceNaked::Initialize() {
    RequestResource("POWERDEVICENAKED.BIN", REQUEST_BIN);
}

void PowerDeviceNaked::Finalize() {}

void PowerDeviceNaked::Create(SetAdapter *owner) {
    new PowerDeviceNaked(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

PowerDeviceNaked::PowerDeviceNaked(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_flashTimer(0.0f), m_state(STATE_INTACT), m_flags(0) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_POWER_DEVICE_NAKED, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_rotateOrder = ROTATE_ORDER_YXZ;

    if (owner->m_adapterState == 0) {
        m_owner->SetState(new PowerDeviceNakedSetState);
    }

    ReadOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "POWERDEVICENAKED.BIN");
    m_coreModel = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "POWERDEVICENAKED.BIN");
    m_model->CreateModel(m_params.model, 0);
    m_coreModel->CreateModel("Core", 0);
    m_model->EnableCollisionSetting("BaseColli", boost::weak_ptr<CharInfo>(m_charInfo));
    m_target = Target::Create(Target::Status::Weapon | Target::Status::LookAt);

    /* The original reads the flag here without a dynamic_cast (there is no __dynamic_cast call). */
    if (static_cast<PowerDeviceNakedSetState *>(owner->m_adapterState)->m_broken) {
        m_state = STATE_BROKEN;
    } else {
        m_state = STATE_INTACT;
    }

    EnterState(m_state);
}

PowerDeviceNaked::~PowerDeviceNaked() {
    m_sound.Stop();
}

void PowerDeviceNaked::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_INTACT:
        if (m_flags.Test(FLAG_BREAK)) {
            AudioManager::Instance()->Play(SE_Z3059_POWERCORE, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);

            EffectCrash3DRParams effect(m_charInfo, 0);

            effect.clump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
                RESOURCE_STAGE_GADGET, "CN0402POWERDIVICEBRK.DFF"));
            effect.groundY = m_charInfo->m_position.y;
            effect.speed = 1.5f;
            effect.bounce = 0;
            effect.playsEffects = 1;
            SetEffectCrash3D_R(&effect);

            CameraManager::Instance()->StartShake(4.0f, 1.0f, 20.0f, 0);
            m_state = STATE_BROKEN;
            EnterState(m_state);

            PowerDeviceNakedSetState *state =
                dynamic_cast<PowerDeviceNakedSetState *>(m_owner->m_adapterState);

            state->m_broken = true;
            m_owner->KeepState();
            SwitchManager::Instance()->SetStateAndKeep(m_comId, 1);

            {
                boost::shared_ptr<Mission::Mission> mission =
                    MissionManager::Instance()->GetMission(Mission::Type::Hero).lock();

                if (mission) {
                    mission->AddCount(1, Mission::Counter::Success);
                }
            }

            m_flags.Reset(FLAG_BREAK);
        }

        if (m_flags.Test(FLAG_BLINKING)) {
            m_flashTimer -= dt;

            if (m_flashTimer < 0.0f) {
                m_coreModel->Show();
                m_flags.Reset(FLAG_BLINKING);
            } else if (g_gameState.clock.stageFrameCount & 2) {
                m_coreModel->Hide();
            } else {
                m_coreModel->Show();
            }
        }

        if (m_flags.Test(FLAG_LEVEL_CHANGED)) {
            ApplyDamageLevel();
            m_flags.Reset(FLAG_LEVEL_CHANGED);
        }
        break;

    case STATE_BROKEN:
        break;
    }

    UpdateModelMatrix();
    m_model->Update(dt);
    m_coreModel->Update(dt);

    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }
}

void PowerDeviceNaked::ResetFromOwner(SetAdapter *owner) {
    PowerDeviceNakedParams previous = m_params;

    ReadOwner(owner);

    if (m_params.model != previous.model) {
        m_model->DeleteAllModels();
        m_model->CreateModel(m_params.model, 0);
    }

    UpdateModelMatrix();
    m_model->DrawDebug();
    m_coreModel->DrawDebug();
    m_model->UpdateMotion();
    m_coreModel->UpdateMotion();
}

void PowerDeviceNaked::EnterState(State state) {
    switch (state) {
    case STATE_INTACT: {
        m_coreModel->EnableMaterialSetting(0);
        m_coreModel->EnableMaterialSetting(1);
        m_coreModel->SetupMotion(0);
        m_coreModel->EnableMotionLoop(0);
        m_coreModel->EnableMotionYMove();
        m_coreModel->EnableCollisionSetting("CoreColli", boost::weak_ptr<CharInfo>(m_charInfo));

        {
            boost::shared_ptr<CharaColliAttack> attack =
                m_coreModel->CreateAttack("CoreColli").lock();

            if (attack) {
                attack->SetDamageCallback(
                    ATTACK_LEVEL_1,
                    AttackCallback(boost::bind(&PowerDeviceNaked::OnDamage, this, _1)));
            }
        }

        m_coreModel->RequestMotion(0);
        m_target->SetFlags(Target::Status::Enabled);
        m_missionTarget =
            GiMissionTarget::Create(Mission::Type::Hero, GiMissionTarget::ORIENTATION_UPRIGHT);
        m_missionTarget->SetFarDistance(s_missionTargetFarDistance);
        m_missionTarget->SetVisible(true);
        UpdateModelMatrix();
        m_sound = PlayLoopAt(SE_Z3057_POWERENERGY, &m_charInfo->m_position, this);
        m_particleCtrl = CreateGadgetParticleCtrl();

        {
            WeakGadgetParticleCtrl weakParticleCtrl;

            weakParticleCtrl.ptr = m_particleCtrl;
            m_coreModel->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }

        ApplyDamageLevel();
        break;
    }

    case STATE_BROKEN:
        m_coreModel->Hide();

        if (m_particleCtrl) {
            m_particleCtrl->Stop();
        }

        m_coreModel->DisableAllCollisionSettings();
        m_coreModel->ReleaseAllMotions();
        m_sound.Stop();
        m_target->ClearFlags(Target::Status::Enabled);
        m_missionTarget.reset();
        UpdateModelMatrix();
        break;
    }
}

void PowerDeviceNaked::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
}

void PowerDeviceNaked::UpdateModelMatrix() {
    if (m_model && m_coreModel) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
        m_coreModel->SetMatrix(&matrix);

        Vector3 targetPosition = m_charInfo->m_position;
        targetPosition.y += s_targetHeight;
        m_target->SetPosition(targetPosition);

        if (m_missionTarget) {
            Vector3 above(0.0f, s_missionTargetHeight, 0.0f);

            m_missionTarget->SetPosition(above + m_charInfo->m_position);
        }
    }
}

void PowerDeviceNaked::ApplyDamageLevel() {
    PowerDeviceNakedSetState *state =
        dynamic_cast<PowerDeviceNakedSetState *>(m_owner->m_adapterState);
    u32 level = GetDamageLevel(state->m_health);
    MaterialState *material = m_coreModel->GetMaterialState(0);

    if (material) {
        material->SetColor(s_part0Colors[level]);
    }

    material = m_coreModel->GetMaterialState(1);

    if (material) {
        material->SetColor(s_part1Colors[level]);
    }

    if (m_particleCtrl) {
        m_particleCtrl->Stop();
        m_particleCtrl->PlayRefExternal(s_levelEmitterNums[level]);
    }
}

void PowerDeviceNaked::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_INTACT && !m_flags.Test(FLAG_BREAK) && IsAttackedByPlayerOrNpc(param)) {
        boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock();

        if (attack && !(attack->m_kindFlags & ATTACK_KIND_JUMP)) {
            PowerDeviceNakedSetState *state =
                dynamic_cast<PowerDeviceNakedSetState *>(m_owner->m_adapterState);

            state->m_health -= param.m_damage;
            param.m_result = ATTACK_RESULT_DAMAGED;

            if (state->m_health < 0.0001f) {
                param.m_result = ATTACK_RESULT_DESTROYED;
                m_flags.Set(FLAG_BREAK);
                m_flags.Reset(FLAG_BLINKING);

                boost::shared_ptr<CharInfo> attacker = GetAttacker(param);

                if (attacker) {
                    AddScore(attacker, SCORE_CANYON_POWER_DEVICE);
                }
            } else {
                if (GetDamageLevel(state->m_health + param.m_damage) !=
                    GetDamageLevel(state->m_health)) {
                    m_flags.Set(FLAG_LEVEL_CHANGED);
                }

                m_flags.Set(FLAG_BLINKING);
                m_flashTimer = 0.5f;
            }

            return;
        }
    }

    param.m_result = ATTACK_RESULT_BLOCKED;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "MODEL 0:Out 1:In", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_powerDeviceNakedGadgetTypeInfo = {
    "POWER_DEVICE_NAKED",
    PowerDeviceNaked::Initialize,
    PowerDeviceNaked::Finalize,
    PowerDeviceNaked::Create,
    0,
    0,
    0x106C,
    1,
    0,
    10,
    s_paramInfo,
};
