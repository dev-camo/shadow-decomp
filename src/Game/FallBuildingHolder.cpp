/* FallBuildingHolder (class name from RTTI): the gadget of a building that falls down in the stage
 * (behaviour inferred). It holds a FallBuilding (named after the
 * boost::checked_deleter<FallBuilding> RTTI string and the FALLBUILDING.BIN model file) that shows
 * the model, gives its parts attack objects with a bound callback and starts the fall once the
 * switch of its com id is on (SwitchManager) or once an attack object accepts a hit (behaviour
 * inferred). Its FallBuildingData (class name from RTTI, derived from SetAdapterState) is
 * remembered by the owner and tells whether the building has fallen already. File name inferred
 * from the class. Method names marked "(name inferred)" are not original. Definitions are ordered
 * so that deferred inlining emits the functions at their original addresses. */
/* TNumEdit.h comes before CharaColliBaseCharInfo.h, in the order their names appear in the unit's
 * .rodata (alphabetical order would reverse them). */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharInfo.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetCollision.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetModelInfo.h"
#include "Game/MotionControl.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/SetAdapterState.h"
#include "Game/CharaColliAttack.h"
#include "Game/BitSet.h"
#include "Game/SetAdapter.h"
#include "Game/GameState.h"
#include "Game/CameraManager.h"
#include "Game/SwitchManager.h"
#include "Game/StageStatus.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/GadgetParticleCtrl.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

class FallBuilding;
class FallBuildingHolder;

/* The gadget parameter in the order of the descriptor's table below. */
struct FallBuildingParams {
    /* 0x0 */ s32 type; /* 0 ANT15, 1 ANT30 or 2 BLDG */
};
CHECK_SIZEOF(FallBuildingParams, 0x4);

/* One entry of the table that the building picks by the holder's type (names inferred from the
 * calls that use the values and from the names in FALLBUILDING.BIN). -1 marks what the type does
 * not have. */
struct FallBuildingConfig {
    /* 0x00 */ s32 model;           /* the number of "Ant15Normal", "Ant30Normal" or "BldgNormal" */
    /* 0x04 */ s32 fellModel;       /* the number of "Ant15Fell" or "Ant30Fell" */
    /* 0x08 */ s32 motion;          /* the number of the fall's motion */
    /* 0x0C */ s32 collision;       /* moves with the motion */
    /* 0x10 */ s32 secondCollision; /* moves with the motion */
    /* 0x14 */ s32 baseCollision;   /* the number of "AntBaseColli", which stays where it is */
    /* 0x18 */ u8 givesDarkScore;   /* an accepted hit adds to the dark gauge and score */
    /* 0x19 */ u8 playsEffects;     /* the fall plays the model's particle effects */
    /* 0x1C */ s32 fallSound;       /* played when the fall starts */
    /* 0x20 */ s32 endSound;        /* played at the motion's end while FLAG_FELL_BEFORE is set */
    /* 0x24 */ float shakeDuration; /* of the camera shake that starts with the fall */
    /* 0x28 */ float shakeAmplitude;
    /* 0x2C */ float shakeFrequency;
    /* 0x30 */ s32 effectPart; /* the model entry whose name is the effect file */
};
CHECK_SIZEOF(FallBuildingConfig, 0x34);

static const FallBuildingConfig s_configs[3] = {
    {0, 3, 0, 0, 1, 5, 1, 0, SE_Z1055_BRKCRANE, -1, 0.3f, 1.24f, 10.0f, 1000},
    {1, 4, 1, 2, 3, 5, 1, 0, SE_Z1055_BRKCRANE, -1, 0.3f, 1.24f, 10.0f, 1000},
    {2, -1, 2, 4, -1, -1, 0, 1, SE_Z1047_BLDGDOWN1, SE_Z1048_BLDGDOWN2, 5.0f, 1.0f, 10.0f, -1},
};

/* The state that the owner remembers between the creations of a FallBuilding (class name from
 * RTTI, derived from SetAdapterState): whether the building has fallen already (behaviour
 * inferred). */
class FallBuildingData : public SetAdapterState {
  public:
    FallBuildingData() {}

    virtual ~FallBuildingData() {}

