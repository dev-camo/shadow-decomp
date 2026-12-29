/* The scattered rings (class described in Game/ScatteringRing.h). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The command handler and the draw callback are boost::function objects built with
 * boost::bind(&ScatteringRing::method, this, _1); their manager, invoker and copy functions come
 * from the boost headers. */
/* The RTTI data of CharaColliBaseCharInfo.h comes before that of TNumEdit.h at the start of the
 * unit's .data, .sdata and .rodata, so CharaColliBaseCharInfo.h is included before TNumEdit.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetCommand.h"
#include "Game/TNumEdit.h"
#include "Game/ScatteringRing.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/CommonGadgetFile.h"
#include "Game/FrameRotationAxes.h"
#include "Game/GadgetCharCollision.h"
#include "Game/CLIGHT.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/Random.h"
#include "Game/CollisionManager.h"
#include "Game/CharaColliManager.h"
#include "Game/VacuumRing.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

/* Declared in ScatteringRing.h. */
const s32 g_defaultRingCount = 10;
const float g_ringTurnPerFrame = 1.5f;
const float g_ringRadius = 5.0f;
const float g_framesPerSecond = 60.0f;
const float g_ringBlinkTime = 1.5f;

namespace ScatteringRing {

/* What GiveRing needs (name inferred): whether the ring has been given to a character, and whether
 * it gives points. */
struct HitContext {
    HitContext() : hit(false), givesScore(false) {}

    /* 0x0 */ bool hit;
    /* 0x1 */ bool givesScore;
};
CHECK_SIZEOF(HitContext, 0x2);

void ScatteringRing::Create(ScatteringRingParams &params, bool givesScore) {
    ScatteringRingState state;
    Vector3 velocity;
    Vector3 speed(0.0f, 5.109375f, 1.15625f);
    int num = params.ringCount > 0 ? params.ringCount : g_defaultRingCount;

    float angleStep = DegreesToRadians(360.0f / num);
    Matrix34 matrix;

    matrix = g_identityMatrix;

    RpClump *clump = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET, CommonGadgetFile::RING_DFF));

    matrix.SetIdentity();
    matrix.RotateY(DegreesToRadians(360.0f * RandomFloat()));

    for (int i = 0; i < num; i++) {
        matrix.RotateY(angleStep);
        velocity = matrix * speed;
        state.position = params.position;
        state.velocity = velocity;
        state.rotation.Clear();
        state.field_0x24 = 0.0f;
        state.time = 5.0f;
        state.floor = 6.0f;
        state.clump = clump;
        state.givesScore = givesScore;
        new ScatteringRing(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), state);
    }

    AudioManager::Instance()->Play(SE_SY12_LOSTRINGS, 0, 0);
}

/* Gives the ring to a player or NPC that touches it and takes items (name inferred), once per call
 * of IsTouched: gives the character one ring (SendGetItemCommand), passes the character to AddScore
 * with SCORE_RING when givesScore is set, and sets the hit flag. */
static void GiveRing(boost::shared_ptr<CharInfo> hit, void *arg) {
    HitContext *context = static_cast<HitContext *>(arg);

    if (hit->CanGetItem() && context != 0 && !context->hit) {
        SendGetItemCommand(hit, ITEM_RING, 1, false);

        if (context->givesScore) {
            AddScore(hit, SCORE_RING);
        }

        context->hit = true;
    }
}

const char *ScatteringRing::s_name = "ScatteringRing";

ScatteringRing::ScatteringRing(Task *parent, const ScatteringRingState &param) : Task(parent) {
    m_name = s_name;
    m_param = param;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_RING, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&ScatteringRing::OnCommand, this, _1));
    m_layer = CreateNamedRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Opeq),
                                "ScatteringRing");
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&ScatteringRing::OnDraw, this, _1));
    m_probe = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_param.position, g_ringRadius, 0x40000, CULLING_GROUP_TRIGGER, 0, g_noOwner, g_zeroVector);
    m_target = Target::Create(m_charInfo, Target::Status::Vacuum | Target::Status::Magnet);
    m_flags.Clear();
    m_time = 10.0f;
}

