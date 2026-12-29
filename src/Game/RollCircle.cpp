/* The RollCircle gadget and its RollCircleObj objects (behaviour in the class comments). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * The objects live in a std::list of shared pointers and the indices of the objects queued for
 * breaking in a std::vector; the three callbacks of an object's attack object are boost::function
 * objects built with boost::bind(&RollCircleObj::..., this, _1). */
/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h are included only for the RTTI
 * records that their never-called stand-in functions emit; nothing in this file uses them.
 * TNumEdit.h comes first, in the order their names appear in the unit's .rodata (alphabetical order
 * would reverse them). Revisit when the original include order is known. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCollision.h"
#include "Game/RollCircle.h"
#include "Game/CharInfo.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/SetAdapterState.h"
#include "Game/AngleConversion.h"
#include "Game/SetAdapter.h"
#include "Game/GameState.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The break effect file of each model, in the order of the MODEL parameter (Big, Sml, Head). */
static const char *s_breakFiles[3] = {
    "CN0201ROLLCIRCLEBIGBRK.DFF",
    "CN0201ROLLCIRCLESMLBRK.DFF",
    "CN0000ROLLOBJECTHEADBRK.DFF",
};

/* The starting health of an object of each model (name inferred from the use). */
static const float s_startHealths[3] = {4.0f, 2.0f, 2.0f};

/* The state that the owner remembers between the creations of the gadget (class name from RTTI,
 * derived from SetAdapterState): the health of each object (name inferred). */
class RollCircleSetState : public SetAdapterState {
  public:
    RollCircleSetState(u32 count);
    virtual ~RollCircleSetState();

    /* 0x4 */ float *m_healths;
};
CHECK_SIZEOF(RollCircleSetState, 0x8);

/* Matching workaround: the constructor and the destructor are defined out of line. The original
 * emits them after RollCircleObj's constructor, the function defined next; an inline constructor
 * would be emitted right after its first caller, CreateState. Revisit if the original's definitions
 * turn out to be inline and another cause of that order is found. */
RollCircleSetState::RollCircleSetState(u32 count) : m_healths(new float[count]) {}

RollCircleSetState::~RollCircleSetState() {
    delete[] m_healths;
    m_healths = 0;
}

RollCircleObj::RollCircleObj(SetAdapter *owner, RollCircle *holder, u32 index)
    : m_index(index), m_holder(holder), m_owner(owner) {
    m_angle = index * (DegreesToRadians(360.0f) / m_holder->m_params.objNum);
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ROLL_CIRCLE, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_rotateOrder = ROTATE_ORDER_YXZ;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "ROLLCIRCLE.BIN");
    m_model->CreateModel(m_holder->m_params.model, 0);
    m_model->EnableCollisionSetting(m_holder->m_params.model,
                                    boost::weak_ptr<CharInfo>(m_charInfo));

    {
        boost::shared_ptr<CharaColliAttack> attack =
            m_model->CreateAttack(m_holder->m_params.model).lock();

        if (attack.get() != 0) {
            attack->SetDamageCallback(
                ATTACK_LEVEL_4, AttackCallback(boost::bind(&RollCircleObj::OnDamage, this, _1)));
            attack->SetAttack(ATTACK_LEVEL_4, 1.0f, ATTACK_KIND_BODY,
                              AttackCallback(boost::bind(&RollCircleObj::OnHitBefore, this, _1)),
                              AttackCallback(boost::bind(&RollCircleObj::OnHitAfter, this, _1)));
        }
    }

    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                              Target::Status::Weapon | Target::Status::LookAt);
    m_target->SetFlags(Target::Status::Enabled);
    UpdatePosition();
    UpdateModelMatrix();
}

RollCircleObj::~RollCircleObj() {}

void RollCircleObj::Update(float dt) {
    UpdatePosition();
    UpdateModelMatrix();
    m_model->Update(dt);
}