    /* 0x04 */ s32 m_fallen;
};
CHECK_SIZEOF(FallBuildingData, 0x8);

class FallBuilding {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_STANDING = 0,
        STATE_FELL_BEFORE = 1, /* created after its fall: waits until the motion can show the end */
        STATE_FALLING = 2,
        STATE_FALLEN = 3
    };

    /* Flag bits (names inferred). */
    enum Flag {
        FLAG_FALL = 0, /* the fall starts at the next update */
        /* Set by the first update that finds the motion in STATE_FELL_BEFORE. */
        FLAG_FELL_BEFORE = 1
    };

    FallBuilding(FallBuildingHolder *holder, SetAdapter *owner);
    ~FallBuilding();

    /* Re-reads the owner's position, rotation and com id and places the model (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position, turned about the y axis by its rotation
     * (name inferred). */
    void UpdateModelMatrix();
    /* Runs the state machine for one frame (name inferred). */
    void Update(float dt);
    /* The attack objects' callback (behaviour inferred): an accepted hit starts the fall. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x00 */ FallBuildingHolder *m_holder;
    /* 0x04 */ const FallBuildingConfig *m_config; /* the entry for the holder's type */
    /* 0x08 */ FallBuildingData *m_data;
    /* 0x0C */ State m_state;
    /* 0x10 */ BitSet32 m_flags; /* Flag bits */
    /* 0x14 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x1C */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x24 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x2C */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF(FallBuilding, 0x30);

class FallBuildingHolder : public Gadget {
  public:
    FallBuildingHolder(Task *parent, SetAdapter *owner);
    virtual ~FallBuildingHolder();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root and its building (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests FALLBUILDING.BIN and sets the highest type that the stage allows: 1 in Stage::City2,
     * 2 in Stage::City1, otherwise 0 (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Builds the building (name inferred). */
    void CreateBuilding(SetAdapter *owner);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<FallBuilding> m_building;
    /* 0x38 */ FallBuildingParams m_params;
    /* 0x3C */ u32 field_0x3C; /* not accessed here; the object is 0x40 bytes */
};
CHECK_SIZEOF(FallBuildingHolder, 0x40);

/* The highest type that the load hook allows (name inferred). */
static s32 s_maxType;

FallBuilding::FallBuilding(FallBuildingHolder *holder, SetAdapter *owner)
    : m_holder(holder), m_config(&s_configs[m_holder->m_params.type]) {
    m_flags.Clear();

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_FALL_BUILDING_HOLDER, CharInfo::CATEGORY_GADGET);
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);

    if (owner->m_adapterState == 0) {
        m_data = new FallBuildingData;
        m_data->m_fallen = 0;
        owner->SetState(m_data);
    } else {
        m_data = dynamic_cast<FallBuildingData *>(owner->m_adapterState);
    }

    if (m_data->m_fallen == 0) {
        m_state = STATE_STANDING;
    } else {
        m_state = STATE_FELL_BEFORE;
    }

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "FALLBUILDING.BIN");

    if (m_data->m_fallen == 0) {
        m_model->CreateModel(m_config->model, 0);

        m_model->EnableCollisionSetting(m_config->collision, boost::weak_ptr<CharInfo>(m_charInfo));
        {
            boost::shared_ptr<CharaColliAttack> attack =
                m_model->CreateAttack(m_config->collision).lock();

            if (attack.get() != 0) {
                attack->SetDamageCallback(
                    ATTACK_LEVEL_1, AttackCallback(boost::bind(&FallBuilding::OnDamage, this, _1)));
            }
        }

        if (m_config->secondCollision != -1) {
            m_model->EnableCollisionSetting(m_config->secondCollision,
                                            boost::weak_ptr<CharInfo>(m_charInfo));

            boost::shared_ptr<CharaColliAttack> attack =
                m_model->CreateAttack(m_config->secondCollision).lock();

            if (attack.get() != 0) {
                attack->SetDamageCallback(
                    ATTACK_LEVEL_1, AttackCallback(boost::bind(&FallBuilding::OnDamage, this, _1)));
            }
        }

        if (m_config->baseCollision != -1) {
            m_model->EnableCollisionSetting(m_config->baseCollision,
                                            boost::weak_ptr<CharInfo>(m_charInfo));

            boost::shared_ptr<CharaColliAttack> attack =
                m_model->CreateAttack(m_config->baseCollision).lock();

            if (attack.get() != 0) {
                attack->SetDamageCallback(
                    ATTACK_LEVEL_1, AttackCallback(boost::bind(&FallBuilding::OnDamage, this, _1)));
            }
        }
    } else {
        if (m_config->fellModel != -1) {
            m_model->CreateModel(m_config->fellModel, 0);
        } else {
            m_model->CreateModel(m_config->model, 0);
        }
        m_model->SetupMotion(m_config->motion);
        m_model->RequestMotion(m_config->motion);
        m_model->Hide();
    }

    UpdateModelMatrix();
}

