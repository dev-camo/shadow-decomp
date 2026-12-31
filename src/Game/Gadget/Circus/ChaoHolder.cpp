/* ChaoHolder (class name from RTTI): the gadget of a Chao or Cheese (model files CHAO.BIN and
 * CHEEZ.BIN, selected by the parameter "0:CHAO 1:CHEEZ") that moves around a point (behaviour
 * inferred). It holds a Chao object (named after the boost::checked_deleter<Chao> RTTI string) that
 * shows the model, owns a collision object and an attack object with a bound callback, and keeps
 * its state in a ChaoData that the owner remembers. File name inferred from the class. Method names
 * marked "(name inferred)" are not original. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/Target.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Set/SetAdapterState.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/System/BitSet.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Gadget/SwitchManager.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Math/NearZero.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Math/Random.h"
#include "Game/Common/MessageManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <cmath>

using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

class Chao;
class ChaoHolder;

/* The height of the character info (the centre of the collision sphere) above the Chao's position,
 * the radius of the collision sphere around the character info, the height of the mission target
 * above the character info, the distance beyond which that target is not drawn, and the movement
 * speed that corresponds to the walking motion's normal frame speed (names inferred from their
 * uses). */
static const float s_charInfoHeight = MetersToUnits(0.2f);
static const float s_colliRadius = MetersToUnits(0.2f);
static const float s_missionTargetHeight = MetersToUnits(0.8f);
static const float s_missionTargetFarDistance = MetersToUnits(8.0f);
static const float s_animationSpeedBase = MetersToUnits(0.7f);

/* The gadget parameters in the order of the descriptor's table below. */
struct ChaoParams {
    /* The values of type, named after the descriptor's label "0:CHAO 1:CHEEZ". */
    enum Type { TYPE_CHAO = 0, TYPE_CHEEZ = 1 };

    /* 0x0 */ u32 type;         /* Type */
    /* 0x4 */ float moveRadius; /* MOVE_RADIUS (m); converted to the game's units */
    /* 0x8 */ float moveSpeed;  /* MOVE_SPPED, sic (m/sec); converted to units per second */
};
CHECK_SIZEOF(ChaoParams, 0xC);

/* A motion of the model: both words are passed to GadgetModelInfo::RequestMotion, the first one
 * also to the model's other motion functions (names inferred). */
struct ChaoMotion {
    /* 0x0 */ s32 id;     /* the model and its motion pack */
    /* 0x4 */ s32 number; /* the motion's number in the pack; the first one is 1 */
};
CHECK_SIZEOF(ChaoMotion, 0x8);

/* A model file and its four motions, indexed by Chao::State (name inferred). */
struct ChaoModelEntry {
    /* 0x00 */ const char *file;
    /* 0x04 */ ChaoMotion motions[4];
};
CHECK_SIZEOF(ChaoModelEntry, 0x24);

/* Model 0 has the motions of CHAO.MTP or CHEEZ.MTP (1 greeting, 2 walk), model 1 those of CHAON.MTP
 * or CHEEZN.MTP (1 cry, 2 damage). */
static const ChaoModelEntry s_modelEntries[2] = {
    {"CHAO.BIN", {{0, 2}, {0, 1}, {1, 2}, {1, 1}}},
    {"CHEEZ.BIN", {{0, 2}, {0, 1}, {1, 2}, {1, 1}}},
};

/* The state that the owner remembers between the creations of a Chao (class name from RTTI, derived
 * from SetAdapterState); the position is where the Chao stands (behaviour inferred). */
class ChaoData : public SetAdapterState {
  public:
    /* Flag bits (names inferred). */
    enum Flag { FLAG_TOUCHED = 0, FLAG_ATTACKED = 1 };

    ChaoData() : m_flags(0) {}
    virtual ~ChaoData() {}

    /* 0x04 */ BitSet32 m_flags; /* Flag bits */
    /* 0x08 */ Vector3 m_position;
};
CHECK_SIZEOF(ChaoData, 0x14);

class Chao {
  public:
    /* The values of m_state, named after the motions that s_modelEntries gives them (names
     * inferred). */
    enum State {
        STATE_WALKING = 0,  /* in a circle around m_center */
        STATE_GREETING = 1, /* a player's character has touched it */
        STATE_DAMAGED = 2,  /* attacked; until the motion ends */
        STATE_CRYING = 3
    };