void RollCircleObj::Reset() {
    UpdatePosition();
    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
}

void RollCircleObj::UpdatePosition() {
    Vector3 offset = RotateY(m_holder->m_offset, m_angle);
    offset = RotateZ(offset, m_holder->m_rotation.z);
    offset = RotateX(offset, m_holder->m_rotation.x);
    Vector3 previous = m_charInfo->m_position;
    m_charInfo->m_position = m_holder->m_position + offset;
    m_charInfo->m_rotation = m_holder->m_objRotation;
    m_charInfo->m_velocity = m_charInfo->m_position - previous;
}

void RollCircleObj::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }

    if (m_target.get() != 0) {
        m_target->SetPosition(m_charInfo->m_position);
    }
}

void RollCircleObj::Break() {
    EffectCrash3DRParams effect(m_charInfo, 0);

    effect.clump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
        RESOURCE_STAGE_GADGET, s_breakFiles[m_holder->m_params.model]));
    effect.speed = 1.0f;
    effect.bounce = 0;
    effect.playsEffects = 1;
    SetEffectCrash3D_R(&effect);

    AudioManager::Instance()->Play(SE_Z3048_ROCKCRASH, &m_charInfo->m_position, 0,
                                   SE_OPTION_POSITION);
}

void RollCircleObj::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = m_charInfo->m_velocity;
    param.m_direction /= g_gameState.frameTime.play.time;
    param.m_speed = param.m_direction.Length();
    param.m_direction.Normalize();
    param.m_damage = 1.0f;
}

void RollCircleObj::OnHitAfter(AttackCallbackParam &param) {
    if (param.m_result & ATTACK_RESULT_FLAG_HIT) {
        if (!m_holder->IsQueued(m_index)) {
            m_holder->Queue(m_index);
        }
    }
}

void RollCircleObj::OnDamage(AttackCallbackParam &param) {
    float *healths = dynamic_cast<RollCircleSetState *>(m_owner->m_adapterState)->m_healths;

    healths[m_index] -= param.m_damage;

    if (healths[m_index] < 0.0001f) {
        if (!m_holder->IsQueued(m_index)) {
            {
                boost::shared_ptr<CharInfo> attacker = GetAttacker(param);

                if (attacker.get() != 0) {
                    AddScore(attacker, SCORE_CANYON_TORNADO_OBJ);
                }
            }

            m_holder->Queue(m_index);
        }

        param.m_result = ATTACK_RESULT_DESTROYED;
    } else {
        param.m_result = ATTACK_RESULT_DAMAGED;
    }
}

const char *RollCircle::s_name = "RollCircle";

void RollCircle::Initialize() {
    RequestResource("ROLLCIRCLE.BIN", REQUEST_BIN);
}

void RollCircle::Finalize() {}