FallBuilding::~FallBuilding() {}

void FallBuilding::Update(float dt) {
    switch (m_state) {
    case STATE_STANDING:
        if (!m_flags.Test(FLAG_FALL)) {
            if (SwitchManager::Instance()->GetState(m_comId) == 1) {
                m_flags.Set(FLAG_FALL);
            }
        }

        if (m_flags.Test(FLAG_FALL)) {
            if (m_config->baseCollision != -1) {
                boost::shared_ptr<CharaColliAttack> attack =
                    m_model->CreateAttack(m_config->baseCollision).lock();

                if (attack.get() != 0) {
                    attack->m_damageEnabled = false;
                }
            }

            m_model->DisableCollisionSetting(m_config->collision);
            if (m_config->secondCollision != -1) {
                m_model->DisableCollisionSetting(m_config->secondCollision);
            }

            if (m_config->fellModel != -1) {
                m_model->DeleteAllModels();
                m_model->CreateModel(m_config->fellModel, 0);
            }
            m_model->SetupMotion(m_config->motion);

            m_model->EnableCollisionSetting(
                m_config->collision, boost::weak_ptr<CharInfo>(m_charInfo), m_config->motion);
            if (m_config->secondCollision != -1) {
                m_model->EnableCollisionSetting(m_config->secondCollision,
                                                boost::weak_ptr<CharInfo>(m_charInfo),
                                                m_config->motion);
            }
            m_model->RequestMotion(m_config->motion);
            UpdateModelMatrix();

            if (m_config->effectPart != -1) {
                EffectCrash3DRParams effect(m_charInfo, 0);

                effect.clump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
                    RESOURCE_STAGE_GADGET, m_model->GetPartInfo(m_config->effectPart)->clumpFile));
                effect.groundY = m_charInfo->m_position.y;
                effect.speed = 1.0f;
                effect.bounce = 0;
                effect.playsEffects = 1;
                SetEffectCrash3D_R(&effect);
            }

            if (m_config->playsEffects) {
                m_particleCtrl = CreateGadgetParticleCtrl();

                WeakGadgetParticleCtrl weakParticleCtrl;
                weakParticleCtrl.ptr = m_particleCtrl;
                m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
                m_particleCtrl->Play(-1);
            }

            if (m_config->fallSound != -1) {
                AudioManager::Instance()->Play(m_config->fallSound, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
            CameraManager::Instance()->StartShake(m_config->shakeDuration, m_config->shakeAmplitude,
                                                  m_config->shakeFrequency, 0);

            m_state = STATE_FALLING;
            m_data->m_fallen = 1;
            m_flags.Reset(FLAG_FALL);
        }
        break;

    case STATE_FELL_BEFORE: {
        boost::shared_ptr<_stMtnPlayWork> motion =
            m_model->GetMotionPlayWork(m_config->motion).lock();

        if (motion.get() != 0) {
            if (m_flags.Test(FLAG_FELL_BEFORE)) {
                MotionRange range;

                stMtnGetRange(motion.get(), 0, &range);
                stMtnRequestCurrentFrame(motion.get(), 0, range.endFrame);
                m_model->Show();

                m_model->EnableCollisionSetting(
                    m_config->collision, boost::weak_ptr<CharInfo>(m_charInfo), m_config->motion);
                if (m_config->secondCollision != -1) {
                    m_model->EnableCollisionSetting(m_config->secondCollision,
                                                    boost::weak_ptr<CharInfo>(m_charInfo),
                                                    m_config->motion);
                }
                if (m_config->baseCollision != -1) {
                    m_model->EnableCollisionSetting(m_config->baseCollision,
                                                    boost::weak_ptr<CharInfo>(m_charInfo));
                }
                m_state = STATE_FALLING;
            } else {
                m_flags.Set(FLAG_FELL_BEFORE);
            }
        }
        break;
    }

    case STATE_FALLING: {
        boost::shared_ptr<_stMtnPlayWork> motion =
            m_model->GetMotionPlayWork(m_config->motion).lock();

        if (motion.get() != 0) {
            if (stMtnControlWorkFlag(motion.get(), 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                m_model->PauseMotion(m_config->motion);
                if (m_flags.Test(FLAG_FELL_BEFORE) && m_config->endSound != -1) {
                    AudioManager::Instance()->Play(m_config->endSound, &m_charInfo->m_position, 0,
                                                   SE_OPTION_POSITION);
                }
                m_state = STATE_FALLEN;
            }
        }
        break;
    }

    case STATE_FALLEN:
        break;
    }

    m_model->Update(dt);
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }
}

