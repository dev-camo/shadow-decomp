/* Gong::Gong (class name from RTTI; the gadget's descriptor is "GONG"): a gadget with three models
 * of GONG.BIN. A character that hits model 2 is launched straight up; the first such hit also sends
 * it the command for 50 rings and shows that number (Gong::CSD::GongCSD). A character that hits
 * model 1 is launched along the gadget's up direction with a speed that depends on its own speed
 * and on its distance from the gadget (behaviour inferred). File name inferred from the class.
 * Method and member names are inferred. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
/* The unit's .rodata starts with what these headers produce, in this order: the type names of
 * TNumEdit.h, the zero templates of ToRwV3d.h (USA (GUPE8P) 0x804BF4C4), which
 * CharaColliBaseCharInfo.h includes through RangeBase.h, the type names of the latter and the zero
 * template of EffectLauncher.h (0x804BF550).
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit the type
 * names, and EffectLauncher.h is included only for its zero template. Revisit when the original
 * inline functions or their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/Gong.h"
#include "Game/Render.h"
/* Before the CSD headers: std::map has to be known first for the original order of the functions
 * that the two kinds of maps bring into this file. */
#include "Game/ResourceManager.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CharInfo.h"
#include "Game/EffectLauncher.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/CharCommonCommand.h"
#include "Game/PlayerCommand.h"
#include "Game/PlayerBehaviorLaunch.h"
#include "Game/GadgetCharCollision.h"
#include "Game/TCsdSystem.h"
#include "Game/GadgetUtility.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;

/* What LaunchFromModel1 and LaunchFromModel2 need to know about the gadget (name inferred): the
 * handle that remembers the characters already dealt with, the gadget's character info, its
 * parameters, the point the characters are launched from, copies of its hit count and flags, and,
 * as output, whether anybody was launched. */
struct GongHitContext {
    GongHitContext() : m_params(0), m_hitCount(0), m_flags(0), m_hit(false) {}

    /* 0x00 */ boost::shared_ptr<GadgetUtility::Watcher> m_watcher;
    /* 0x08 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x10 */ const Gong::GongParams *m_params;
    /* 0x14 */ Vector3 m_position;
    /* 0x20 */ s32 m_hitCount;
    /* 0x24 */ u32 m_flags;
    /* 0x28 */ bool m_hit;
};
CHECK_SIZEOF(GongHitContext, 0x2C);

static const char *s_modelFileName = "GONG.BIN";

const char *Gong::Gong::s_name = "Gong";

/* Launches a player that touches model 1 (name inferred), unless the player has been dealt with:
 * takes its control and launches it from 5 above the context's point along the gadget's up
 * direction. The speed is 560 once the model has hit before. Otherwise it is 670 times the ratio of
 * the character's speed (the length of its velocity) to the "speed" parameter, capped at 1, scaled
 * by 1 within a horizontal distance of 5 from the gadget, by 0.4 from a distance of 50 and by 0.4 +
 * (0.6 - distance / 50) in between (0.9 just beyond 5, falling towards 0 near 50), and raised to
 * 560 when below it. The comparisons leave a NaN unchanged: a zero character speed with a zero
 * "speed" parameter gives a NaN ratio and so a NaN speed. */
static void LaunchFromModel1(boost::shared_ptr<CharInfo> hit, void *arg) {
    GongHitContext *context = static_cast<GongHitContext *>(arg);
    boost::shared_ptr<GadgetCharInfo> gongInfo = context->m_charInfo.lock();

    if (gongInfo.get() == 0) {
        return;
    }

    if (context->m_watcher->Check(boost::weak_ptr<CharInfo>(hit))) {
        return;
    }

    hit->ReceiveCommand(new Player::IgnoreInputCommand(Player::IgnoreInputCommand::MODE_UNTIL_FALL,
                                                       Player::IgnoreInputCommand::KIND_INPUT));
    hit->ReceiveCommand(new ClrVelocityCommand(4));
    hit->ReceiveCommand(
        new Player::LaunchCommand(Player::Behavior::InitializeArgsLaunch::FLAG_ATTACK, 4));

    float speed;

    if (context->m_hitCount > 0) {
        speed = 560.0f;
    } else {
        float ratio = hit->m_velocity.Length() / context->m_params->speed;

        if (ratio >= 1.0f) {
            ratio = 1.0f;
        }

        Vector3 hitPosition = hit->m_position;
        hitPosition.y = 0.0f;
        Vector3 gongPosition = gongInfo->m_position;
        gongPosition.y = 0.0f;
        const Vector3 &difference = hitPosition - gongPosition;

        float distance = difference.Length();
        float scale;

        if (distance <= 5.0f) {
            scale = 1.0f;
        } else if (distance >= 50.0f) {
            scale = 0.4f;
        } else {
            scale = 0.4f + (0.6f - distance / 50.0f);
        }

        speed = scale * (670.0f * ratio);

        if (speed < 560.0f) {
            speed = 560.0f;
        }
    }

    Vector3 position = context->m_position;
    position.y += 5.0f;
    hit->ReceiveCommand(new SetPositionCommand(position, 4));

    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.RotateY(gongInfo->m_rotation.y);
    matrix.RotateX(gongInfo->m_rotation.x);
    matrix.RotateZ(gongInfo->m_rotation.z);

    Vector3 direction(0.0f, 1.0f, 0.0f);

    direction = matrix * direction;
    direction *= speed;
    hit->ReceiveCommand(new SetVelocityCommand(direction, 4));

    AudioManager::Instance()->Play(SE_SY15_SPRING, 0, 0);
    hit->ReceiveCommand(
        new Player::LaunchCommand(Player::Behavior::InitializeArgsLaunch::FLAG_ATTACK, 4));

    GadgetUtility::StartVibration(boost::weak_ptr<CharInfo>(hit), 5);
    context->m_hit = true;
}

