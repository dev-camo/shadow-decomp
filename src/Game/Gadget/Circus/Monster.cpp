/* The Monster gadget (class and behaviour described in Monster.h) and the methods of its
 * MonsterCharInfo. File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/Circus/Monster.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CharInfoTable.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Gadget/Circus/MonsterControl.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionEventId.h"
#include "Game/Math/NearZero.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>

using SonicteamUSA::System::PathCtrl;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The half extents of the collision box, 6 by 6 by 0.5 metres. */
static const Vector3 s_colliHalfExtents(MetersToUnits(6.0f), MetersToUnits(6.0f),
                                        MetersToUnits(0.5f));
/* The centre of the collision box relative to the monster: 5 metres down and 6 metres along
 * negative z, towards the character (see UpdateBody). */
static const Vector3 s_colliCenter(0.0f, MetersToUnits(-5.0f), MetersToUnits(-6.0f));
/* The absolute z of s_colliCenter (60), which UpdateBody subtracts from the character's
 * distance. */
static const float s_colliCenterDepth = std::fabs(s_colliCenter.z);
/* The initial m_leadDistance (15 metres) and the amount that a MISS takes off it (7.5 metres). */
static const float s_leadDistance = MetersToUnits(15.0f);
static const float s_missDistance = MetersToUnits(7.5f);
/* For a movement speed v, UpdateBody requests the motion frame speed v / (60 * (this / 80)); this
 * is 50 metres a second. */
static const float s_motionSpeedBase = MetersToUnits(50.0f);

/* The sound that the three kinds of MonsterControl and a finishing attack play. */
static const u16 s_actionSound = SE_Z4079_SCREAM;

const char *Monster::s_name = "Monster";

MonsterCharInfo::MonsterCharInfo(Id id, Monster *monster)
    : GadgetCharInfo(id), m_monster(monster) {}

MonsterCharInfo::~MonsterCharInfo() {}

void MonsterCharInfo::OnControl(MonsterControlParams::Kind kind, MonsterControl *control) {
    m_monster->OnControl(kind);
    control->DisableCollision();
}

Monster::Monster(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_state(STATE_WAITING), m_leadDistance(s_leadDistance),
      m_started(false) {
    m_name = s_name;

    m_path = boost::shared_ptr<PathCtrl>(new PathCtrl);
    PathManager::Instance()->SelectPathByNumber(m_path.get(), 0x22);
    m_path->MoveToStart();

    m_charInfo =
        boost::shared_ptr<MonsterCharInfo>(new MonsterCharInfo(CharInfo::ID_MONSTER, this));
    m_charInfo->SetCategory(CharInfo::CATEGORY_GADGET);
    m_charInfo->m_rotateOrder = ROTATE_ORDER_YXZ;

    m_charInfo->m_position = m_path->GetPosition();
    m_charInfo->m_rotation = m_path->GetRotation(true, PATH_DIRECTION_FORWARD);
    m_charInfo->m_velocity.Clear();
    CharInfoTableSingleton::Instance()->Add(m_charInfo);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "MONSTER.BIN");
    m_model->CreateModel(0, 0);

    m_colli = CharaColliManagerSingleton::Instance()->CreateBox(
        m_charInfo, s_colliHalfExtents, 0x10120, CULLING_GROUP_ENEMY_ATTACK, 0, s_colliCenter,
        g_zeroRotation, ROTATE_ORDER_XYZ);

    {
        boost::shared_ptr<CharaColliAttack> attack =
            CharaColliManagerSingleton::Instance()->CreateAttack(m_colli).lock();

        if (attack) {
            attack->SetDamageCallback(ATTACK_LEVEL_1,
                                      AttackCallback(boost::bind(&Monster::OnDamage, this, _1)));
            attack->m_damageEnabled = false;
        }

        m_colli->Disable(-1);
    }

    ReadOwner(owner);

    m_particleCtrl = CreateGadgetParticleCtrl();

    WeakGadgetParticleCtrl weakParticleCtrl;
    weakParticleCtrl.ptr = m_particleCtrl;
    m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
}

Monster::~Monster() {
    CharInfoTableSingleton::Instance()->Remove(m_charInfo);
}

void Monster::Initialize() {
    RequestResource("MONSTER.BIN", REQUEST_BIN);
}

void Monster::Finalize() {}

