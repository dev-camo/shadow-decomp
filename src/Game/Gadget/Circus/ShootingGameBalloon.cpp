/* The PARK_BALLOON gadget: ShootingGame::BalloonGenerator and the ShootingGame::Balloon objects it
 * creates (class names from RTTI), with the RandomSampling instances that choose their kinds and
 * angles. File name inferred from the classes and the gadget's resource file. Method names marked
 * "(name inferred)" in the header are not original. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first).
 *
 * The generator's command handler and the balloon's damage callback are boost::function objects
 * built with boost::bind(&BalloonGenerator::OnCommand, this, _1) and
 * boost::bind(&Balloon::OnDamage, this, _1); their manager, invoker and copy functions come from
 * the boost headers. */
#include "Game/Gadget/Circus/ShootingGameBalloon.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetStageData.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Gadget/Circus/ShootingGameManagerTask.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Stage/StageEffectId.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <cstdio>

using ShootingGame::Balloon;
using ShootingGame::BalloonGenerator;
using ShootingGame::BalloonParam;
using ShootingGame::GameEntry;
using ShootingGame::ManagerTask;
using ShootingGame::RandomSampling;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
namespace Kind = ShootingGame::Kind;

/* The effect that a burst balloon starts (the id passed to PlayStageEffect), by kind. In the set
 * files the fourth kind is alone in stages 300 and 310, and the others are in stage 302. */
static int s_effects[4] = {
    STAGE_EFFECT_BALLOON_YELLOW,
    STAGE_EFFECT_BALLOON_PURPLE,
    STAGE_EFFECT_BALLOON_RED,
    STAGE_EFFECT_GHOST_EXP,
};

const char *Balloon::s_name = "ShootingGame::Balloon";
const char *BalloonGenerator::s_name = "ShootingGame::BalloonGenerator";

Balloon::Balloon(Task *parent, const BalloonParam &param) : Task(parent) {
    m_name = s_name;
    m_param = param;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_PARK_BALLOON, CharInfo::CATEGORY_GADGET, "ParkBalloon");
    m_charInfo->m_position = m_param.m_position;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "SHOOTINGGAMEBALLOON.BIN");
    m_model->CreateModel(m_param.m_kind, 0);
    m_model->EnableCollisionSetting(m_param.m_kind, boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(m_param.m_kind);

    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&Balloon::OnDamage, this, _1));
    }

    m_target = Target::Create(Target::Status::Homing | Target::Status::Weapon);
    m_state = STATE_START;
    UpdateModelMatrix();
}

Balloon::~Balloon() {
    Target::Release(m_target);
}

void Balloon::Update(float dt) {
    switch (m_state) {
    case STATE_START:
        m_state = STATE_RISING;
        break;

    case STATE_RISING:
        m_charInfo->m_position.y += 30.0f * m_param.m_speed * dt;

        if (m_charInfo->m_position.y - m_param.m_position.y > m_param.m_height) {
            m_state = STATE_FINISHED;
        }
        break;

    case STATE_BURST: {
        int id = m_param.m_id;

        switch (m_param.m_kind) {
        case Kind::Normal:
            ManagerTask::s_table->AddCount(id, 1);
            break;
        case Kind::Egg:
            ManagerTask::s_table->AddCount(id, -2);
            break;
        case Kind::Bonus:
            ManagerTask::s_table->AddCount(id, 2);
            break;
        case Kind::Ghost:
            break;
        }

        if (!m_param.m_generator.expired()) {
            boost::shared_ptr<GadgetCharInfo> generator = m_param.m_generator.lock();

            generator->ReceiveCommand(new DeadCommand(4));
        }

        Vector3 position = m_charInfo->m_position;

        Vector3 up(0.0f, 1.0f, 0.0f);
        PlayStageEffect(&position, &up, s_effects[m_param.m_kind]);

        if (m_param.m_kind == Kind::Normal || m_param.m_kind == Kind::Bonus) {
            AudioManager::Instance()->Play(SE_Z4051_BRKBALLOON, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        } else if (m_param.m_kind == Kind::Egg) {
            AudioManager::Instance()->Play(SE_Z4051_BRKBALLOON, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            AudioManager::Instance()->Play(SE_SY05_CANT, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        } else {
            AudioManager::Instance()->Play(SE_Z4052_GHOST1, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
            AudioManager::Instance()->Play(SE_Z4053_GHOST2, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }

        m_state = STATE_FINISHED;
        break;
    }

    case STATE_FINISHED:
        Finish();
        break;
    }

    UpdateModelMatrix();
}

void Balloon::UpdateModelMatrix() {
    Matrix34 matrix;

    m_charInfo->GetMatrix(&matrix);
    m_model->SetMatrix(&matrix);

    if (m_target) {
        Vector3 position = m_charInfo->m_position;
        position.y += 10.0f;
        m_target->SetPosition(position);
    }
}

void Balloon::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_RISING) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if (attack->m_kindFlags & ATTACK_KIND_JUMP) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }
        }

        param.m_result = ATTACK_RESULT_DESTROYED;
        m_state = STATE_BURST;
    } else {
        param.m_result = ATTACK_RESULT_BLOCKED;
    }
}

