/* ThreatObjHolder (class name from RTTI): a gadget that keeps one ThreatObj, a breakable model that
 * receives attacks through a callback in the attack object of one of its model's parts, and
 * re-creates it when its "MODEL_TYPE" parameter changes. File name inferred from the class. Method
 * names marked "(name inferred)" are not original. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first).
 *
 * The callback is a boost::function object built with boost::bind(&ThreatObj::OnDamage, this, _1);
 * its manager, invoker and copy functions come from the boost headers. */
#include <dolphin/types.h>
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Math/MinMax.h"
#include "Game/GameState/GameState.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Math/NearZero.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Math/Random.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::CharaColliAttack;

class ThreatObjHolder;

/* One model that a ThreatObj can use (name inferred). The motions are numbers in the model's motion
 * pack. The file is the break model file (from its name) whose clump SetEffectCrash3D_R breaks into
 * pieces when the object breaks. */
struct ThreatObjModel {
    /* 0x0 */ int appearMotion; /* the first motion, played when the object appears */
    /* 0x4 */ int nextMotion;   /* follows when that one has ended; -1 to pause it there */
    /* 0x8 */ const char *breakFile;
};
CHECK_SIZEOF(ThreatObjModel, 0xC);

/* The models of one stage setting (name inferred). */
struct ThreatObjModelTable {
    /* 0x0 */ u32 count;
    /* 0x4 */ const ThreatObjModel *models;
};
CHECK_SIZEOF(ThreatObjModelTable, 0x8);

/* The two words that the gadget parameters "MODEL_TYPE" and "RANGE_RADIUS m" fill, in this
 * order. */
struct ThreatObjParams {
    /* 0x0 */ u32 modelType;
    /* 0x4 */ float radius;
};
CHECK_SIZEOF(ThreatObjParams, 0x8);

/* ThreatObj (class name from the RTTI name strings of its boost::bind callback): the breakable
 * model. It waits hidden, becomes active when the character that PlayerManager::GetPlayer returns
 * comes within the holder's radius, and is finished once an attack has broken it. */
class ThreatObj {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_WAITING = 0, /* hidden, until the character is in range */
        STATE_ACTIVE = 1,
        STATE_BROKEN = 2 /* the holder releases the object at its next update */
    };

    /* The numbers of the sounds in THREATOBJ.BIN, with their names in that file. */
    enum Sound { SOUND_APPEAR = 0, SOUND_BREAK = 1, SOUND_INTERVAL = 2 };

    ThreatObj(ThreatObjHolder *holder, SetAdapter *owner);
    ~ThreatObj();

    /* Advances the object by dt (name inferred). */
    void Update(float dt);
    /* Re-reads the owner's position and rotation and shows the range (name inferred). */
    void ResetFromOwner(SetAdapter *owner);
    /* Copies the owner's position and rotation into the character info (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info's position and rotation (name inferred). */
    void UpdateModelMatrix();
    /* True when the character is closer than the holder's radius (name inferred). */
    bool IsCharacterInRange();
    /* The attack object's callback: an attack lowers the health; when the health falls
     * below zero or reaches (nearly) zero, the object breaks. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x00 */ ThreatObjHolder *m_holder;
    /* 0x04 */ const ThreatObjModel *m_modelEntry;
    /* 0x08 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x10 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x18 */ State m_state;
    /* 0x1C */ float m_health;
    /* 0x20 */ int m_intervalSoundId; /* the id of SOUND_INTERVAL, or -1 without one */
    /* 0x24 */ float m_intervalTimer; /* the seconds left until it plays again */
};
CHECK_SIZEOF(ThreatObj, 0x28);