    Chao(ChaoHolder *holder, SetAdapter *owner);
    ~Chao();

    /* Advances the Chao by dt (name inferred). */
    void Update(float dt);
    /* Moves the Chao around the point and turns it towards the character info that
     * PlayerManager::GetPlayer returns for g_player1Id (name inferred). */
    void UpdateMovement(float dt);
    /* Puts the Chao on the circle of the holder's radius around the point (name inferred). */
    void ResetPosition();
    /* Re-reads the owner's position, rotation and byte and places the model (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the Chao's position, the character info s_charInfoHeight above it, the
     * collision object and the target at the character info, and the mission target
     * s_missionTargetHeight above the character info (name inferred). */
    void UpdateModelMatrix();
    /* Shows a motion of the model, blending from the one shown before when blend is set (name
     * inferred). */
    void SetMotion(const ChaoMotion *motion, bool blend);
    /* The damage callback (behaviour inferred). An attack of a player or NPC on a Chao that is not
     * in STATE_DAMAGED or STATE_CRYING gets ATTACK_RESULT_DAMAGED and starts STATE_DAMAGED with its
     * motion; the first such attack also passes the attacker to AddScore with SCORE_PARK_CHAO and
     * plays a sound. Every other attack is ignored (ATTACK_RESULT_IGNORED). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x00 */ ChaoHolder *m_holder;
    /* 0x04 */ const ChaoModelEntry *m_entry;
    /* 0x08 */ ChaoData *m_data;
    /* 0x0C */ Vector3 m_center;  /* the owner's position */
    /* 0x18 */ Angle3 m_rotation; /* the owner's rotation */
    /* 0x24 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x2C */ boost::shared_ptr<Target> m_target;
    /* 0x34 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x3C */ boost::shared_ptr<CharaColliBase> m_colli;
    /* 0x44 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x4C */ State m_state;
    /* 0x50 */ float m_timer;              /* seconds until the next idle sound while walking */
    /* 0x54 */ bool m_touched;             /* m_colli had a hit in the last update */
    /* 0x55 */ u8 m_comId;                 /* the owner's com id (SetAdapter::GetComId) */
    /* 0x58 */ const ChaoMotion *m_motion; /* the motion being shown */
};
CHECK_SIZEOF(Chao, 0x5C);

class ChaoHolder : public Gadget {
  public:
    ChaoHolder(Task *parent, SetAdapter *owner);
    virtual ~ChaoHolder();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root and its Chao (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests CHAO.BIN and CHEEZ.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the parameters from the owner (name inferred). */
    void ReadParams(SetAdapter *owner);
    /* Replaces the Chao with a new one (name inferred). */
    void CreateChao(SetAdapter *owner);
    /* The parameters (name inferred, as are the pointer return and the definition in the class;
     * a reference return gives the same code).
     * Matching workaround: an inferred inline accessor. The original has an 8-byte function that
     * returns the address of the parameters (USA (GUPE8P) 0x8012E700) directly after its only
     * caller, Chao::ResetPosition, which builds a vector from the negated radius it returns.
     * With the call in the arguments of the vector's constructor, as here, the compiler keeps
     * that call of the inline function and emits a copy of it after the caller, as in the
     * original. The Chao's other reads use the accessor as well and are expanded. ThreatObjHolder
     * and PoleHolder read their parameters through accessors of the same form. Revisit when the
     * original accessor is found. */
    const ChaoParams *GetParams() {
        return &m_params;
    }

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<Chao> m_chao;
    /* 0x38 */ ChaoParams m_params;
    /* 0x44 */ u32 field_0x44; /* not accessed here; the object is 0x48 bytes */
};
CHECK_SIZEOF(ChaoHolder, 0x48);

/* The two sounds that a walking Chao plays at random intervals (ids as passed to
 * AudioManager::Play). */
static const u16 s_idleSounds[2] = {SE_Z4071_CHAOVOICE1, SE_Z4093_CHAOVOICE3};

Chao::Chao(ChaoHolder *holder, SetAdapter *owner)
    : m_holder(holder), m_entry(&s_modelEntries[m_holder->GetParams()->type]), m_touched(false),
      m_motion(0) {
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_CHAO_HOLDER, CharInfo::CATEGORY_GADGET);
    owner->GetPosition(&m_center);
    owner->GetRotation(&m_rotation);
    owner->GetComId(&m_comId);

