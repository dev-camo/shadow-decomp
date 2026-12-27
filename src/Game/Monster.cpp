/* The Monster gadget (class and behaviour described in Game/Monster.h) and the methods of its
 * MonsterCharInfo. File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Monster.h"
#include "Game/CharInfo.h"
#include "Game/CharInfoTable.h"
#include "Game/GadgetCollision.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/MonsterControl.h"
#include "Game/AudioManager.h"
#include "Game/CharaColliManager.h"
#include "Game/ResourceRequest.h"
#include "Game/MotionControl.h"
#include "Game/NearZero.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/PlayerManager.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>

using SonicteamUSA::System::PathCtrl;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The half extents of the box probe (fn_800C7C34's halfExtents), 6 by 6 by 0.5 metres. */
static Vector3 s_probeHalfExtents(MetersToUnits(6.0f), MetersToUnits(6.0f), MetersToUnits(0.5f));
/* The vector the constructor passes as fn_800C7C34's arg6, where ElecCircuitColli passes
 * g_zeroVector (not understood). */
static Vector3 s_probeVector(0.0f, MetersToUnits(-5.0f), MetersToUnits(-6.0f));
/* The absolute z of s_probeVector (60), which UpdateBody subtracts from the character's
 * distance. */
static const float s_probeVectorDepth = std::fabs(s_probeVector.z);
/* The initial m_leadDistance (15 metres) and the amount that a MISS takes off it (7.5 metres). */
static const float s_leadDistance = MetersToUnits(15.0f);
static const float s_missDistance = MetersToUnits(7.5f);
/* For a movement speed v, UpdateBody requests the motion frame speed v / (60 * (this / 80)); this
 * is 50 metres a second. */
static const float s_motionSpeedBase = MetersToUnits(50.0f);

/* The sound that START, MISS, END and a finishing attack play. */
static const u16 s_actionSound = 0x744F;

const char *Monster::s_name = "Monster";

MonsterCharInfo::~MonsterCharInfo() {}

void MonsterCharInfo::fn_80139F98(int kind, MonsterControl *control) {
    m_monster->OnControl(kind);
    control->DisableCollision();
}

Monster::Monster(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_state(0), m_leadDistance(s_leadDistance), m_started(0) {
    m_name = s_name;

    m_path = boost::shared_ptr<PathCtrl>(new PathCtrl);
    UnkPathManager_8001B494::Instance()->SelectPathByNumber(m_path.get(), 0x22);
    m_path->MoveToLinkStart();

    m_charInfo = boost::shared_ptr<MonsterCharInfo>(new MonsterCharInfo(this));
    m_charInfo->SetCategory(CharInfo::CATEGORY_GADGET);
    m_charInfo->m_rotateOrder = ROTATE_ORDER_YXZ;

    /* Matching workaround: the local keeps the path load before the character info load.
     * Passing m_path.get() directly reverses the loads. Saving both the character info
     * pointer and the returned vector reference reverses the assignment argument moves.
     * Recheck when the original path accessor is known. */
    PathCtrl *path = m_path.get();
    m_charInfo->m_position = path->GetPosition();
    m_charInfo->m_rotation = m_path.get()->GetRotation(1, 0);
    m_charInfo->m_velocity.Clear();
    CharInfoTableSingleton::Instance()->Add(m_charInfo);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "MONSTER.BIN");
    m_model->CreateModel(0, 0);

    m_probe = CharaColliManagerSingleton::Instance()->fn_800C7C34(m_charInfo, s_probeHalfExtents,
                                                                  0x10120, 6, 0, s_probeVector,
                                                                  g_zeroRotation, ROTATE_ORDER_XYZ);

    {
        boost::shared_ptr<CharaColliAttack> attack =
            CharaColliManagerSingleton::Instance()->fn_800C4374(m_probe).lock();

        if (attack.get() != 0) {
            attack->fn_80096B64(1, AttackCallback(boost::bind(&Monster::OnAttack, this, _1)));
            attack->field_0x55 = 0;
        }

        m_probe->UnkSlot2(-1);
    }

    ReadOwner(owner);

    m_particleCtrl = CreateGadgetParticleCtrl();

    WeakGadgetParticleCtrl weakParticleCtrl;
    weakParticleCtrl.ptr = m_particleCtrl;
    m_model->ForAllParts(AddPartToParticleCtrl, &weakParticleCtrl);
}