/* Launches the first player or NPC that touches model 2 (name inferred): takes its control and
 * launches it straight up from the context's point. The first time (while FLAG_RINGS_GIVEN is
 * clear) it also sends the character the command for 50 rings (SendGetItemCommand) and starts a
 * GongCSD task. */
static void LaunchFromModel2(boost::shared_ptr<CharInfo> hit, void *arg) {
    GongHitContext *context = static_cast<GongHitContext *>(arg);

    if (context != 0 && !context->m_hit) {
        boost::shared_ptr<GadgetCharInfo> gongInfo = context->m_charInfo.lock();

        if (gongInfo.get() == 0) {
            return;
        }

        hit->ReceiveCommand(new Player::IgnoreInputCommand(
            Player::IgnoreInputCommand::MODE_UNTIL_FALL, Player::IgnoreInputCommand::KIND_INPUT));
        hit->ReceiveCommand(new ClrVelocityCommand(4));
        hit->ReceiveCommand(new SetPositionCommand(context->m_position, 4));

        Vector3 velocity(0.0f, 400.0f, 0.0f);

        hit->ReceiveCommand(new SetVelocityCommand(velocity, 4));
        hit->ReceiveCommand(
            new Player::LaunchCommand(Player::Behavior::InitializeArgsLaunch::FLAG_ATTACK, 4));

        AudioManager::Instance()->Play(SE_Z4062_GONG, 0, 0);

        if ((context->m_flags & Gong::Gong::FLAG_RINGS_GIVEN) == 0) {
            SendGetItemCommand(hit, ITEM_RING, 50, false);
            context->m_flags |= Gong::Gong::FLAG_RINGS_GIVEN;
            Gong::CSD::GongCSD::Create(Gong::CSD::GongCSD::MOTION_RING_50);
        }

        GadgetUtility::StartVibration(boost::weak_ptr<CharInfo>(hit), 1);
        context->m_hit = true;
    }
}

namespace Gong {

Gong::Gong(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_GONG, CharInfo::CATEGORY_GADGET, "Gong");
    ReadOwner(owner);

    m_model0 = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFileName);
    m_model0->CreateModel(0, 0);
    m_model0->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));

    m_model2 = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFileName);
    m_model2->CreateModel(2, 0);
    m_model2->EnableCollisionSetting(2, boost::weak_ptr<CharInfo>(m_charInfo));
    m_model2->m_collisionCallback =
        ColliDetectCallback(boost::bind(&Gong::OnModel2Collision, this, _1));
    m_model2->SetupMotion(1);
    m_model2->EnableMotionYMove();

    m_model1 = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFileName);
    m_model1->CreateModel(1, 0);
    m_model1->EnableCollisionSetting(1, boost::weak_ptr<CharInfo>(m_charInfo));
    m_model1->m_collisionCallback =
        ColliDetectCallback(boost::bind(&Gong::OnModel1Collision, this, _1));
    m_model1->SetupMotion(0);
    m_model1->EnableMotionYMove();

    UpdateModelMatrix();
    m_watcher = GadgetUtility::CreateWatcher();
}

Gong::~Gong() {
    GadgetUtility::ReleaseWatcher(m_watcher);
}

void Gong::UpdateBody(float dt) {
    if (m_watcher.get() != 0) {
        m_watcher->Update(dt);
    }

    if (m_model0.get() != 0) {
        m_model0->Update(dt);
    }

    if (m_model1.get() != 0) {
        m_model1->Update(dt);
    }

    if (m_model2.get() != 0) {
        m_model2->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_WAITING;
        break;

    case STATE_WAITING:
    case STATE_UNUSED_2:
    case STATE_UNUSED_3:
        break;
    }

    UpdateModelMatrix();
}