class ThreatObjHolder : public Gadget {
  public:
    ThreatObjHolder(Task *parent, SetAdapter *owner);
    virtual ~ThreatObjHolder();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the holder under the Gadget root and its first ThreatObj (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests THREATOBJ.BIN and chooses the stage's model table (name inferred). */
    static void Initialize();
    /* Clears the pointer to the model table (name inferred). */
    static void Finalize();

    /* Reads the parameters from the owner (name inferred). */
    void ReadParams(SetAdapter *owner);
    /* Replaces the ThreatObj with a new one (name inferred). */
    void CreateThreatObj(SetAdapter *owner);
    /* The parameters (name inferred; so are the pointer return and the definition in the class).
     * Matching workaround: an inferred inline accessor of the same form as ChaoHolder's (see
     * ChaoHolder.cpp), used wherever the ThreatObj reads the parameters. Through it, the holder
     * and model-table loads in ThreatObj's constructor (USA (GUPE8P) 0x8013FF84) use r7 and r6
     * as the original's do; with the member read directly they use r6 and r7 the other way
     * round. Revisit when the original accessor is found. */
    const ThreatObjParams *GetParams() {
        return &m_params;
    }

    static const char *s_name;
    /* The setting in use, chosen when the gadget type loads (name inferred). */
    static const ThreatObjModelTable *s_modelTable;

    /* 0x30 */ boost::shared_ptr<ThreatObj> m_threatObj;
    /* 0x38 */ ThreatObjParams m_params;
};
CHECK_SIZEOF(ThreatObjHolder, 0x40);

/* The numbers of models of the two stage settings. */
static const unsigned kModelCountA = 1;
static const unsigned kModelCountB = 2;

/* The highest model count of the two settings; the "MODEL_TYPE" parameter's limit is one less. */
static const unsigned s_maxModelCount = Max(kModelCountA, kModelCountB);

/* The models of the two stage settings, and the table that lists them. */
static const ThreatObjModel s_modelsA[kModelCountA] = {
    {1, 2, "PR0300HORRORTHREAT_BRK.DFF"}, /* pr0300horrorthreat_drop, then _wait */
};

static const ThreatObjModel s_modelsB[kModelCountB] = {
    {1, -1, "PR0302CIRCUSTHREAT01BRK.DFF"}, /* pr0302circusthreat01_anim */
    {2, 1, "PR0302CIRCUSTHREAT02PBRK.DFF"}, /* pr0302circusthreat02_pop, then _move */
};

static const ThreatObjModelTable s_modelTables[] = {
    {kModelCountA, s_modelsA},
    {kModelCountB, s_modelsB},
};

ThreatObj::ThreatObj(ThreatObjHolder *holder, SetAdapter *owner) : m_holder(holder) {
    m_state = STATE_WAITING;
    m_health = 2.0f;
    m_intervalSoundId = -1;
    m_modelEntry = &ThreatObjHolder::s_modelTable->models[m_holder->GetParams()->modelType];
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_THREAT_OBJ_HOLDER, CharInfo::CATEGORY_GADGET);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "THREATOBJ.BIN");
    m_model->CreateModel(m_holder->GetParams()->modelType, 0);
    m_model->Hide();

    GadgetBuilder::SoundInfo *soundInfo = GadgetBuilder::FindSoundInfo(
        static_cast<GadgetBuilder::GadgetData *>(
            ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "THREATOBJ.BIN")),
        SOUND_INTERVAL);

    if (soundInfo) {
        m_intervalSoundId = soundInfo->soundId;
        m_intervalTimer = RandomRange(2.5f, 3.0f);
    }

    CopyFromOwner(owner);
    UpdateModelMatrix();
}

ThreatObj::~ThreatObj() {}

void ThreatObj::Update(float dt) {
    switch (m_state) {
    case STATE_WAITING:
        if (IsCharacterInRange()) {
            m_model->Show();
            m_model->SetupMotion(m_holder->GetParams()->modelType);
            m_model->EnableMotionYMove();
            m_model->RequestMotion(m_holder->GetParams()->modelType, m_modelEntry->appearMotion);
            m_model->EnableCollisionSetting(m_holder->GetParams()->modelType, m_charInfo);

            {
                boost::shared_ptr<CharaColliAttack> attack =
                    m_model->CreateAttack(m_holder->GetParams()->modelType).lock();

                if (attack) {
                    attack->m_attackEnabled = false;
                    attack->m_damageEnabled = true;
                    attack->m_damageCallback =
                        AttackCallback(boost::bind(&ThreatObj::OnDamage, this, _1));
                }
            }

            m_state = STATE_ACTIVE;

            GadgetBuilder::SoundInfo *soundInfo = GadgetBuilder::FindSoundInfo(
                static_cast<GadgetBuilder::GadgetData *>(
                    ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "THREATOBJ.BIN")),
                SOUND_APPEAR);

            if (soundInfo) {
                AudioManager::Instance()->Play(soundInfo->soundId, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
        }
        break;

    case STATE_ACTIVE: {
        boost::shared_ptr<_stMtnPlayWork> motion =
            m_model->GetMotionPlayWork(m_holder->GetParams()->modelType).lock();

        if (motion) {
            if (stMtnControlWorkFlag(motion.get(), 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                if (m_modelEntry->nextMotion != -1) {
                    m_model->RequestMotion(m_holder->GetParams()->modelType,
                                           m_modelEntry->nextMotion);
                } else {
                    m_model->PauseMotion(m_holder->GetParams()->modelType);
                }
            }
        }

        if (m_intervalSoundId != -1) {
            m_intervalTimer -= dt;

            if (m_intervalTimer < 0.0f) {
                AudioManager::Instance()->Play(m_intervalSoundId, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                m_intervalTimer = RandomRange(2.5f, 3.0f);
            }
        }
        break;
    }
    }

    UpdateModelMatrix();
    m_model->Update(dt);
}

void ThreatObj::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
    m_model->UpdateMotion();
    DrawDebugSphere(m_charInfo->m_position, m_holder->GetParams()->radius, g_defaultDebugColor);
}

void ThreatObj::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
}

void ThreatObj::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    m_model->SetMatrix(&matrix);
}