void Balloon::Create(const BalloonParam &param) {
    new Balloon(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), param);
}

BalloonGenerator::BalloonGenerator(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_PARK_BALLOON_GENERATOR,
                                      CharInfo::CATEGORY_GADGET, "ParkBalloonGen");
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&BalloonGenerator::OnCommand, this, _1));
    ReadOwner(owner);
}

BalloonGenerator::~BalloonGenerator() {}

void BalloonGenerator::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_START:
        if (m_params.id > 0) {
            m_state = STATE_WAITING;
        } else {
            m_state = STATE_ACTIVE;
        }
        break;

    case STATE_WAITING:
        if (ManagerTask::s_table->IsState(m_params.id, GameEntry::STATE_STARTED)) {
            m_state = STATE_ACTIVE;
        }
        break;

    case STATE_ACTIVE:
        m_timer -= dt;

        if (m_timer < 0.0f) {
            m_timer = m_params.sec;
            Generate(m_params.num);
        }

        if (m_params.id > 0) {
            if (ManagerTask::s_table->IsState(m_params.id, GameEntry::STATE_FINISHED)) {
                m_state = STATE_FINISHED;
            }
        } else if (m_burstCount >= m_params.maxNum) {
            m_state = STATE_FINISHED;
        }
        break;

    case STATE_FINISHED:
        Deactivate();
        Finish();
        break;
    }
}

void BalloonGenerator::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);

    Angle3 rotation;
    rotation.x = 90.0f * (g_pi / 180.0f);

    float halfHeight = 0.5f * m_params.height;

    Vector3 center = m_charInfo->m_position;
    center.y += halfHeight;
    DrawDebugCylinder(center, halfHeight, m_params.radius, rotation, ROTATE_ORDER_XYZ);
}

void BalloonGenerator::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_state = STATE_START;
    m_timer = m_params.sec;
    m_burstCount = 0;
    m_roundCount = 0;
}

void BalloonGenerator::Generate(int count) {
    boost::shared_ptr<RandomSampling<Kind::__Kind> > kinds =
        boost::shared_ptr<RandomSampling<Kind::__Kind> >(new RandomSampling<Kind::__Kind>(count));
    boost::shared_ptr<RandomSampling<float> > angles =
        boost::shared_ptr<RandomSampling<float> >(new RandomSampling<float>(count));

    int countNormal = m_params.rate >> 24;
    int countBonus = (m_params.rate >> 16) & 0xFF;
    int countEgg = (m_params.rate >> 8) & 0xFF;
    int countGhost = m_params.rate & 0xFF;

    for (int i = 0; i < countNormal; i++) {
        kinds->Add(Kind::Normal);
    }
    for (int i = 0; i < countBonus; i++) {
        kinds->Add(Kind::Bonus);
    }
    for (int i = 0; i < countEgg; i++) {
        kinds->Add(Kind::Egg);
    }
    for (int i = 0; i < countGhost; i++) {
        kinds->Add(Kind::Ghost);
    }

    int angleCount = count + 6;
    int roundIndex = m_roundCount++;
    float step = 360.0f / angleCount * (g_pi / 180.0f);
    float offset = 13.0f * roundIndex * (g_pi / 180.0f);

    for (int i = 0; i < angleCount; i++) {
        angles->Add(step * i + offset);
    }
    angles->Shuffle();

    for (int i = 0; i < count; i++) {
        Matrix34 matrix;
        Vector3 position(0.0f, 0.0f, m_params.radius);

        matrix.SetIdentity();
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(angles->Pop());
        position = matrix * position;

        BalloonParam param;

        param.m_position = position;
        param.m_height = m_params.height;

        float speedRange = m_params.maxSpeed - m_params.minSpeed;
        param.m_speed = speedRange * RandomFloatInclusive() + m_params.minSpeed;

        if (m_params.id > 0) {
            param.m_id = m_params.id;
        }

        param.m_kind = kinds->Pop();
        param.m_generator = m_charInfo;
        Balloon::Create(param);
    }
}