    if (owner->m_adapterState == 0) {
        m_data = new ChaoData;
        m_data->m_flags.Clear();
        ResetPosition();
        owner->SetState(m_data);
    } else {
        m_data = dynamic_cast<ChaoData *>(owner->m_adapterState);
    }

    if (m_holder->GetParams()->type == ChaoParams::TYPE_CHEEZ) {
        if (m_data->m_flags.Test(ChaoData::FLAG_TOUCHED)) {
            m_state = STATE_GREETING;
        } else {
            if (m_data->m_flags.Test(ChaoData::FLAG_ATTACKED)) {
                m_state = STATE_CRYING;
            } else {
                m_state = STATE_WALKING;
            }

            m_missionTarget =
                GiMissionTarget::Create(Mission::Type::Hero, GiMissionTarget::ORIENTATION_UPRIGHT);
            m_missionTarget->SetFarDistance(s_missionTargetFarDistance);
            m_missionTarget->SetVisible(true);
        }
    } else {
        if (m_data->m_flags.Test(ChaoData::FLAG_ATTACKED)) {
            m_state = STATE_CRYING;
        } else if (m_data->m_flags.Test(ChaoData::FLAG_TOUCHED)) {
            m_state = STATE_GREETING;
        } else {
            m_state = STATE_WALKING;
        }
    }

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, m_entry->file);
    SetMotion(&m_entry->motions[m_state], false);

    m_colli = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_charInfo, s_colliRadius, 2, CULLING_GROUP_GADGET, 0, g_zeroVector);

    boost::weak_ptr<CharaColliAttack> attackWeak =
        CharaColliManagerSingleton::Instance()->CreateAttack(m_colli);
    boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();

    attack->SetDamageCallback(ATTACK_LEVEL_1,
                              AttackCallback(boost::bind(&Chao::OnDamage, this, _1)));

    m_target = Target::Create(Target::Status::LookAt);
    UpdateModelMatrix();
    m_timer = RandomRange(0.5f, 6.0f);
}

Chao::~Chao() {}

void Chao::Update(float dt) {
    if (IsTouchedByPlayerCharacter(m_colli->GetHits())) {
        if (!m_touched) {
            if (m_holder->GetParams()->type == ChaoParams::TYPE_CHEEZ) {
                if (m_state != STATE_GREETING && m_state != STATE_DAMAGED) {
                    SetMotion(&m_entry->motions[STATE_GREETING], false);
                    m_state = STATE_GREETING;
                    AudioManager::Instance()->Play(SE_Z4094_CHAOVOICE4, &m_charInfo->m_position, 0,
                                                   SE_OPTION_POSITION);

                    if (!m_data->m_flags.Test(ChaoData::FLAG_TOUCHED)) {
                        m_data->m_flags.Set(ChaoData::FLAG_TOUCHED);

                        {
                            boost::shared_ptr<Mission::Mission> mission =
                                MissionManager::Instance()->GetMission(Mission::Type::Hero).lock();

                            if (mission) {
                                mission->AddCount(1, Mission::Counter::Success);

                                if (!mission->IsCompleted()) {
                                    MessageManager::Instance()->EntryMessage(
                                        0x3D2, GetMessageBranch(Mission::Type::Hero), 0, 0);
                                }
                            }
                        }

                        m_missionTarget.reset();
                        SwitchManager::Instance()->SetStateAndKeep(m_comId, 1);

                        if (m_holder->m_owner) {
                            m_holder->m_owner->KeepState();
                        }
                    }
                }
            } else if (m_state == STATE_WALKING) {
                SetMotion(&m_entry->motions[STATE_GREETING], true);
                m_state = STATE_GREETING;
                AudioManager::Instance()->Play(SE_Z4094_CHAOVOICE4, &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);

                if (!m_data->m_flags.Test(ChaoData::FLAG_TOUCHED)) {
                    m_data->m_flags.Set(ChaoData::FLAG_TOUCHED);
                }
            }

            m_touched = true;
        }
    } else {
        m_touched = false;
    }

    switch (m_state) {
    case STATE_WALKING:
        m_timer -= dt;

        if (m_timer < 0.0f) {
            u16 sound = s_idleSounds[RandomInt(2)];

            AudioManager::Instance()->Play(sound, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
            m_timer = RandomRange(6.0f, 12.0f);
        }
        break;

    case STATE_DAMAGED:
        if (stMtnControlWorkFlag(
                m_model->GetMotionPlayWork(m_entry->motions[STATE_DAMAGED].id).lock().get(), 0, 3,
                ST_MTN_FLAG_CTRL_READ)) {
            m_state = STATE_CRYING;
            SetMotion(&m_entry->motions[STATE_CRYING], true);
        }
        break;
    }

    UpdateMovement(dt);
    UpdateModelMatrix();
    m_model->Update(dt);
}

void Chao::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_center);
    owner->GetRotation(&m_rotation);
    owner->GetComId(&m_comId);
    ResetPosition();
    UpdateModelMatrix();
    m_model->UpdateMotion();
}