void FallBuilding::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    UpdateModelMatrix();
    m_model->UpdateMotion();
}

void FallBuilding::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    m_model->SetMatrix(&matrix);
}

void FallBuilding::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    if (m_state == STATE_STANDING && !m_flags.Test(FLAG_FALL) && IsAttackedByPlayerOrNpc(param)) {
        boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock();

        if (attack.get() != 0 && (attack->m_kindFlags & ATTACK_KIND_CHAOS_BLAST) != 0) {
            param.m_result = ATTACK_RESULT_DAMAGED;

            if (m_config->givesDarkScore) {
                StageStatus *stageStatus = StageStatus::Instance();

                stageStatus->m_gauges.Add(HeroDarkGauges::DARK, 900);

                PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(0);

                if (playerStatus != 0) {
                    playerStatus->m_scores.Add(ScoreCounters::DARK, 200);
                }
            }

            m_flags.Set(FLAG_FALL);
            return;
        }
    }

    param.m_result = ATTACK_RESULT_BLOCKED;
}

const char *FallBuildingHolder::s_name = "FallBuildingHolder";

FallBuildingHolder::FallBuildingHolder(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));
}

FallBuildingHolder::~FallBuildingHolder() {}

void FallBuildingHolder::Initialize() {
    if (g_gameState.currentStage.stage == Stage::City2) {
        s_maxType = 1;
    } else if (g_gameState.currentStage.stage == Stage::City1) {
        s_maxType = 2;
    } else {
        s_maxType = 0;
    }
    RequestResource("FALLBUILDING.BIN", REQUEST_BIN);
}

void FallBuildingHolder::Finalize() {}

void FallBuildingHolder::Create(SetAdapter *owner) {
    FallBuildingHolder *holder =
        new FallBuildingHolder(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);

    holder->CreateBuilding(owner);
}

void FallBuildingHolder::UpdateBody(float dt) {
    if (m_building.get() != 0) {
        m_building->Update(dt);
    }
}

void FallBuildingHolder::ResetFromOwner(SetAdapter *owner) {
    FallBuildingParams previous = m_params;

    owner->GetParams(&m_params, sizeof(m_params));
    if (m_params.type > s_maxType) {
        m_params.type = s_maxType;
        owner->SetParams(&m_params, sizeof(m_params));
    }
    if (previous.type != m_params.type) {
        CreateBuilding(owner);
    }
    if (m_building.get() != 0) {
        m_building->ReadOwner(owner);
    }
}

void FallBuildingHolder::CreateBuilding(SetAdapter *owner) {
    m_building = boost::shared_ptr<FallBuilding>(new FallBuilding(this, owner));
}

static GadgetParamInfo lbl_80524188[] = {
    {PARAM_SINT32, "0:ANT15 1:ANT30 2:BLDG", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_fallBuildingHolderGadgetTypeInfo = {
    "FallBuilding",
    FallBuildingHolder::Initialize,
    FallBuildingHolder::Finalize,
    FallBuildingHolder::Create,
    0,
    0,
    0x3E9,
    1,
    0,
    10,
    lbl_80524188,
};
