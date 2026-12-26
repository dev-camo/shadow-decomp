/* The rings that the EggLastMech boss throws out in its FeverRing state
 * (EggLastMech::AIState::FeverRing), and their generator (classes described in
 * Game/EggLastMechFeverRing.h). File name inferred from the classes.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The draw callback is a boost::function object built with
 * boost::bind(&EggLastMechFeverRing::OnDraw, this, _1); its manager, invoker and copy functions
 * come from the boost headers. */
#include "Game/EggLastMechFeverRing.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/FrameRotationAxes.h"
#include "Game/GadgetCharCollision.h"
#include "Game/GadgetCommand.h"
#include "Game/ScatteringRing.h"
#include "Game/GameState.h"
#include "Game/CLIGHT.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include <math.h>

namespace EggLastMechFeverRing {

/* What the hit callback needs to know (placeholder name): whether a call of the callback got as far
 * as fn_8015F6EC.
 * Matching workaround: the constructor is an inferred inline member, of which no copy is known.
 * Like ScatteringRing's IsTouched, whose context has one, IsTouched stays a call in Update (USA
 * (GUPE8P) 0x80357D80), which the compiler does only to a function that contains a call that could
 * be expanded as well. Revisit when a release with a copy turns up. */
struct UnkHitContext_80357CC4 {
    UnkHitContext_80357CC4() : hit(false) {}