void Chao::ResetPosition() {
    Vector3 offset(0.0f, 0.0f, -m_holder->GetParams()->moveRadius);

    offset = RotateY(offset, m_rotation.y);
    m_data->m_position = m_center + offset;
    m_charInfo->m_rotation.y = m_rotation.y;
}

void Chao::UpdateMovement(float dt) {
    switch (m_state) {
    case STATE_WALKING:
        if (!IsZero(m_holder->GetParams()->moveRadius) &&
            !IsZero(m_holder->GetParams()->moveSpeed)) {
            float angleStep =
                dt * m_holder->GetParams()->moveSpeed / m_holder->GetParams()->moveRadius;

            Vector3 previous = m_data->m_position;
            Vector3 direction = m_data->m_position - m_center;
            direction.Normalize();
            direction = RotateY(direction, angleStep);
            direction.Scale(m_holder->GetParams()->moveRadius);
            direction.Add(m_center);
            Vector3 heading = direction - m_data->m_position;
            heading.y = 0.0f;
            heading.Normalize();
            GetAngleXY(heading, &m_charInfo->m_rotation.x, &m_charInfo->m_rotation.y);
            m_data->m_position = direction;

            boost::shared_ptr<_stMtnPlayWork> control =
                m_model->GetMotionPlayWork(m_entry->motions[m_state].id).lock();

            if (control) {
                float speed;

                if (IsNearZero(dt)) {
                    speed = 0.0f;
                } else {
                    const Vector3 &moved = previous - m_data->m_position;
                    speed = moved.Length() / dt;
                }

                stMtnRequestFrameSpeed(control.get(), 0,
                                       speed / (60.0f * (s_animationSpeedBase / 60.0f)));
            }
        }
        break;

    case STATE_GREETING: {
        boost::shared_ptr<CharInfo> character =
            PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

        if (character) {
            Vector3 chaoPosition = m_data->m_position;
            Vector3 characterPosition = character->m_position;
            chaoPosition.y = 0.0f;
            characterPosition.y = 0.0f;
            Vector3 facing = characterPosition - chaoPosition;
            Vector3 forward(0.0f, 0.0f, 1.0f);
            forward = RotateY(forward, m_charInfo->m_rotation.y);
            facing.Normalize();
            Vector3 axis = Cross(facing, forward);

            float angle = AngleBetween(&facing, &forward);
            float maxTurn = dt * (270.0f * (g_pi / 180.0f));

            if (std::fabs(angle) > maxTurn) {
                if (axis.y > 0.0f) {
                    m_charInfo->m_rotation.y -= maxTurn;
                } else {
                    m_charInfo->m_rotation.y += maxTurn;
                }
            }
        }
        break;
    }
    }
}

