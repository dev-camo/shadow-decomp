/* Cream (class name from RTTI): the gadget of a Cream (model file CREAM.BIN) that stands at a point
 * and reacts to being touched and to attacks (behaviour inferred). Like the Chao gadget it shows a
 * model, owns a collision object and an attack object with a bound callback, and keeps its state in
 * a CreamSetState (class name from RTTI, derived from SetAdapterState) that the owner remembers.
 * File name inferred from the class. Method names marked "(name inferred)" are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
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
#include "Game/Collision/CharaColliAttack.h"
#include "Game/System/BitSet.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Common/MessageManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

class Cream;

/* The height of the character info (the centre of the collision sphere) above the Cream's position,
 * the radius of the collision sphere around the character info, the height of the mission target
 * above the character info and the distance beyond which that target is not drawn (names inferred
 * from their uses). */
static const float s_charInfoHeight = MetersToUnits(0.4f);
static const float s_colliRadius = MetersToUnits(0.4f);
static const float s_missionTargetHeight = MetersToUnits(0.8f);
static const float s_missionTargetFarDistance = MetersToUnits(8.0f);

/* The state that the owner remembers between the creations of a Cream (class name from RTTI,
 * derived from SetAdapterState). */
class CreamSetState : public SetAdapterState {
  public:
    /* Flag bits (names inferred). */
    enum Flag { FLAG_TOUCHED = 0, FLAG_ATTACKED = 1 };

    CreamSetState();
    virtual ~CreamSetState() {}

    /* 0x04 */ BitSet32 m_flags; /* Flag bits */
};
CHECK_SIZEOF(CreamSetState, 0x8);

/* The PS2 release (SLUS-21261) expands SetAdapterState's constructor here (0x4015D0), as it does in
 * an ordinary function. */
CreamSetState::CreamSetState() {
    m_flags.Clear();
}

class Cream : public Gadget {
  public:
    /* The values of m_state, named after the motions of CREAM.MTP that they show (names
     * inferred). */
    enum State {
        STATE_CROUCHING = 0, /* until the first touch of a player's character */
        STATE_THANKING = 1,  /* until the motion ends */
        STATE_BEGGING = 2,
        STATE_DAMAGED = 3, /* attacked; until the motion ends */
        STATE_CRYING = 4
    };

    /* The numbers of the motions of CREAM.MTP, with their names in that file. */
    enum Motion {
        MOTION_BEG = 1,
        MOTION_CROUCH = 2,
        MOTION_CRY = 3,
        MOTION_DAMAGE = 4,
        MOTION_THANK = 5
    };

    Cream(Task *parent, SetAdapter *owner);
    virtual ~Cream();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests CREAM.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position, the rotation and the com id from the owner and places the character info
     * the height s_charInfoHeight above the position (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the Cream's position, the collision object and the target at the
     * character info, and the mission target s_missionTargetHeight above the character info (name
     * inferred). */
    void UpdateModelMatrix();
    /* Blends the model's motion control to a motion, a Motion value (name inferred). */
    void SetMotion(int motion);
    /* The attack object's callback (behaviour inferred): an accepted attack plays the attack
     * motion and is reported once. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ Vector3 m_position; /* the owner's position */
    /* 0x3C */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x44 */ boost::shared_ptr<Target> m_target;
    /* 0x4C */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x54 */ boost::shared_ptr<CharaColliBase> m_colli;
    /* 0x5C */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x64 */ CreamSetState *m_data;
    /* 0x68 */ State m_state;
    /* 0x6C */ bool m_touched; /* m_colli had a hit in the last update */
    /* 0x6D */ u8 m_comId;     /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF(Cream, 0x70);

const char *Cream::s_name = "Cream";

Cream::Cream(Task *parent, SetAdapter *owner) : Gadget(parent, owner), m_touched(false) {
    m_name = s_name;

    if (owner->m_adapterState == 0) {
        owner->SetState(new CreamSetState);
    }

    m_data = dynamic_cast<CreamSetState *>(owner->m_adapterState);
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_CREAM, CharInfo::CATEGORY_GADGET);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "CREAM.BIN");
    m_model->CreateModel(0, 0);

    m_colli = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_charInfo, s_colliRadius, 2, CULLING_GROUP_GADGET, 0, g_zeroVector);

    boost::weak_ptr<CharaColliAttack> attackWeak =
        CharaColliManagerSingleton::Instance()->CreateAttack(m_colli);
    boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();

    attack->SetDamageCallback(ATTACK_LEVEL_1,
                              AttackCallback(boost::bind(&Cream::OnDamage, this, _1)));

    m_target = Target::Create(Target::Status::LookAt);
    m_model->SetupMotion(0);
    m_model->EnableMotionYMove();

    if (!m_data->m_flags.Test(CreamSetState::FLAG_TOUCHED)) {
        m_state = STATE_CROUCHING;
        m_model->RequestMotion(0, MOTION_CROUCH);
        m_missionTarget =
            GiMissionTarget::Create(Mission::Type::Hero, GiMissionTarget::ORIENTATION_UPRIGHT);
        m_missionTarget->SetFarDistance(s_missionTargetFarDistance);
        m_missionTarget->SetVisible(true);
    } else {
        m_state = STATE_BEGGING;
        m_model->RequestMotion(0, MOTION_BEG);
    }

    ReadOwner(owner);
    UpdateModelMatrix();
}

