/* The rings that the EggLastMech boss throws out in its FeverRing state
 * (EggLastMech::AIState::FeverRing), and their generator (classes described in
 * EggLastMechFeverRing.h). File name inferred from the classes.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The draw callback is a boost::function object built with
 * boost::bind(&EggLastMechFeverRing::OnDraw, this, _1); its manager, invoker and copy functions
 * come from the boost headers. */
#include "Game/Boss/EggLastMech/EggLastMechFeverRing.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/Common/CommonGadgetFile.h"
#include "Game/Math/FrameRotationAxes.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Gadget/GadgetCommand.h"
#include "Game/Gadget/Common/ScatteringRing.h"
#include "Game/GameState/GameState.h"
#include "Game/System/CLIGHT.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Math/Random.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include <math.h>

namespace EggLastMechFeverRing {

/* What GiveRing needs (name inferred): whether the ring has been given to a character.
 * Matching workaround: the constructor is an inferred inline member, of which no copy is known.
 * Like ScatteringRing's IsTouched, whose context has one, IsTouched stays a call in Update (USA
 * (GUPE8P) 0x80357D80), which the compiler does only to a function that contains a call that could
 * be expanded as well. Revisit when a release with a copy turns up. */
struct HitContext {
    HitContext() : hit(false) {}

    /* 0x0 */ bool hit;
};
CHECK_SIZEOF(HitContext, 0x1);

/* Gives the ring to a player or NPC that touches it and takes items (name inferred), once per call
 * of IsTouched: gives the character one ring (SendGetItemCommand), passes the character to AddScore
 * with SCORE_RING and sets the hit flag. */
static void GiveRing(boost::shared_ptr<CharInfo> hit, void *arg) {
    HitContext *context = static_cast<HitContext *>(arg);

    if (hit->CanGetItem() && context && !context->hit) {
        SendGetItemCommand(hit, ITEM_RING, 1, false);
        AddScore(hit, SCORE_RING);
        context->hit = true;
    }
}

const char *EggLastMechFeverRing::s_name = "EggLastMechFeverRing";

EggLastMechFeverRing::EggLastMechFeverRing(Task *parent, const FeverRingState &param)
    : Task(parent) {
    m_name = s_name;
    m_param = param;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_RING, CharInfo::CATEGORY_GADGET);
    m_layer = CreateNamedRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Opeq),
                                "EggLastMechFeverRing");
    m_layer->m_drawCallback =
        RenderDrawCallback(boost::bind(&EggLastMechFeverRing::OnDraw, this, _1));
    m_colli = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_param.position, g_ringRadius, 0x40000, CULLING_GROUP_TRIGGER, 0, g_noOwner, g_zeroVector);
    m_flags.Set(FLAG_COLLECTABLE);
}

EggLastMechFeverRing::~EggLastMechFeverRing() {
    if (m_colli) {
        CharaColliManagerSingleton::Instance()->Release(&m_colli);
    }
}

void EggLastMechFeverRing::Update(float dt) {
    if (m_flags.Test(FLAG_COLLECTABLE) && m_colli != 0) {
        SonicteamUSA::System::Collision::CollisionResultList *hits = m_colli->GetHits();

        if (hits && hits->Size() > 0) {
            ColliDetectArgs args;

            args.m_hits = hits;
            args.m_model = 0;

            if (IsTouched(args)) {
                AudioManager::Instance()->PlayRing();
                PlayCommonEffect(&m_param.position, COMMON_EFFECT_RING_GET);
                Finish();
                return;
            }
        }
    }

    if (m_flags.Test(FLAG_BLINKING)) {
        if (m_flags.Test(FLAG_HIDDEN)) {
            m_flags.Reset(FLAG_HIDDEN);
        } else {
            m_flags.Set(FLAG_HIDDEN);
        }
    } else if (m_param.time <= g_ringBlinkTime) {
        m_flags.Set(FLAG_BLINKING);
    }

    m_param.time -= dt;

    if (m_param.time < 0.0f) {
        Finish();
        return;
    }

    Vector3 horizontal(m_param.velocity);

    horizontal.y = 0.0f;
    IntegrateMotion(&m_param.position, &horizontal, &g_zeroVector, 0.3f, dt);

    Vector3 vertical(g_zeroVector);

    vertical.y = m_param.velocity.y;

    Vector3 gravity(0.0f, -100.0f, 0.0f);

    IntegrateMotion(&m_param.position, &vertical, &gravity, 0.0f, dt);
    m_param.velocity = horizontal + vertical;

    if (m_param.position.y < m_param.floor && m_param.velocity.y < 0.0f) {
        m_param.position.y = m_param.floor;

        float damping = 1.0f / (float)pow(2.7182818f, 0.9f * dt);

        m_param.velocity.x *= damping;
        m_param.velocity.y *= -0.45f;
        m_param.velocity.z *= damping;
    }

    m_param.rotation.y += DegreesToRadians(dt * (g_ringTurnPerFrame * g_framesPerSecond));

    if (m_colli) {
        m_colli->SetPosition(m_param.position);
    }
}