Monster::~Monster() {
    CharInfoTableSingleton::Instance()->Remove(m_charInfo);
}

extern "C" void fn_801392A0(void) {
    RequestResource("MONSTER.BIN", REQUEST_BIN);
}

extern "C" void fn_8013929C(void) {}

void Monster::Create(SetAdapter *owner) {
    new Monster(TaskManager::Instance()->GetTaskRoot(11), owner);
}

void Monster::UpdateBody(float dt) {
    if (m_path.get() == 0) {
        return;
    }

    if (!m_path->IsValid()) {
        return;
    }

    switch (m_state) {
    case 1:
        if (m_started) {
            /* Flag 3 of the motion's player 0 (MOTION_PLAYER_FLAG_400000, read only); taken
             * here as the end of the start motion (inferred). */
            if (stMtnControlWorkFlag(m_model->GetMotionPlayWork(0).lock().get(), 0, 3,
                                     ST_MTN_FLAG_CTRL_READ)) {
                m_probe->UnkSlot1(-1);

                boost::shared_ptr<CharaColliAttack> attack =
                    CharaColliManagerSingleton::Instance()->fn_800C42D0(m_probe).lock();

                if (attack.get() != 0) {
                    attack->field_0x54 = 1;
                    attack->field_0x55 = 1;
                }

                m_model->RequestMotion(0, 2);
                m_state = 2;
            }
        } else {
            m_started = 1;
        }
        break;

    case 2: {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.Invert();

        boost::shared_ptr<CharInfo> character =
            PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

        if (character.get() != 0) {
            Vector3 local = matrix * character->m_position;
            Vector3 position;

            /* The character's distance along the monster's negative z axis, beyond the depth
             * of s_probeVector (the position is taken into the model's space by the inverted
             * matrix). */
            float distance = -local.z - s_probeVectorDepth;
            /* The step of the last update (the length of the movement in m_velocity) moves towards
             * the step of the minimum or maximum speed by at most the deceleration or acceleration
             * over dt. */
            float lastStep = m_charInfo->m_velocity.Length();
            float targetStep;

            if (distance < m_leadDistance) {
                targetStep = m_params.minSpeed * dt;
            } else {
                targetStep = m_params.maxSpeed * dt;
            }

            float step;

            if (lastStep > targetStep) {
                float maxChange = dt * (m_params.decel * dt);

                if (lastStep - targetStep > maxChange) {
                    step = lastStep - maxChange;
                } else {
                    step = targetStep;
                }
            } else {
                float maxChange = dt * (m_params.accel * dt);

                if (targetStep - lastStep > maxChange) {
                    step = lastStep + maxChange;
                } else {
                    step = targetStep;
                }
            }

            UnkPathManager_8001B494::Instance()->AdvanceAlongPath(m_path.get(), step, 0, &position,
                                                                  &m_charInfo->m_rotation, 1);
            m_charInfo->m_velocity = position - m_charInfo->m_position;
            m_charInfo->m_position = position;

            boost::shared_ptr<_stMtnPlayWork> control = m_model->GetMotionPlayWork(0).lock();

            if (control.get() != 0) {
                float speed;

                if (IsNearZero(dt)) {
                    speed = 0.0f;
                } else {
                    speed = step / dt;
                }

                stMtnRequestFrameSpeed(control.get(), 0,
                                       speed / (60.0f * (s_motionSpeedBase / 80.0f)));
            }
        }

        UpdateModelMatrix();
        break;
    }
    }

    m_model->Update(dt);

    if (m_state == 2) {
        boost::shared_ptr<_stMtnPlayWork> motion = m_model->GetMotionPlayWork(0).lock();

        if (motion.get() != 0) {
            _stMtnPlayWork *control = motion.get();
            unsigned short eventId;
            void *payload;

            while (stMtnGetEvent(control, 0, &eventId, &payload, 0)) {
                if (eventId == 0x5000) {
                    m_particleCtrl->Play(*static_cast<int *>(payload));
                } else if (eventId == 0x5001) {
                    u32 *sound = static_cast<u32 *>(payload);
                    AudioManager::Instance()->Play(static_cast<u16>(*sound),
                                                   &m_charInfo->m_position, 0, SE_OPTION_POSITION);
                }
                /* A null control continues with the same player's next event. */
                control = 0;
            }
        }
    }

    m_particleCtrl->Update(dt);
}