Cream::~Cream() {}

void Cream::Initialize() {
    RequestResource("CREAM.BIN", REQUEST_BIN);
}

void Cream::Finalize() {}

void Cream::Create(SetAdapter *owner) {
    new Cream(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void Cream::UpdateBody(float dt) {
    if (IsTouchedByPlayerCharacter(m_colli->GetHits())) {
        if (!m_touched) {
            if (m_state == STATE_CROUCHING || m_state == STATE_CRYING) {
                if (m_data->m_flags.Test(CreamSetState::FLAG_TOUCHED)) {
                    SetMotion(MOTION_BEG);
                    m_state = STATE_BEGGING;
                } else {
                    SetMotion(MOTION_THANK);
                    m_state = STATE_THANKING;
                    m_data->m_flags.Set(CreamSetState::FLAG_TOUCHED);

                    {
                        boost::shared_ptr<Mission::Mission> mission =
                            MissionManager::Instance()->GetMission(Mission::Type::Hero).lock();

                        if (mission) {
                            mission->AddCount(1, Mission::Counter::Success);

                            if (mission->IsCompleted()) {
                                MessageManager::Instance()->EntryMessage(0x3D1, 0, 0, 0);
                            } else {
                                MessageManager::Instance()->EntryMessage(0x3D0, 0, 0, 0);
                            }
                        }
                    }

                    m_missionTarget.reset();
                    m_owner->KeepState();
                    SwitchManager::Instance()->SetStateAndKeep(m_comId, 1);
                }
            }

            m_touched = true;
        }
    } else {
        m_touched = false;
    }

    switch (m_state) {
    case STATE_DAMAGED:
        if (stMtnControlWorkFlag(m_model->GetMotionPlayWork(0).lock().get(), 0, 3,
                                 ST_MTN_FLAG_CTRL_READ)) {
            SetMotion(MOTION_CRY);
            m_state = STATE_CRYING;
        }
        break;

    case STATE_THANKING:
        if (stMtnControlWorkFlag(m_model->GetMotionPlayWork(0).lock().get(), 0, 3,
                                 ST_MTN_FLAG_CTRL_READ)) {
            SetMotion(MOTION_BEG);
            m_state = STATE_BEGGING;
        }
        break;
    }

    UpdateModelMatrix();
    m_model->Update(dt);
}

void Cream::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();
    m_model->UpdateMotion();
}

void Cream::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    m_charInfo->m_position = m_position;
    m_charInfo->m_position.y += s_charInfoHeight;
}

void Cream::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    m_model->SetMatrix(&matrix);
    m_colli->SetPosition(m_charInfo->m_position);
    m_target->SetPosition(m_charInfo->m_position);

    if (m_missionTarget) {
        Vector3 above(0.0f, s_missionTargetHeight, 0.0f);

        m_missionTarget->SetPosition(above + m_charInfo->m_position);
    }
}

void Cream::SetMotion(int motion) {
    boost::shared_ptr<_stMtnPlayWork> control = m_model->GetMotionPlayWork(0).lock();

    if (control) {
        stMtnPrepareBlendWithTarget(control.get(), ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestBlendFrame(control.get(), 0, 15.0f);
    }

    m_model->RequestMotion(0, motion);
}

void Cream::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    if (IsAttackedByPlayerOrNpc(param) && m_state != STATE_CRYING && m_state != STATE_DAMAGED) {
        param.m_result = ATTACK_RESULT_DAMAGED;
        m_state = STATE_DAMAGED;
        m_model->RequestMotion(0, MOTION_DAMAGE);
        AudioManager::Instance()->Play(SE_Z4070_CREAMVOICE2, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);

        if (!m_data->m_flags.Test(CreamSetState::FLAG_ATTACKED)) {
            {
                boost::shared_ptr<CharInfo> attacker = GetAttacker(param);

                if (attacker) {
                    AddScore(attacker, SCORE_PARK_CREAM);
                }
            }

            m_data->m_flags.Set(CreamSetState::FLAG_ATTACKED);
        }
    } else {
        param.m_result = ATTACK_RESULT_IGNORED;
    }
}

GadgetTypeInfo g_creamGadgetTypeInfo = {
    "Cream", Cream::Initialize, Cream::Finalize, Cream::Create, 0, 0, 0xBBD, 1, 0, 10, 0,
};