void Monster::Create(SetAdapter *owner) {
    new Monster(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void Monster::UpdateBody(float dt) {
    if (!m_path) {
        return;
    }

    if (!m_path->IsValid()) {
        return;
    }

    switch (m_state) {
    case STATE_STARTING:
        if (m_started) {
            /* Flag 3 of the motion's player 0 (MOTION_PLAYER_ENDED, read only); taken here as the
             * end of the start motion (inferred). */
            if (stMtnControlWorkFlag(m_model->GetMotionPlayWork(0).lock().get(), 0, 3,
                                     ST_MTN_FLAG_CTRL_READ)) {
                m_colli->Enable(-1);

                boost::shared_ptr<CharaColliAttack> attack =
                    CharaColliManagerSingleton::Instance()->GetAttack(m_colli).lock();

                if (attack) {
                    attack->m_attackEnabled = true;
                    attack->m_damageEnabled = true;
                }

                m_model->RequestMotion(0, MOTION_WALK);
                m_state = STATE_WALKING;
            }
        } else {
            m_started = true;
        }
        break;

    case STATE_WALKING: {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.Invert();

        boost::shared_ptr<CharInfo> character =
            PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

        if (character) {
            Vector3 local = matrix * character->m_position;
            Vector3 position;

            /* The character's distance along the monster's negative z axis, beyond the depth of
             * s_colliCenter (the position is taken into the model's space by the inverted
             * matrix). */
            float distance = -local.z - s_colliCenterDepth;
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

            PathManager::Instance()->AdvanceAlongPath(m_path.get(), step, PATH_DIRECTION_FORWARD,
                                                      &position, &m_charInfo->m_rotation, true);
            m_charInfo->m_velocity = position - m_charInfo->m_position;
            m_charInfo->m_position = position;

            boost::shared_ptr<_stMtnPlayWork> control = m_model->GetMotionPlayWork(0).lock();

            if (control) {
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

    if (m_state == STATE_WALKING) {
        boost::shared_ptr<_stMtnPlayWork> motion = m_model->GetMotionPlayWork(0).lock();

        if (motion) {
            _stMtnPlayWork *control = motion.get();
            unsigned short eventId;
            void *payload;

            while (stMtnGetEvent(control, 0, &eventId, &payload, 0)) {
                if (eventId == MOTION_EVENT_ATTRIBUTE) {
                    m_particleCtrl->Play(*static_cast<int *>(payload));
                } else if (eventId == MOTION_EVENT_SOUND_FRAME) {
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
    m_colli->DrawDebug();
    ReadOwner(owner);
}

bool Monster::IsFinished() {
    if (m_owner) {
        if (m_owner->MustFinish()) {
            Finish();
            return true;
        }

        if (m_state == STATE_WAITING) {
            if (m_owner->IsOutOfRange()) {
                Finish();
                return true;
            }
        } else {
            boost::shared_ptr<CharInfo> character =
                PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

            if (character) {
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

void Monster::OnControl(MonsterControlParams::Kind kind) {
    switch (kind) {
    case MonsterControlParams::KIND_START:
        if (m_state == STATE_WAITING) {
            m_model->SetupMotion(0);
            m_model->RequestMotion(0, MOTION_START);
            m_model->Show();
            m_particleCtrl->PlayRefExternal(1);
            UpdateModelMatrix();
            AudioManager::Instance()->Play(s_actionSound, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            m_started = false;
            m_state = STATE_STARTING;
        }
        break;

    case MonsterControlParams::KIND_MISS:
        if (m_state == STATE_WALKING) {
            m_leadDistance -= s_missDistance;
            AudioManager::Instance()->Play(s_actionSound, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
        break;

    case MonsterControlParams::KIND_END:
        m_particleCtrl->Stop();
        AudioManager::Instance()->Play(s_actionSound, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        Finish();
        break;
    }
}

void Monster::OnDamage(AttackCallbackParam &param) {
    if (IsAttackedByPlayerOrNpc(param)) {
        boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock();

        if (attack && (attack->m_kindFlags & ATTACK_KIND_CHAOS_BLAST)) {
            param.m_result = ATTACK_RESULT_DESTROYED;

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

    param.m_result = ATTACK_RESULT_BLOCKED;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MIN_SPPED m/sec", 0, 0, 0, 30.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MAX_SPPED m/sec", 0, 0, 0, 50.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "ACCEL m/sec^2", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "DECEL m/sec^2", 0, 0, 0, 150.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_monsterGadgetTypeInfo = {
    "Monster", Monster::Initialize, Monster::Finalize, Monster::Create, 0, 0, 0xBC7, 1, 0,
    10,        s_paramInfo,
};