void Gong::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model0.get() != 0) {
        m_model0->DrawDebug();
    }

    if (m_model1.get() != 0) {
        m_model1->UpdateMotion();
        m_model1->DrawDebug();
    }

    if (m_model2.get() != 0) {
        m_model2->UpdateMotion();
        m_model2->DrawDebug();
    }
}

void Gong::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_state = STATE_START;
    m_hitCount = 0;
    m_flags = 0;
}

void Gong::UpdateModelMatrix() {
    if (m_model0.get() != 0 && m_model1.get() != 0 && m_model2.get() != 0) {
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        m_model0->SetMatrix(&matrix);
        m_model1->SetMatrix(&matrix);
        m_model2->SetMatrix(&matrix);
    }
}

void Gong::OnModel1Collision(ColliDetectArgs &args) {
    GongHitContext context;

    context.m_watcher = m_watcher;
    context.m_charInfo = m_charInfo;
    context.m_params = &m_params;
    context.m_position = m_charInfo->m_position;
    context.m_hitCount = m_hitCount;
    ForEachPlayerHit(args, LaunchFromModel1, &context);

    if (context.m_hit) {
        if (m_model1.get() != 0) {
            m_model1->RequestMotion(0);
        }

        m_hitCount++;
    }
}

void Gong::OnModel2Collision(ColliDetectArgs &args) {
    GongHitContext context;

    context.m_charInfo = m_charInfo;
    context.m_params = &m_params;
    context.m_flags = m_flags;
    context.m_position = m_charInfo->m_position;
    context.m_position.y += 300.0f;
    ForEachPlayerOrNpcHit(args, LaunchFromModel2, &context);

    if (context.m_hit) {
        if (m_model2.get() != 0) {
            m_model2->DisableCollisionCallbacks(1.0f);
            m_model2->RequestMotion(1);
        }

        if (context.m_flags & FLAG_RINGS_GIVEN) {
            m_flags |= FLAG_RINGS_GIVEN;
        }
    }
}

namespace CSD {

GongCSD::GongCSD(Task *parent, Motion motion) : Task(parent) {
    m_layer =
        CreateNamedRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite), "GongCSD");
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&GongCSD::OnDraw, this, _1));

    ResourceManager *resources = ResourceManager::Instance();
    const CProject *resource = static_cast<const CProject *>(
        resources->GetData(RESOURCE_STAGE_GADGET,
                           TCsdSystem::Instance()->GetProjectResourceName("PR0302RINGANM", true)));

    m_project = new CProject(*resource);
    m_project->CreateScene("Scene_0000", motion, 0);
    m_soundTimer = 0.0f;

    if (motion == MOTION_RING_MINUS_50 || motion == MOTION_NONE) {
        m_soundFlags.Reset(SOUND_FLAG_REPEAT);
    } else {
        m_soundFlags.Set(SOUND_FLAG_REPEAT);
    }
}

GongCSD::~GongCSD() {
    if (m_project != 0) {
        m_project->RemoveAllScenes();
        delete m_project;
        m_project = 0;
    }
}

/* Advances the project. When the scene's motion has reached its end the task finishes and plays
 * SE_Z4058_FANFARE3; until then, while SOUND_FLAG_REPEAT is set, SE_SY11_GETRING plays every 0.2
 * seconds (behaviour inferred). */
void GongCSD::Update(float dt) {
    if (m_project != 0) {
        m_project->Update(dt);

        RCPtr<CScene> scene = m_project->GetScene("Scene_0000");

        if (scene->GetLastFrame() > scene->GetMotionEnd() - 0.01f) {
            Finish();
            AudioManager::Instance()->Play(SE_Z4058_FANFARE3, 0, 0);
        } else if (m_soundFlags.Test(SOUND_FLAG_REPEAT)) {
            m_soundTimer -= dt;

            if (m_soundTimer <= 0.0f) {
                m_soundTimer = 0.2f;
                AudioManager::Instance()->Play(SE_SY11_GETRING, 0, 0);
            }
        }
    }
}

void GongCSD::OnDraw(RednerDrawArgs &args) {
    if (m_project != 0) {
        m_project->Draw();
    }
}

} // namespace CSD

} // namespace Gong

void Gong::CSD::GongCSD::Create(Motion motion) {
    if (motion != MOTION_NONE) {
        Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

        new GongCSD(parent, motion);
    }
}

void Gong::Gong::Initialize() {
    RequestResource("GONG.BIN", REQUEST_BIN);
    RequestResource(TCsdSystem::Instance()->GetProjectResourceName("PR0302RINGANM", true),
                    REQUEST_FILE);
}

void Gong::Gong::Finalize() {}

void Gong::Gong::Create(SetAdapter *owner) {
    new Gong(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "speed", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_gongGadgetTypeInfo = {
    "GONG",
    Gong::Gong::Initialize,
    Gong::Gong::Finalize,
    Gong::Gong::Create,
    0,
    0,
    0xC81,
    1,
    0,
    10,
    s_paramInfo,
};