void Chao::UpdateModelMatrix() {
    Matrix34 matrix;

    m_charInfo->m_position = m_data->m_position;
    m_charInfo->m_position.y += s_charInfoHeight;

    matrix = g_identityMatrix;
    matrix.Translate(m_data->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    m_model->SetMatrix(&matrix);
    m_colli->SetPosition(m_charInfo->m_position);
    m_target->SetPosition(m_charInfo->m_position);

    if (m_missionTarget) {
        Vector3 above(0.0f, s_missionTargetHeight, 0.0f);

        const Vector3 &missionTargetPosition = above + m_charInfo->m_position;
        m_missionTarget->SetPosition(missionTargetPosition);
    }
}

void Chao::SetMotion(const ChaoMotion *motion, bool blend) {
    if (!m_motion) {
        m_model->CreateModel(motion->id, 0);
        m_model->SetupMotion(motion->id);
        m_model->EnableMotionYMove();
    } else if (m_motion->id != motion->id) {
        m_model->ReleaseMotion(m_motion->id);
        m_model->DeleteAllModels();
        m_model->CreateModel(motion->id, 0);
        m_model->SetupMotion(motion->id);
        m_model->EnableMotionYMove();
    }

    boost::shared_ptr<_stMtnPlayWork> control = m_model->GetMotionPlayWork(motion->id).lock();

    if (blend && control) {
        stMtnPrepareBlendWithTarget(control.get(), ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestBlendFrame(control.get(), 0, 15.0f);
    }

    m_model->RequestMotion(motion->id, motion->number);

    if (control) {
        stMtnRequestFrameSpeed(control.get(), 0, 1.0f);
    }

    m_motion = motion;
}

void Chao::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    if (IsAttackedByPlayerOrNpc(param) && m_state != STATE_CRYING && m_state != STATE_DAMAGED) {
        param.m_result = ATTACK_RESULT_DAMAGED;
        m_state = STATE_DAMAGED;
        SetMotion(&m_entry->motions[STATE_DAMAGED], false);

        if (!m_data->m_flags.Test(ChaoData::FLAG_ATTACKED)) {
            {
                boost::shared_ptr<CharInfo> attacker = GetAttacker(param);

                if (attacker) {
                    AddScore(attacker, SCORE_PARK_CHAO);
                }
            }

            AudioManager::Instance()->Play(SE_Z4072_CHAOVOICE2, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            m_data->m_flags.Set(ChaoData::FLAG_ATTACKED);
        }
    } else {
        param.m_result = ATTACK_RESULT_IGNORED;
    }
}

ChaoHolder::ChaoHolder(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    ReadParams(owner);
}

ChaoHolder::~ChaoHolder() {}

void ChaoHolder::Initialize() {
    RequestResource("CHAO.BIN", REQUEST_BIN);
    RequestResource("CHEEZ.BIN", REQUEST_BIN);
}

void ChaoHolder::Finalize() {}

void ChaoHolder::Create(SetAdapter *owner) {
    ChaoHolder *holder =
        new ChaoHolder(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);

    holder->CreateChao(owner);
}

void ChaoHolder::UpdateBody(float dt) {
    if (m_chao) {
        m_chao->Update(dt);
    }
}

void ChaoHolder::ResetFromOwner(SetAdapter *owner) {
    ChaoParams previous = m_params;

    ReadParams(owner);

    if (previous.type != m_params.type) {
        CreateChao(owner);
    }

    m_chao->ReadOwner(owner);
}

void ChaoHolder::ReadParams(SetAdapter *owner) {
    owner->GetParams(&m_params, sizeof(m_params));
    m_params.moveRadius = MetersToUnits(m_params.moveRadius);
    m_params.moveSpeed = MetersToUnits(m_params.moveSpeed);
}

void ChaoHolder::CreateChao(SetAdapter *owner) {
    m_chao = boost::shared_ptr<Chao>(new Chao(this, owner));
}

const char *ChaoHolder::s_name = "ChaoHolder";

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "0:CHAO 1:CHEEZ", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "MOVE_RADIUS m", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MOVE_SPPED m/sec", 0, 0, 0, 0.5f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_chaoHolderGadgetTypeInfo = {
    "Chao",
    ChaoHolder::Initialize,
    ChaoHolder::Finalize,
    ChaoHolder::Create,
    0,
    0,
    0xBBE,
    1,
    0,
    10,
    s_paramInfo,
};