bool EggLastMechFeverRing::IsTouched(ColliDetectArgs &args) {
    HitContext context;

    ForEachPlayerOrNpcHit(args, GiveRing, &context);
    return context.hit;
}

void EggLastMechFeverRing::OnDraw(RednerDrawArgs &args) {
    if (m_flags.Test(FLAG_HIDDEN)) {
        return;
    }

    RwSphere sphere;

    sphere.radius = g_ringRadius;
    CLIGHT::Instance()->SetCurrentNum(5);
    CLIGHT::Instance()->SetLightCurrent();

    if (m_param.clump) {
        sphere.center.x = m_param.position.x;
        sphere.center.y = m_param.position.y;
        sphere.center.z = m_param.position.z;

        if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, &sphere)) {
            RwFrame *frame = static_cast<RwFrame *>(m_param.clump->object.parent);

            RotateY(frame, rwCOMBINEREPLACE, m_param.rotation.y);
            RwFrameTranslate(frame, &sphere.center, rwCOMBINEPOSTCONCAT);
            RpClumpRender(m_param.clump);
        }
    }

    CLIGHT::Instance()->SetLightDefault();
}

EggLastMechFeverRingGenerator::EggLastMechFeverRingGenerator(
    Task *parent, const EggLastMechFeverRingParams &params)
    : Task(parent), m_params(params) {
    m_name = "EggLastMechFeverRingGenerator";

    if (params.ringCount <= 0) {
        m_params.ringCount = g_defaultRingCount;
    }

    m_ringsLeft = m_params.ringCount;
    m_interval = 0.03f;
    m_wavesLeft = 3;
    m_delay = 0.0f;
    m_playSound = true;
}

void EggLastMechFeverRingGenerator::ThrowRing() {
    Vector3 velocity;
    float outward = 30.0f * RandomRange(0.3f, 1.0f);
    float upward = 80.0f * RandomRange(1.5f, 2.0f);
    Vector3 speed(0.0f, upward, outward);
    float yaw = DegreesToRadians(360.0f * RandomFloat());
    Matrix34 matrix;

    matrix = g_identityMatrix;

    RpClump *clump = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET, CommonGadgetFile::RING_DFF));

    matrix.SetIdentity();
    matrix.RotateY(DegreesToRadians(360.0f * RandomFloat()));
    matrix.RotateY(yaw);

    velocity = matrix * speed;

    FeverRingState param;

    param.position = m_params.position;
    param.velocity = velocity;
    param.rotation.Clear();
    param.field_0x24 = 0.0f;
    param.time = 9.0f;
    param.floor = g_ringRadius;

    if (g_gameState.currentStage.stage == Stage::BossEggmanRobbo_0615) {
        param.floor += 20.0f;
    }

    param.clump = clump;
    new EggLastMechFeverRing(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), param);
}

void EggLastMechFeverRingGenerator::Update(float dt) {
    if ((m_delay -= dt) > 0.0f) {
        return;
    }

    m_delay = 0.0f;

    if (m_playSound) {
        m_playSound = false;
        AudioManager::Instance()->Play(SE_SY12_LOSTRINGS, &m_params.position, 0,
                                       SE_OPTION_POSITION);
    }

    int count = 0;

    if ((m_interval -= dt) < 0.0f) {
        /* One ring for each interval that has passed. */
        count = 1;

        for (;;) {
            if ((m_interval += 0.03f) >= 0.0f) {
                break;
            }

            count++;
        }

        m_interval = 0.03f;
    }

    if (m_ringsLeft < count) {
        count = m_ringsLeft;
    }

    for (int i = 0; i < count; i++) {
        ThrowRing();
        m_ringsLeft--;
    }

    if (m_ringsLeft <= 0) {
        if (--m_wavesLeft != 0) {
            m_delay = 0.3f;
            m_playSound = true;
            m_ringsLeft = m_params.ringCount;
            m_interval = 0.03f;
        } else {
            Finish();
        }
    }
}

void CreateFeverRingGenerator(const EggLastMechFeverRingParams *params) {
    new EggLastMechFeverRingGenerator(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget),
                                      *params);
}

} // namespace EggLastMechFeverRing