void BalloonGenerator::OnCommand(CharCommand &command) {
    if (command.m_type == CharCommand::TYPE_DEAD) {
        m_burstCount++;
    }
}

void BalloonGenerator::Initialize() {
    RequestResource("SHOOTINGGAMEBALLOON.BIN", REQUEST_BIN);
    ManagerTask::Init();
}

void BalloonGenerator::Finalize() {
    ManagerTask::Release();
}

void BalloonGenerator::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new BalloonGenerator(parent, owner);
}

/* The labels of the values of the "Id" parameter. */
static const char *s_idLabels[2] = {"Id Off", "Id On"};

/* The label callback of the "Rate" and "Id" parameters, entries 6 and 8 of the table below (name
 * inferred): the four counts of Rate, or whether an Id is set. */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    static char s_buffer[64];
    /* A function-local static pointer, initialised on the first call: the object has its .sbss
     * pointer and guard flag. */
    static const char *s_format = "B:N:E:G = %2d:%2d:%2d:%2d";

    if (cursor->m_index == 6) {
        u32 rate = cursor->m_value;

        /* Each count is one byte of rate (0 to 255), so %2d prints these unsigned values
         * exactly. */
        sprintf(s_buffer, s_format, rate >> 24, (rate >> 16) & 0xFF, (rate >> 8) & 0xFF,
                rate & 0xFF);
        return s_buffer;
    }

    if (cursor->m_index == 8) {
        if (cursor->m_value == 0) {
            return s_idLabels[0];
        }

        return s_idLabels[1];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "Height", 0, 0, 0, 10.0f, 0.0f, 3600.0f, GetParamName, 0},
    {PARAM_SINGLE, "Radius", 0, 0, 0, 10.0f, 0.0f, 3600.0f, GetParamName, 0},
    {PARAM_SINGLE, "MinSpeed", 0, 0, 0, 0.1f, 0.0f, 3600.0f, GetParamName, 0},
    {PARAM_SINGLE, "MaxSpeed", 0, 0, 0, 1.0f, 0.0f, 3600.0f, GetParamName, 0},
    {PARAM_SINT32, "Num", 1, 1, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "MaxNum", 1, 1, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    /* The default counts B:N:E:G = 4:4:1:1. */
    {PARAM_HEX, "Rate", 0x04040101, 0, 0x7FFFFFFF, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "Sec", 0, 0, 0, 5.0f, 0.0f, 3600.0f, GetParamName, 0},
    {PARAM_SINT32, "Id", 0, 0, 255, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_shootingGameBalloonGadgetTypeInfo = {
    "PARK_BALLOON",
    BalloonGenerator::Initialize,
    BalloonGenerator::Finalize,
    BalloonGenerator::Create,
    0,
    0,
    0xC82,
    1,
    0,
    10,
    s_paramInfo,
};

/* RandomSampling's layout, checked at the end of the file: a check before its uses instantiates the
 * class earlier and changes where the compiler emits its weak members. */
CHECK_SIZEOF(ShootingGame::RandomSampling<float>, 0xC);
CHECK_SIZEOF(ShootingGame::RandomSampling<ShootingGame::Kind::__Kind>, 0xC);