void Monster::ResetFromOwner(SetAdapter *owner) {
    m_model->UpdateMotion();
    m_probe->DrawDebug();
    ReadOwner(owner);
}

bool Monster::IsFinished() {
    if (m_owner != 0) {
        if (m_owner->MustFinish()) {
            Finish();
            return true;
        }

        if (m_state == 0) {
            if (m_owner->IsOutOfRange()) {
                Finish();
                return true;
            }
        } else {
            boost::shared_ptr<CharInfo> character =
                PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

            if (character.get() != 0) {
                Vector3 distance = character->m_position - m_charInfo->m_position;
                if (distance.Length() > m_owner->GetRangeWithMargin()) {
                    Finish();
                    return true;
                }
            }
        }
    }

    return false;
}

void Monster::ReadOwner(SetAdapter *owner) {
    owner->GetParams(&m_params, sizeof(m_params));
    m_params.minSpeed = MetersToUnits(m_params.minSpeed);
    m_params.maxSpeed = MetersToUnits(m_params.maxSpeed);
    m_params.accel = MetersToUnits(m_params.accel);
    m_params.decel = MetersToUnits(m_params.decel);
}

void Monster::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateY(m_charInfo->m_rotation.y);
    m_model->SetMatrix(&matrix);
}

void Monster::OnControl(int kind) {
    switch (kind) {
    case 0: /* START */
        if (m_state == 0) {
            m_model->SetupMotion(0);
            m_model->RequestMotion(0, 1);
            m_model->Show();
            m_particleCtrl->PlayRefExternal(1);
            UpdateModelMatrix();
            AudioManager::Instance()->Play(s_actionSound, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            m_started = 0;
            m_state = 1;
        }
        break;

    case 1: /* MISS */
        if (m_state == 2) {
            m_leadDistance -= s_missDistance;
            AudioManager::Instance()->Play(s_actionSound, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
        break;

    case 2: /* END */
        m_particleCtrl->Stop();
        AudioManager::Instance()->Play(s_actionSound, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        Finish();
        break;
    }
}

void Monster::OnAttack(AttackCallbackParam &param) {
    if (IsAttackedByPlayerOrNpc(param)) {
        boost::shared_ptr<CharaColliAttack> attack = param.field_0x0.lock();

        if (attack.get() != 0 && (attack->field_0x40 & 0x10)) {
            param.field_0x54 = 3;

            /* The attacker's pointer is released before the sound plays. */
            {
                boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock();
                AddScore(attacker, SCORE_PARK_MONSTER);
            }

            AudioManager::Instance()->Play(s_actionSound, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            Finish();
            return;
        }
    }

    param.field_0x54 = 5;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MIN_SPPED m/sec", 0, 0, 0, 30.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MAX_SPPED m/sec", 0, 0, 0, 50.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "ACCEL m/sec^2", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "DECEL m/sec^2", 0, 0, 0, 150.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo lbl_80528DEC = {
    "Monster", fn_801392A0, fn_8013929C, Monster::Create, 0, 0, 0xBC7, 1, 0, 10, s_paramInfo,
};
