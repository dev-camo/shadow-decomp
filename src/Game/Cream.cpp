/* Cream (class name from RTTI): the gadget of a Cream (model file CREAM.BIN) that stands at a point
 * and reacts to being touched and to attacks (behaviour inferred). Like the Chao gadget it shows a
 * model, owns a probe and an attack object with a bound callback, and keeps its state in a
 * CreamSetState (class name from RTTI, derived from SetAdapterState) that the owner remembers.
 * File name inferred from the class. Method names marked "(name inferred)" are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/CharInfo.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetCollision.h"
#include "Game/GadgetModelInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/Target.h"
#include "Game/MotionControl.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/SetAdapterState.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/CharaColliAttack.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/SetAdapter.h"
#include "Game/SwitchManager.h"
#include "Game/GiMissionTarget.h"
#include "Game/CharaColliManager.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/MissionManager.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

class Cream;

/* The height of the character info (probe centre) above the Cream's position, the radius of the
 * probe around the character info, the height of the second object (m_object2) above the character
 * info and the distance beyond which that object is not drawn (names inferred from their uses). */
static const float s_charInfoHeight = MetersToUnits(0.4f);
static const float s_probeRadius = MetersToUnits(0.4f);
static const float s_object2Height = MetersToUnits(0.8f);
static const float s_object2FarDistance = MetersToUnits(8.0f);

/* The state that the owner remembers between the creations of a Cream (class name from RTTI,
 * derived from SetAdapterState): bit 0 of the flags is set once the Cream has been touched, bit 1
 * once it has been attacked (behaviour inferred). */
class CreamSetState : public SetAdapterState {
  public:
    CreamSetState() {
        m_flags.Clear();
    }

    virtual ~CreamSetState() {}

    /* 0x04 */ UnkBitFlags_80014E04 m_flags;
};
CHECK_SIZEOF(CreamSetState, 0x8);

class Cream : public Gadget {
  public:
    Cream(Task *parent, SetAdapter *owner);
    virtual ~Cream();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the position, the rotation and the com id from the owner and places the character info
     * the height s_charInfoHeight above the position (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the Cream's position, the probe and the object at 0x44 at the character
     * info, and the second object s_object2Height above the character info (name inferred). */
    void UpdateModelMatrix();
    /* Blends the model's motion control to the motion with the given index (name inferred). */
    void SetMotion(int motion);
    /* The attack object's callback (behaviour inferred): an accepted attack plays the attack
     * motion and is reported once. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ Vector3 m_position; /* the owner's position */
    /* 0x3C */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x44 */ boost::shared_ptr<Target> m_object;
    /* 0x4C */ boost::shared_ptr<GiMissionTarget> m_object2;
    /* 0x54 */ boost::shared_ptr<CharaColliBase> m_probe;
    /* 0x5C */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x64 */ CreamSetState *m_data;
    /* The state (names inferred from the code that sets them): 0 waiting, 1 touched for the first
     * time, 2 touched before, 3 attacked, 4 after the attack motion. */
    /* 0x68 */ s32 m_state;
    /* 0x6C */ bool m_touched; /* the probe reported a hit in the last update */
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

    m_probe = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_charInfo, s_probeRadius, 2, CULLING_GROUP_GADGET, 0, g_zeroVector);

    boost::weak_ptr<CharaColliAttack> attackWeak =
        CharaColliManagerSingleton::Instance()->CreateAttack(m_probe);
    boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();

    attack->SetDamageCallback(ATTACK_LEVEL_1,
                              AttackCallback(boost::bind(&Cream::OnDamage, this, _1)));

    m_object = fn_801E72DC(0x2000);
    m_model->SetupMotion(0);
    m_model->EnableMotionYMove();

    if (!m_data->m_flags.Test(0)) {
        m_state = 0;
        m_model->RequestMotion(0, 2);
        m_object2 = GiMissionTarget::Create(MISSION_HERO, 0);
        m_object2->SetFarDistance(s_object2FarDistance);
        m_object2->SetVisible(true);
    } else {
        m_state = 2;
        m_model->RequestMotion(0, 1);
    }

    ReadOwner(owner);
    UpdateModelMatrix();
}

Cream::~Cream() {}

extern "C" void fn_80134840(void) {
    RequestResource("CREAM.BIN", REQUEST_BIN);
}

extern "C" void fn_8013483C(void) {}

void Cream::Create(SetAdapter *owner) {
    new Cream(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void Cream::UpdateBody(float dt) {
    if (IsTouchedByPlayerCharacter(m_probe->GetHits())) {
        if (!m_touched) {
            if (m_state == 0 || m_state == 4) {
                if (m_data->m_flags.Test(0)) {
                    SetMotion(1);
                    m_state = 2;
                } else {
                    SetMotion(5);
                    m_state = 1;
                    m_data->m_flags.Set(0);

                    {
                        boost::shared_ptr<Mission::Mission> mission =
                            fn_800740E4(MissionManager::Instance(), MISSION_HERO).lock();

                        if (mission.get() != 0) {
                            mission->AddCount(1, 0);

                            if (mission->Field0xCEquals(1)) {
                                UnkManager_80109D64::Instance()->EntryMessage(0x3D1, 0, 0, 0);
                            } else {
                                UnkManager_80109D64::Instance()->EntryMessage(0x3D0, 0, 0, 0);
                            }
                        }
                    }

                    m_object2.reset();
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
    case 3:
        if (stMtnControlWorkFlag(m_model->GetMotionPlayWork(0).lock().get(), 0, 3,
                                 ST_MTN_FLAG_CTRL_READ)) {
            SetMotion(3);
            m_state = 4;
        }
        break;

    case 1:
        if (stMtnControlWorkFlag(m_model->GetMotionPlayWork(0).lock().get(), 0, 3,
                                 ST_MTN_FLAG_CTRL_READ)) {
            SetMotion(1);
            m_state = 2;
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
    m_probe->SetPosition(m_charInfo->m_position);
    fn_800CCE38(m_object.get(), m_charInfo->m_position);

    if (m_object2.get() != 0) {
        Vector3 above(0.0f, s_object2Height, 0.0f);

        const Vector3 &object2Position = above + m_charInfo->m_position;
        m_object2->SetPosition(object2Position);
    }
}

void Cream::SetMotion(int motion) {
    boost::shared_ptr<_stMtnPlayWork> control = m_model->GetMotionPlayWork(0).lock();

    if (control.get() != 0) {
        stMtnPrepareBlendWithTarget(control.get(), ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestBlendFrame(control.get(), 0, 15.0f);
    }

    m_model->RequestMotion(0, motion);
}

void Cream::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    if (IsAttackedByPlayerOrNpc(param) && m_state != 4 && m_state != 3) {
        param.m_result = ATTACK_RESULT_DAMAGED;
        m_state = 3;
        m_model->RequestMotion(0, 4);
        AudioManager::Instance()->Play(0x7446, &m_charInfo->m_position, 0, SE_OPTION_POSITION);

        if (!m_data->m_flags.Test(1)) {
            {
                boost::shared_ptr<CharInfo> attacker = GetAttacker(param);

                if (attacker.get() != 0) {
                    AddScore(attacker, SCORE_PARK_CREAM);
                }
            }

            m_data->m_flags.Set(1);
        }
    } else {
        param.m_result = ATTACK_RESULT_IGNORED;
    }
}

GadgetTypeInfo lbl_80528AB0 = {
    "Cream", fn_80134840, fn_8013483C, Cream::Create, 0, 0, 0xBBD, 1, 0, 10, 0,
};