void RollCircle::Create(SetAdapter *owner) {
    new RollCircle(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

RollCircle::RollCircle(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_objs.clear();
    m_queued.clear();
    ReadOwner(owner);

    if (owner->m_adapterState == 0) {
        CreateState();
    }

    CreateObjs();
}

RollCircle::~RollCircle() {}

void RollCircle::UpdateBody(float dt) {
    BreakQueued();
    m_offset = RotateY(m_offset, m_params.circleSpeed * dt);
    m_objRotation.x += m_params.objAngSpdX * dt;
    m_objRotation.y += m_params.objAngSpdY * dt;
    m_objRotation.z += m_params.objAngSpdZ * dt;

    for (ObjList::iterator it = m_objs.begin(); it != m_objs.end(); it++) {
        (*it)->Update(dt);
    }
}

void RollCircle::ResetFromOwner(SetAdapter *owner) {
    ObjList::iterator it;
    u32 model = m_params.model;
    u32 objNum = m_params.objNum;

    ReadOwner(owner);

    if (objNum != m_params.objNum || model != m_params.model) {
        CreateState();
        CreateObjs();
    }

    for (it = m_objs.begin(); it != m_objs.end(); it++) {
        (*it)->Reset();
    }
}

void RollCircle::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_position);
    owner->GetRotation(&m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_params.radius = MetersToUnits(m_params.radius);
    m_params.circleSpeed = DegreesToRadians(m_params.circleSpeed);
    m_params.objAngSpdX = DegreesToRadians(m_params.objAngSpdX);
    m_params.objAngSpdY = DegreesToRadians(m_params.objAngSpdY);
    m_params.objAngSpdZ = DegreesToRadians(m_params.objAngSpdZ);
    m_queued.reserve(m_params.objNum);

    m_offset.Clear();
    m_offset.z -= m_params.radius;
    m_offset = RotateY(m_offset, m_rotation.y);
    m_objRotation.Clear();
}

void RollCircle::CreateState() {
    if (m_params.objNum != 0) {
        if (m_owner->m_adapterState != 0) {
            m_owner->DeleteState();
        }

        RollCircleSetState *state = new RollCircleSetState(m_params.objNum);
        /* The original reads the array before the owner takes the state. */
        float *healths = state->m_healths;

        m_owner->SetState(state);

        for (u32 i = 0; i < m_params.objNum; i++) {
            healths[i] = s_startHealths[m_params.model];
        }
    }
}

void RollCircle::CreateObjs() {
    float *healths = dynamic_cast<RollCircleSetState *>(m_owner->m_adapterState)->m_healths;

    m_objs.clear();

    for (u32 i = 0; i < m_params.objNum; i++) {
        if (healths[i] < 0.0001f) {
            continue;
        }

        m_objs.push_back(boost::shared_ptr<RollCircleObj>(new RollCircleObj(m_owner, this, i)));
    }
}

bool RollCircle::IsQueued(u32 index) {
    if (!m_queued.empty()) {
        for (std::vector<u32>::iterator it = m_queued.begin(); it != m_queued.end(); ++it) {
            if (*it == index) {
                return true;
            }
        }
    }

    return false;
}

void RollCircle::Queue(u32 index) {
    m_queued.push_back(index);
}

void RollCircle::BreakQueued() {
    if (!m_queued.empty()) {
        for (std::vector<u32>::iterator it = m_queued.begin(); it != m_queued.end(); ++it) {
            BreakObj(*it);
        }

        m_queued.clear();

        if (m_objs.empty()) {
            m_owner->Deactivate();
            Finish();
        }
    }
}

void RollCircle::BreakObj(u32 index) {
    ObjList::iterator it;

    for (it = m_objs.begin(); it != m_objs.end(); it++) {
        if ((*it)->m_index == index) {
            (*it)->Break();
            break;
        }
    }

    if (it != m_objs.end()) {
        m_objs.erase(it);
    }
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "MODEL 0:Big 1:Sml 2:Head", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_UINT32, "OBJ_NUM", 4, 1, 32, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "RADIUS m", 0, 0, 0, 20.0f, 1.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "CIRCLE_SPD deg/sec", 0, 0, 0, 0.0f, -1080.0f, 1080.0f, GetParamName, 0},
    {PARAM_SINGLE, "OBJ_ANGSPD_X deg/sec", 0, 0, 0, 0.0f, -1080.0f, 1080.0f, GetParamName, 0},
    {PARAM_SINGLE, "OBJ_ANGSPD_Y deg/sec", 0, 0, 0, 0.0f, -1080.0f, 1080.0f, GetParamName, 0},
    {PARAM_SINGLE, "OBJ_ANGSPD_Z deg/sec", 0, 0, 0, 0.0f, -1080.0f, 1080.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_rollCircleGadgetTypeInfo = {
    "ROLL_CIRCLE",
    RollCircle::Initialize,
    RollCircle::Finalize,
    RollCircle::Create,
    0,
    0,
    0x836,
    1,
    0,
    20,
    s_paramInfo,
};