ScatteringRing::~ScatteringRing() {
    Target::Release(m_target);

    if (m_probe.get() != 0) {
        CharaColliManagerSingleton::Instance()->Release(&m_probe);
    }
}

void ScatteringRing::Update(float dt) {
    if (m_flags.Test(FLAG_COLLECTABLE) && m_probe.get() != 0) {
        CollisionResultList *hits = m_probe->GetHits();

        if (hits != 0 && hits->Size() > 0) {
            ColliDetectArgs args;

            args.m_hits = hits;
            args.m_model = 0;

            if (IsTouched(args)) {
                AudioManager::Instance()->PlayRing();
                PlayCommonEffect(&m_param.position, 0x8A);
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

    if (m_flags.Test(FLAG_COLLECTABLE)) {
        m_param.time -= dt;

        if (m_param.time <= 0.0f) {
            Finish();
            return;
        }
    }

    m_time -= dt;

    if (m_time <= 0.0f) {
        Finish();
        return;
    }

    m_param.floor = g_ringRadius + GetGroundHeight(m_param.position);
    /* The original negates each component (fneg) before multiplying it by its damping factor
     * (0x8011A278-0x8011A2A0). Written as x -= k * x (and z), the compiler emits one fnmsubs
     * without the fneg, and y -= k * y + c also loses its fneg. */
    m_param.velocity.x += 0.015627f * -m_param.velocity.x;
    m_param.velocity.y += 0.1f * -m_param.velocity.y - 0.12138f;
    m_param.velocity.z += 0.015627f * -m_param.velocity.z;
    m_param.position += m_param.velocity;

    if (m_param.position.y < m_param.floor && m_param.velocity.y < 0.0f) {
        m_param.position.y = m_param.floor;
        m_param.velocity.x *= 0.9f;
        m_param.velocity.y *= -1.11879f;
        m_param.velocity.z *= 0.9f;
        m_flags.Set(FLAG_COLLECTABLE);
    }

    m_param.rotation.y += DegreesToRadians(g_ringTurnPerFrame);

    if (m_probe.get() != 0) {
        m_probe->SetPosition(m_param.position);
    }

    if (m_target.get() != 0) {
        m_target->SetPosition(m_param.position);
    }
}

bool ScatteringRing::IsTouched(ColliDetectArgs &args) {
    HitContext context;

    context.givesScore = m_param.givesScore;
    ForEachPlayerOrNpcHit(args, GiveRing, &context);
    return context.hit;
}

float ScatteringRing::GetGroundHeight(const Vector3 &position) {
    Vector3 start(position);
    Vector3 end(position);

    end.y += -10000.0f;

    Line segment(start, end);
    CollisionResultList *hits = CollisionManagerSingleton::Instance()->FindHits(
        &segment, COLLISION_QUERY_LAND, CULLING_GROUP_ALL, 0, 0);

    if (hits != 0) {
        for (CollisionResultIterator it(hits->Begin()); it != hits->End(); ++it) {
            CollisionResult *result = *it;

            if (result != 0 && result->m_range != 0 && result->GetDetail() != 0) {
                Vector3 point(result->GetDetail()->GetPoint());

                delete hits;
                return point.y;
            }
        }
    }

    delete hits;
    return 0.0f;
}

void ScatteringRing::OnDraw(RednerDrawArgs &args) {
    if (m_flags.Test(FLAG_HIDDEN)) {
        return;
    }

    RwSphere sphere;

    sphere.radius = g_ringRadius;
    CLIGHT::Instance()->SetCurrentNum(5);
    CLIGHT::Instance()->SetLightCurrent();

    if (m_param.clump != 0) {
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

void ScatteringRing::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_VACUUM: {
        /* Explicit component construction evaluates z, y, x before storing them to the local
         * (USA (GUPE8P) 0x80119E28-0x80119E48); implicit copy construction loads and stores one
         * component at a time. */
        Angle3 rotation(m_param.rotation.x, m_param.rotation.y, m_param.rotation.z);

        CreateVacuumRing(&command, &m_param.position, &rotation, m_param.givesScore);
        Finish();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    }
}

} // namespace ScatteringRing