bool ThreatObj::IsCharacterInRange() {
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

    if (character) {
        Vector3 distance = character->m_position - m_charInfo->m_position;

        if (distance.Length() < m_holder->GetParams()->radius) {
            return true;
        }
    }

    return false;
}

void ThreatObj::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    if (m_state == STATE_ACTIVE) {
        m_health -= param.m_damage;

        if (m_health < 0.0f || IsZero(m_health)) {
            EffectCrash3DRParams effect(m_charInfo, 0);

            effect.clump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
                RESOURCE_STAGE_GADGET, m_modelEntry->breakFile));
            effect.groundY = m_charInfo->m_position.y;
            effect.speed = 1.0f;
            effect.bounce = 1;
            effect.playsEffects = 1;
            SetEffectCrash3D_R(&effect);

            {
                boost::shared_ptr<CharInfo> attacker = GetAttacker(param);

                if (attacker) {
                    AddScore(attacker, SCORE_STAGE_BREAK_OBJ);
                }
            }

            param.m_result = ATTACK_RESULT_DESTROYED;

            GadgetBuilder::SoundInfo *soundInfo = GadgetBuilder::FindSoundInfo(
                static_cast<GadgetBuilder::GadgetData *>(
                    ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "THREATOBJ.BIN")),
                SOUND_BREAK);

            if (soundInfo) {
                AudioManager::Instance()->Play(soundInfo->soundId, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }

            m_state = STATE_BROKEN;
        } else {
            param.m_result = ATTACK_RESULT_DAMAGED;
        }
    } else {
        param.m_result = ATTACK_RESULT_IGNORED;
    }
}

const char *ThreatObjHolder::s_name = "ThreatObjHolder";
const ThreatObjModelTable *ThreatObjHolder::s_modelTable;

ThreatObjHolder::ThreatObjHolder(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    ReadParams(owner);
}

ThreatObjHolder::~ThreatObjHolder() {}

void ThreatObjHolder::Initialize() {
    RequestResource("THREATOBJ.BIN", REQUEST_BIN);
    ThreatObjHolder::s_modelTable =
        &s_modelTables[g_gameState.currentStage.stage != Stage::HorrorCastle ? 1 : 0];
}

void ThreatObjHolder::Finalize() {
    ThreatObjHolder::s_modelTable = 0;
}

void ThreatObjHolder::Create(SetAdapter *owner) {
    ThreatObjHolder *holder =
        new ThreatObjHolder(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);

    holder->CreateThreatObj(owner);
}

void ThreatObjHolder::UpdateBody(float dt) {
    if (m_threatObj) {
        if (m_threatObj->m_state == ThreatObj::STATE_BROKEN) {
            m_threatObj.reset();
            m_owner->Deactivate();
            Finish();
        } else {
            m_threatObj->Update(dt);
        }
    }
}

void ThreatObjHolder::ResetFromOwner(SetAdapter *owner) {
    ThreatObjParams previous = m_params;

    ReadParams(owner);

    if (previous.modelType != m_params.modelType) {
        CreateThreatObj(owner);
    }

    m_threatObj->ResetFromOwner(owner);
}

void ThreatObjHolder::ReadParams(SetAdapter *owner) {
    owner->GetParams(&m_params, sizeof(m_params));

    if (s_modelTable && m_params.modelType >= s_modelTable->count) {
        m_params.modelType = s_modelTable->count - 1;
        owner->SetParams(&m_params, sizeof(m_params));
    }

    m_params.radius = MetersToUnits(m_params.radius);
}

void ThreatObjHolder::CreateThreatObj(SetAdapter *owner) {
    m_threatObj = boost::shared_ptr<ThreatObj>(new ThreatObj(this, owner));
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "MODEL_TYPE", 0, 0, s_maxModelCount - 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "RANGE_RADIUS m", 0, 0, 0, 5.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_threatObjHolderGadgetTypeInfo = {
    "ThreatObj",
    ThreatObjHolder::Initialize,
    ThreatObjHolder::Finalize,
    ThreatObjHolder::Create,
    0,
    0,
    0xBBC,
    1,
    0,
    10,
    s_paramInfo,
};
