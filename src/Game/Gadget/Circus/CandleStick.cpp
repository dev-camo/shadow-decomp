/* CandleStick (class name from RTTI): a gadget of a candle stick (model file CANDLESTICK.BIN, with
 * the breaking model PR0300CANDLESTICK_BRK.DFF) that is lit by an attack and breaks when its health
 * is used up (behaviour inferred). Candle sticks that share a com id are counted by a switch
 * counter, which turns the switch of the id on (SwitchManager) when the number given by the
 * parameter SAME_COMID_SWITCH_NUM has been lit. CandleStickSetState (class name from RTTI, derived
 * from SetAdapterState) is the state that the owner remembers between creations. File name inferred
 * from the class. Method names marked "(name inferred)" are not original. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetStageData.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Set/SetAdapterState.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/System/BitSet.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Gadget/GadgetMultiTrigerManager.h"
#include "Game/Math/NearZero.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Stage/StageEffectId.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::CharaColliAttack;

class CandleStick;

/* The model file that the broken candle stick shows its break effect from. */
static const char *s_breakFile = "PR0300CANDLESTICK_BRK.DFF";

/* The two startup vectors: the offset of the effect above the candle stick, and the second argument
 * of PlayStageEffect (names inferred from their uses). Each is copied from a temporary, as the
 * original's startup function does. */
static const Vector3 s_effectOffset = Vector3(0.0f, 15.0f, 0.0f);
static const Vector3 s_effectArgument = Vector3(0.0f, 1.0f, 0.0f);

/* The state that the owner remembers between the creations of a candle stick (class name from RTTI,
 * derived from SetAdapterState; behaviour inferred). */
class CandleStickSetState : public SetAdapterState {
  public:
    /* The bits of m_flags (names inferred): the candle stick has broken, and it was lit. */
    enum Flag { FLAG_BROKEN = 0, FLAG_LIT = 1 };

    CandleStickSetState();
    virtual ~CandleStickSetState() {}

    /* Restores the full health and clears the flags (name inferred). */
    void Reset() {
        m_health = 2.0f;
        m_flags.Clear();
    }

    /* 0x04 */ float m_health; /* the health left */
    /* 0x08 */ BitSet32 m_flags;
};
CHECK_SIZEOF(CandleStickSetState, 0xC);

/* The PS2 release (SLUS-21261) expands SetAdapterState's constructor and Reset here (0x43CF10), as
 * it does in an ordinary function. */
CandleStickSetState::CandleStickSetState() {
    Reset();
}

/* The gadget parameters in the order of the descriptor's table below. */
struct CandleStickParams {
    /* 0x0 */ s32 switchNum; /* SAME_COMID_SWITCH_NUM */
};
CHECK_SIZEOF(CandleStickParams, 0x4);

class CandleStick : public Gadget {
  public:
    /* The bits of m_flags: OnDamage sets them and the next UpdateBody carries them out (names
     * inferred). */
    enum Flag { FLAG_REQUEST_BREAK = 0, FLAG_REQUEST_LIGHT = 1 };

    /* The numbers of the models and collisions of CANDLESTICK.BIN, with their names in that file:
     * "CandleStick" and "CandleStickLeft" (what is left of a broken one), "CandleStickOffColli" and
     * "CandleStickOnColli" (added once it is lit). */
    enum Model { MODEL_STICK = 0, MODEL_LEFT = 1 };
    enum Collision { COLLISION_OFF = 0, COLLISION_ON = 1 };

    CandleStick(Task *parent, SetAdapter *owner);
    virtual ~CandleStick();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests CANDLESTICK.BIN and sets up the GadgetMultiTrigerManager (name inferred). */
    static void Initialize();
    /* Releases what the load hook set up (name inferred). */
    static void Finalize();

    /* Reads the parameter, the com id, the position and the rotation from the owner (name
     * inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Puts the model and the effect where the character info is (name inferred). */
    void UpdateModelMatrix();
    /* Shows the model and the effect that the remembered state calls for, hooks the character info
     * and the damage callback to the model and registers the com id with the switch counter (name
     * inferred). */
    void ApplyState();
    /* The damage callback (behaviour inferred). Unless the candle stick has broken, a hit takes the
     * attack's damage from the health and, once that is used up, sets FLAG_REQUEST_BREAK. Unless it
     * was lit, an attack of a player or NPC with ATTACK_KIND_FIRE sets FLAG_REQUEST_LIGHT. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x48 */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
    /* 0x4C */ BitSet32 m_flags;
    /* 0x50 */ CandleStickSetState *m_data;
    /* 0x54 */ CandleStickParams m_params;
    /* 0x58 */ AudioLoopHandle m_sound;
};
CHECK_SIZEOF_GC(CandleStick, 0x78);
CHECK_SIZEOF_PS2(CandleStick, 0x90);

const char *CandleStick::s_name = "CandleStick";

CandleStick::CandleStick(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_flags.Clear();

    if (owner->m_adapterState == 0) {
        owner->SetState(new CandleStickSetState);
    }

    m_data = dynamic_cast<CandleStickSetState *>(owner->m_adapterState);
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_CANDLE_STICK, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "CANDLESTICK.BIN");
    ApplyState();
    UpdateModelMatrix();
}

/* Stops the effect in the same way as ResetFromOwner. */
CandleStick::~CandleStick() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        if (effect) {
            effect->Deactivate();
        }

        m_effect.reset();
    }

    m_sound.Stop();
}

void CandleStick::Initialize() {
    RequestResource("CANDLESTICK.BIN", REQUEST_BIN);
    GadgetMultiTrigerManagerSingleton::Instance()->Initialize();
}