    /* 0x0 */ bool hit;
};
CHECK_SIZEOF(UnkHitContext_80357CC4, 0x1);

/* Hit callback (name inferred) that fn_8015B004 calls for each hit whose collision object and
 * character info still exist and whose character info's fn_80078B2C returns true. For a character
 * info whose fn_80078B34 also returns true, and only when a context was passed and its hit flag is
 * still clear (no earlier call for the same probe got there first), it passes the character info to
 * fn_8015F6EC with 0, 1 and 0 and to AddScore with SCORE_RING, and sets the hit flag. arg is the
 * hit context that IsTouched passes. */
static void OnRingHit(boost::shared_ptr<CharInfo> hit, void *arg) {
    UnkHitContext_80357CC4 *context = static_cast<UnkHitContext_80357CC4 *>(arg);

    if (hit->fn_80078B34() && context != 0 && !context->hit) {
        fn_8015F6EC(hit, 0, 1, 0);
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
    m_probe = WorldSingleton::Instance()->fn_800C7EA8(m_param.position, lbl_805F3CB0, 0x40000, 0xA,
                                                      0, lbl_805EE698, lbl_805E07A0);
    m_flags.Set(0);
}

EggLastMechFeverRing::~EggLastMechFeverRing() {
    if (m_probe.get() != 0) {
        WorldSingleton::Instance()->fn_800C78B0(&m_probe);
    }
}

void EggLastMechFeverRing::Update(float dt) {
    if (m_flags.Test(0) && m_probe.get() != 0) {
        SonicteamUSA::System::Collision::CollisionResultList *hits = m_probe->GetHits();

        if (hits != 0 && hits->Size() > 0) {
            ColliDetectArgs args;

            args.m_hits = hits;
            args.field_0x4 = 0;

            if (IsTouched(args)) {
                AudioManager::Instance()->PlayRing();
                fn_8015D794(&m_param.position, 0x8A);
                Finish();
                return;
            }
        }
    }

    if (m_flags.Test(1)) {
        if (m_flags.Test(2)) {
            m_flags.Reset(2);
        } else {
            m_flags.Set(2);
        }
    } else if (m_param.time <= lbl_805F3CB8) {
        m_flags.Set(1);
    }

    m_param.time -= dt;

    if (m_param.time < 0.0f) {
        Finish();
        return;
    }

    Vector3 horizontal(m_param.velocity);

    horizontal.y = 0.0f;
    fn_804103E8(&m_param.position, &horizontal, &lbl_805E07A0, 0.3f, dt);

    Vector3 vertical(lbl_805E07A0);

    vertical.y = m_param.velocity.y;

    Vector3 gravity(0.0f, -100.0f, 0.0f);

    fn_804103E8(&m_param.position, &vertical, &gravity, 0.0f, dt);
    m_param.velocity = horizontal + vertical;

    if (m_param.position.y < m_param.floor && m_param.velocity.y < 0.0f) {
        m_param.position.y = m_param.floor;

        float damping = 1.0f / (float)pow(2.7182818f, 0.9f * dt);

        m_param.velocity.x *= damping;
        m_param.velocity.y *= -0.45f;
        m_param.velocity.z *= damping;
    }

    m_param.rotation.y += DegreesToRadians(dt * (lbl_805F3CAC * lbl_805F3CB4));

    if (m_probe.get() != 0) {
        m_probe->SetPosition(m_param.position);
    }
}

bool EggLastMechFeverRing::IsTouched(ColliDetectArgs &args) {
    UnkHitContext_80357CC4 context;

    fn_8015B004(&args, OnRingHit, &context);
    return context.hit;
}

void EggLastMechFeverRing::OnDraw(RednerDrawArgs &args) {
    if (m_flags.Test(2)) {
        return;
    }

    RwSphere sphere;

    sphere.radius = lbl_805F3CB0;
    CLIGHT::Instance()->SetCurrentNum(5);
    CLIGHT::Instance()->SetLightCurrent();

    if (m_param.clump != 0) {
        sphere.center.x = m_param.position.x;
        sphere.center.y = m_param.position.y;
        sphere.center.z = m_param.position.z;

        if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, &sphere)) {
            RwFrame *frame = static_cast<RwFrame *>(m_param.clump->object.parent);

            fn_800E9CEC(frame, rwCOMBINEREPLACE, m_param.rotation.y);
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
        m_params.ringCount = lbl_805F3CA8;
    }

    m_ringsLeft = m_params.ringCount;
    m_interval = 0.03f;
    m_wavesLeft = 3;
    m_delay = 0.0f;
    m_playSound = true;
}

void EggLastMechFeverRingGenerator::ThrowRing() {
    /* Matching workaround: velocity is declared before speed, which gives the original's frame
     * (speed at 0x14, velocity at 0x20), as in ScatteringRing::Create; declared where it is
     * first assigned, the two swap places. Revisit if the original form of these locals is
     * identified. */
    Vector3 velocity;
    float outward = 30.0f * fn_8040EC80(0.3f, 1.0f);
    float upward = 80.0f * fn_8040EC80(1.5f, 2.0f);
    Vector3 speed(0.0f, upward, outward);
    float yaw = DegreesToRadians(360.0f * fn_8040EE90());
    Matrix34 matrix;

    matrix = lbl_805E0720;

    RpClump *clump =
        static_cast<RpClump *>(ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET, 0x7C));

    matrix.SetIdentity();
    matrix.RotateY(DegreesToRadians(360.0f * fn_8040EE90()));
    matrix.RotateY(yaw);

    velocity = matrix * speed;

    FeverRingState param;

    param.position = m_params.position;
    param.velocity = velocity;
    fn_8040E970(&param.rotation);
    param.field_0x24 = 0.0f;
    param.time = 9.0f;
    param.floor = lbl_805F3CB0;

    if (g_gameState.currentStage.stageIndex == 0x28) {
        param.floor += 20.0f;
    }

    param.clump = clump;
    new EggLastMechFeverRing(TaskManager::Instance()->GetTaskRoot(11), param);
}

void EggLastMechFeverRingGenerator::Update(float dt) {
    if ((m_delay -= dt) > 0.0f) {
        return;
    }

    m_delay = 0.0f;

    if (m_playSound) {
        m_playSound = false;
        AudioManager::Instance()->Play(0xE00C, &m_params.position, 0, SE_OPTION_POSITION);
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
    new EggLastMechFeverRingGenerator(TaskManager::Instance()->GetTaskRoot(11), *params);
}

} // namespace EggLastMechFeverRing