void CandleStick::Finalize() {
    GadgetMultiTrigerManagerSingleton::Instance()->Finalize();
}

void CandleStick::Create(SetAdapter *owner) {
    new CandleStick(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void CandleStick::UpdateBody(float dt) {
    if (m_flags.Test(FLAG_REQUEST_BREAK)) {
        m_model->DeleteAllModels();
        m_model->CreateModel(MODEL_LEFT, 0);
        UpdateModelMatrix();

        {
            EffectCrash3DRParams breakEffect(m_charInfo, 0);

            breakEffect.clump = static_cast<RpClump *>(
                ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, s_breakFile));
            breakEffect.groundY = m_charInfo->m_position.y;
            breakEffect.speed = 1.0f;
            breakEffect.bounce = 0;
            breakEffect.playsEffects = 1;
            SetEffectCrash3D_R(&breakEffect);
        }

        m_data->m_flags.Set(CandleStickSetState::FLAG_BROKEN);
        m_flags.Reset(FLAG_REQUEST_BREAK);
    }

    if (m_flags.Test(FLAG_REQUEST_LIGHT)) {
        m_model->EnableCollisionSetting(COLLISION_ON, m_charInfo);

        m_effect = PlayStageEffect(m_charInfo->m_position + s_effectOffset, s_effectArgument,
                                   STAGE_EFFECT_BLUE_FIRE_MIDIUM);
        AudioManager::Instance()->Play(SE_Z4049_IGNITE, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        m_sound = PlayLoopAt(SE_Z4048_TORCHFIRE, &m_charInfo->m_position, this);
        GadgetMultiTrigerManagerSingleton::Instance()->AddCount(m_comId, 1);
        m_data->m_flags.Set(CandleStickSetState::FLAG_LIT);
        m_flags.Reset(FLAG_REQUEST_LIGHT);
    }

    m_model->Update(dt);
}

void CandleStick::ResetFromOwner(SetAdapter *owner) {
    CandleStickParams previous = m_params;
    u8 previousComId = m_comId;

    ReadOwner(owner);

    if (m_params.switchNum != previous.switchNum || m_comId != previousComId) {
        m_data->Reset();
        m_model->DeleteAllModels();
        m_model->DisableAllCollisionSettings();
        m_sound.Stop();

        if (!m_effect.expired()) {
            boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

            if (effect) {
                effect->Deactivate();
            }

            m_effect.reset();
        }

        ApplyState();
    }

    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
}

void CandleStick::ReadOwner(SetAdapter *owner) {
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
}

void CandleStick::ApplyState() {
    if (m_data->m_flags.Test(CandleStickSetState::FLAG_BROKEN)) {
        m_model->CreateModel(MODEL_LEFT, 0);
    } else {
        m_model->CreateModel(MODEL_STICK, 0);
    }

    if (m_data->m_flags.Test(CandleStickSetState::FLAG_LIT)) {
        m_model->EnableCollisionSetting(COLLISION_ON, m_charInfo);

        m_effect = PlayStageEffect(m_charInfo->m_position + s_effectOffset, s_effectArgument,
                                   STAGE_EFFECT_BLUE_FIRE_MIDIUM);
        m_sound = PlayLoopFollowing(SE_Z4048_TORCHFIRE, &m_charInfo->m_position, this);
    }

    m_model->EnableCollisionSetting(COLLISION_OFF, m_charInfo);

    {
        boost::shared_ptr<CharaColliAttack> attack(m_model->CreateAttack(COLLISION_OFF).lock());

        if (attack) {
            attack->SetDamageCallback(
                ATTACK_LEVEL_1, AttackCallback(boost::bind(&CandleStick::OnDamage, this, _1)));
        }
    }

    if (!GadgetMultiTrigerManagerSingleton::Instance()->HasCounter(m_comId)) {
        GadgetMultiTrigerManagerSingleton::Instance()->AddCounter(m_comId, m_params.switchNum, 0);
    }
}

void CandleStick::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    m_model->SetMatrix(&matrix);

    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        if (effect) {
            effect->SetBasePosition(m_charInfo->m_position + s_effectOffset);
        }
    }
}

void CandleStick::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;

    if (!m_data->m_flags.Test(CandleStickSetState::FLAG_LIT) && IsAttackedByPlayerOrNpc(param)) {
        boost::shared_ptr<CharaColliAttack> attack(param.m_attacker.lock());

        if (attack && (attack->m_kindFlags & ATTACK_KIND_FIRE) != 0) {
            m_flags.Set(FLAG_REQUEST_LIGHT);
        }
    }

    if (!m_data->m_flags.Test(CandleStickSetState::FLAG_BROKEN)) {
        m_data->m_health -= param.m_damage;

        if (IsZero(m_data->m_health) || m_data->m_health < 0.0f) {
            param.m_result = ATTACK_RESULT_DESTROYED;

            if (!m_flags.Test(FLAG_REQUEST_BREAK)) {
                m_flags.Set(FLAG_REQUEST_BREAK);

                boost::shared_ptr<CharInfo> attacker(GetAttacker(param));

                if (attacker) {
                    AddScore(attacker, SCORE_STAGE_BREAK_OBJ);
                }
            }
        }
    }
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "SAME_COMID_SWITCH_NUM", 1, 1, 256, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_candleStickGadgetTypeInfo = {
    "CandleStick",
    CandleStick::Initialize,
    CandleStick::Finalize,
    CandleStick::Create,
    0,
    0,
    0xBBB,
    1,
    0,
    10,
    s_paramInfo,
};
