/* The RING gadget (classes described in Game/Ring.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The command handler and the draw callback are boost::function objects built with
 * boost::bind(&Ring::method, this, _1); their manager, invoker and copy functions come from the
 * boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetCommand.h"
#include "Game/Ring.h"
#include <cmath>
#include "Game/AngleConversion.h"
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/CommonGadgetFile.h"
#include "Game/FrameRotationAxes.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/CharCommonCommand.h"
#include "Game/SetAdapter.h"
#include "Game/GadgetCharCollision.h"
#include "Game/SwitchManager.h"
#include "Game/CLIGHT.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/CharaColliManager.h"
#include "Game/ResourceRequest.h"
#include "Game/VacuumRing.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"

using SonicteamUSA::System::Collision::CollisionResultList;

namespace RegularRing {

/* What GiveRing needs (name inferred): whether the ring is a ghost (the argument of IsTouched),
 * and, as output, whether a character that takes items touches the ring. */
struct HitContext {
    HitContext() : m_ghost(false), m_hit(false) {}

    /* 0x0 */ bool m_ghost;
    /* 0x1 */ bool m_hit;
};
CHECK_SIZEOF(HitContext, 0x2);

RingElement::RingElement()
    : m_phase(0.0f), field_0x28(0.0f), field_0x2C(0.0f), m_clump(0), m_ghostClump(0),
      m_suspendTime(0.0f) {
    m_flags.Set(FLAG_PRESENT);
}

void RingElement::UpdateSuspension(float dt) {
    if (m_flags.Test(FLAG_SUSPENDED)) {
        m_suspendTime -= dt;

        if (m_suspendTime <= 0.0f) {
            if (m_target.get() != 0) {
                m_target->SetFlags(Target::Status::Enabled);
            }

            if (m_probe.get() != 0) {
                m_probe->UnkSlot1(-1);
            }

            m_flags.Reset(FLAG_SUSPENDED);
        }
    }
}

void RingElement::Suspend(float time) {
    m_flags.Set(FLAG_SUSPENDED);
    m_suspendTime = time;

    if (m_target.get() != 0) {
        m_target->ClearFlags(Target::Status::Enabled);
    }

    if (m_probe.get() != 0) {
        m_probe->UnkSlot2(-1);
    }
}

/* Gives the ring to a player or NPC that touches it and takes items (name inferred): unless m_ghost
 * is set, or m_hit by an earlier call for the same probe, gives the character one ring
 * (SendGetItemCommand), passes the character to AddScore with SCORE_RING and plays the sound of a
 * ring (AudioManager::PlayRing with SE_SY11_GETRING). Then sets m_hit. */
static void GiveRing(boost::shared_ptr<CharInfo> hit, void *arg) {
    HitContext *context = static_cast<HitContext *>(arg);

    if (hit->CanGetItem() && context != 0) {
        if (!context->m_ghost && !context->m_hit) {
            SendGetItemCommand(hit, ITEM_RING, 1, false);
            AddScore(hit, SCORE_RING);
            AudioManager::Instance()->PlayRing();
        }

        context->m_hit = true;
    }
}

const char *Ring::s_name = "Ring";

Ring::Ring(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_rings = 0;
    m_count = 0;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_RING, CharInfo::CATEGORY_GADGET);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&Ring::OnCommand, this, _1));
    ReadOwner(m_owner);
    CreateRings(m_params);
    PlaceRings(m_params);
    CollectTouchedRings();
    UpdatePositions();
}

Ring::~Ring() {
    if (!m_owner->IsDeactivated()) {
        m_owner->DeleteState();
        m_owner->SetState(new RingState(m_rings, m_count));
    }

    DestroyRings();
}

void Ring::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_START:
        if (m_comId > 0) {
            m_state = STATE_WAITING;
            m_flags.Set(FLAG_HIDDEN);
            ClearTargetFlags();
        } else {
            m_state = STATE_ACTIVE;
            m_flags.Reset(FLAG_HIDDEN);
        }
        break;

    case STATE_WAITING:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = STATE_ACTIVE;
            m_flags.Reset(FLAG_HIDDEN);
            SetTargetFlags();
        }
        break;

    case STATE_ACTIVE:
        if (m_rings != 0) {
            bool anyThere = false;

            for (int i = 0; i < m_count; i++) {
                if (m_rings[i].m_flags.Test(RingElement::FLAG_PRESENT)) {
                    m_rings[i].UpdateSuspension(dt);
                    m_rings[i].m_phase += 0.01f;
                    m_rings[i].m_rotation.y += 0.05f * std::sin(m_rings[i].m_phase);
                    anyThere = true;
                }
            }

            if (!anyThere) {
                if (m_params.ghost == 1) {
                    DeactivateUntilOutOfRange();
                } else {
                    Deactivate();
                }

                Finish();
            } else {
                CollectTouchedRings();
            }
        }
        break;

    case STATE_UNUSED_3:
        break;
    }
}

void Ring::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);

    if (m_params.num != m_count) {
        if (m_params.num > 0) {
            DestroyRings();
            CreateRings(m_params);
            PlaceRings(m_params);
        }
    } else if (m_rings != 0) {
        PlaceRings(m_params);
    }

    CollectTouchedRings();
    UpdatePositions();
    DrawDebug();
}

void Ring::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_state = STATE_START;
    m_flags.Clear();
}

bool Ring::IsTouched(ColliDetectArgs &args, bool ghost) {
    HitContext context;

    context.m_ghost = ghost;
    ForEachPlayerOrNpcHit(args, GiveRing, &context);
    return context.m_hit;
}

void Ring::CreateRings(const RingParams &params) {
    if (params.num > 0) {
        m_count = params.num;
        m_rings = new RingElement[m_count];

        RpClump *clump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
            RESOURCE_COMMON_GADGET, CommonGadgetFile::RING_DFF));
        RpClump *ghostClump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
            RESOURCE_COMMON_GADGET, CommonGadgetFile::GHOSTRING_DFF));

        for (int i = 0; i < m_count; i++) {
            m_rings[i].m_position.Clear();
            m_rings[i].field_0xC.Clear();
            m_rings[i].m_rotation.Clear();
            m_rings[i].m_phase = 0.0f;
            m_rings[i].m_clump = clump;
            m_rings[i].m_ghostClump = ghostClump;
        }

        if (RingState *state = dynamic_cast<RingState *>(m_owner->m_adapterState)) {
            /* ghost is read from m_params and num from params, as the bytes show (lwz r0,0x50(r31)
             * with this in r31, at 0x80113698); reading params.ghost here keeps params in one more
             * saved register through the whole function, which is one word longer. */
            /* The original has two calls that differ only in the last argument
             * (0x801136A0-0x801136C4). The E3 2005 prototype (G9SJ8P) expands both, each with its
             * own loop (0x80152CF8 and 0x80152D60). */
            if (m_params.ghost == 0) {
                state->Apply(m_rings, m_count, false);
            } else {
                state->Apply(m_rings, m_count, true);
            }
        }

        for (int i = 0; i < m_count; i++) {
            if (m_rings[i].m_flags.Test(RingElement::FLAG_PRESENT)) {
                if (m_rings[i].m_flags.Test(RingElement::FLAG_GHOST)) {
                    m_rings[i].m_target = Target::Create(m_charInfo, Target::Status::LightDash);
                } else {
                    m_rings[i].m_target = Target::Create(m_charInfo, Target::Status::LightDash |
                                                                         Target::Status::Vacuum |
                                                                         Target::Status::Magnet);
                }

                m_rings[i].m_probe = CharaColliManagerSingleton::Instance()->CreateSphere(
                    m_rings[i].m_position, 5.0f, 0x40000, CULLING_GROUP_TRIGGER, 0, g_noOwner,
                    g_zeroVector);
            }
        }

        if (m_layer.get() == 0) {
            m_layer = CreateNamedRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Opeq),
                                        "SetRing");
            m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&Ring::OnDraw, this, _1));
        }
    }
}

void Ring::DestroyRings() {
    for (int i = 0; i < m_count; i++) {
        if (m_rings[i].m_target.get() != 0) {
            Target::Release(m_rings[i].m_target);
        }

        if (m_rings[i].m_probe.get() != 0) {
            CharaColliManagerSingleton::Instance()->Release(&m_rings[i].m_probe);
        }
    }

    if (m_rings != 0) {
        delete[] m_rings;
        m_rings = 0;
    }

    m_count = 0;
}

void Ring::PlaceRings(const RingParams &params) {
    if (m_rings == 0) {
        return;
    }

    switch (params.type) {
    case TYPE_NORMAL:
        for (int i = 0; i < m_count; i++) {
            if (m_rings[i].m_flags.Test(RingElement::FLAG_PRESENT)) {
                m_rings[i].m_position = m_charInfo->m_position;
                m_rings[i].m_rotation.y = m_charInfo->m_rotation.y;
            }
        }
        break;

    case TYPE_LINER: {
        /* The rings are spaced along the character info's -z axis, the first at its position. */
        float spacing = params.param0 / m_count;
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);

        Vector3 offset(0.0f, 0.0f, 0.0f);

        for (int i = 0; i < m_count; i++) {
            if (m_rings[i].m_flags.Test(RingElement::FLAG_PRESENT)) {
                offset.z = -spacing * i;
                m_rings[i].m_position = matrix * offset;
                m_rings[i].m_rotation.y = m_charInfo->m_rotation.y;
            }
        }
        break;
    }

    case TYPE_CIRCLE: {
        /* The rings are spread evenly around the character info's y axis, at the radius along
         * its z axis. */
        float radius = params.param0;
        float angleStep = DegreesToRadians(360.0f / m_count);
        Matrix34 matrix;

        matrix = g_identityMatrix;

        Vector3 offset(0.0f, 0.0f, radius);

        for (int i = 0; i < m_count; i++) {
            if (m_rings[i].m_flags.Test(RingElement::FLAG_PRESENT)) {
                matrix.SetIdentity();
                matrix.Translate(m_charInfo->m_position);
                matrix.RotateY(m_charInfo->m_rotation.y);
                matrix.RotateX(m_charInfo->m_rotation.x);
                matrix.RotateZ(m_charInfo->m_rotation.z);
                matrix.RotateY(angleStep * i);
                m_rings[i].m_position = matrix * offset;
                m_rings[i].m_rotation.y = m_charInfo->m_rotation.y;
            }
        }
        break;
    }

    case TYPE_PARABOLA: {
        /* The rings are spaced along the character info's z axis over the length, and offset
         * along its x axis by the height times the sine of an angle that goes from 0 towards 180
         * degrees. */
        float spacing = params.param0 / m_count;
        float height = params.param1;
        float angleStep = DegreesToRadians(180.0f / m_count);
        Matrix34 matrix;

        matrix = g_identityMatrix;

        Vector3 offset(0.0f, 0.0f, 0.0f);

        for (int i = 0; i < m_count; i++) {
            if (m_rings[i].m_flags.Test(RingElement::FLAG_PRESENT)) {
                offset.x = height * std::sin(angleStep * i);
                offset.z = spacing * i;
                matrix.SetIdentity();
                matrix.Translate(m_charInfo->m_position);
                matrix.RotateY(m_charInfo->m_rotation.y);
                matrix.RotateX(m_charInfo->m_rotation.x);
                matrix.RotateZ(m_charInfo->m_rotation.z);
                m_rings[i].m_position = matrix * offset;
                m_rings[i].m_rotation.y = m_charInfo->m_rotation.y;
            }
        }
        break;
    }
    }
}

void Ring::CollectTouchedRings() {
    ColliDetectArgs args;

    for (int i = 0; i < m_count; i++) {
        /* Matching workaround: the probe is tested as m_probe != 0, which converts it with operator
         * bool and keeps the result (addic, subfe and clrlwi. at 0x80112B34-0x80112B3C) as the
         * original does; if (m_rings[i].m_probe) tests the pointer with one cmplwi (2 words
         * shorter). Revisit if the original form of this test is identified. */
        if (m_rings[i].m_probe != 0) {
            CollisionResultList *hits = m_rings[i].m_probe->GetHits();

            if (hits != 0 && hits->Size() > 0) {
                args.m_hits = hits;
                args.m_model = 0;

                bool ghost = false;
                if (m_rings[i].m_flags.Test(RingElement::FLAG_GHOST)) {
                    ghost = true;
                }
                if (IsTouched(args, ghost)) {
                    if (m_params.ghost == 1) {
                        m_rings[i].m_flags.Set(RingElement::FLAG_GHOST);
                        m_rings[i].Suspend(1.0f);
                        m_rings[i].m_target->SetFlagWord(Target::Status::LightDash);
                    } else {
                        CharaColliManagerSingleton::Instance()->Release(&m_rings[i].m_probe);
                        Target::Release(m_rings[i].m_target);
                        m_rings[i].Take();
                        PlayCommonEffect(&m_rings[i].m_position, 0x8A);
                    }
                }
            }
        }
    }
}

void Ring::UpdatePositions() {
    for (int i = 0; i < m_count; i++) {
        if (m_rings[i].m_target.get() != 0) {
            m_rings[i].m_target->SetPosition(m_rings[i].m_position);
        }

        if (m_rings[i].m_probe.get() != 0) {
            m_rings[i].m_probe->SetPosition(m_rings[i].m_position);
        }
    }
}

void Ring::DrawDebug() {
    for (int i = 0; i < m_count; i++) {
        if (m_rings[i].m_probe.get() != 0) {
            m_rings[i].m_probe->DrawDebug();
        }
    }
}

void Ring::OnDraw(RednerDrawArgs &args) {
    if (m_flags.Test(FLAG_HIDDEN)) {
        return;
    }

    RwSphere sphere;

    sphere.radius = 5.0f;
    CLIGHT::Instance()->SetCurrentNum(5);
    CLIGHT::Instance()->SetLightCurrent();

    for (int i = 0; i < m_count; i++) {
        if (m_rings[i].m_flags.Test(RingElement::FLAG_PRESENT)) {
            sphere.center.x = m_rings[i].m_position.x;
            sphere.center.y = m_rings[i].m_position.y;
            sphere.center.z = m_rings[i].m_position.z;

            if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, &sphere)) {
                if (m_rings[i].m_flags.Test(RingElement::FLAG_GHOST)) {
                    RwFrame *frame = static_cast<RwFrame *>(m_rings[i].m_ghostClump->object.parent);

                    RotateY(frame, rwCOMBINEREPLACE, m_rings[i].m_rotation.y);
                    RwFrameTranslate(frame, &sphere.center, rwCOMBINEPOSTCONCAT);
                    RpClumpRender(m_rings[i].m_ghostClump);
                } else {
                    RwFrame *frame = static_cast<RwFrame *>(m_rings[i].m_clump->object.parent);

                    RotateY(frame, rwCOMBINEREPLACE, m_rings[i].m_rotation.y);
                    RwFrameTranslate(frame, &sphere.center, rwCOMBINEPOSTCONCAT);
                    RpClumpRender(m_rings[i].m_clump);
                }
            }
        }
    }

    CLIGHT::Instance()->SetLightDefault();
}

/* A VacuumCommand or a UseCommand whose m_target locks to the target of a ring that is there
 * collects the first such ring and returns. When m_params.ghost == 1 the ring gets FLAG_GHOST,
 * Suspend(1.0f) runs and its target's flag word becomes 8; otherwise its probe and target are
 * released and its FLAG_PRESENT is cleared. A VacuumCommand then passes the command, the ring's
 * position and rotation and 1 to CreateVacuumRing. A UseCommand sends the character info in m_user
 * the command for one ring (SendGetItemCommand) and passes it to AddScore with SCORE_RING when
 * m_user still locks; when ghost == 1 it does so only if the ring was no ghost before. The command
 * is marked as received only when a ring is collected; other commands are ignored. */
void Ring::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_VACUUM: {
        VacuumCommand &vac = static_cast<VacuumCommand &>(command);

        for (int i = 0; i < m_count; i++) {
            if (m_rings[i].m_flags.Test(RingElement::FLAG_PRESENT) &&
                m_rings[i].m_target == vac.m_target.lock()) {
                if (m_params.ghost == 1) {
                    m_rings[i].m_flags.Set(RingElement::FLAG_GHOST);
                    m_rings[i].Suspend(1.0f);
                    m_rings[i].m_target->SetFlagWord(Target::Status::LightDash);
                } else {
                    CharaColliManagerSingleton::Instance()->Release(&m_rings[i].m_probe);
                    Target::Release(m_rings[i].m_target);
                    m_rings[i].Take();
                }

                CreateVacuumRing(&command, &m_rings[i].m_position, &m_rings[i].m_rotation, 1);
                command.m_flags |= CharCommand::FLAG_RECEIVED;
                return;
            }
        }
        break;
    }

    case CharCommand::TYPE_USE: {
        UseCommand &use = static_cast<UseCommand &>(command);

        for (int i = 0; i < m_count; i++) {
            if (m_rings[i].m_flags.Test(RingElement::FLAG_PRESENT) &&
                m_rings[i].m_target == use.m_target.lock()) {
                if (m_params.ghost == 1) {
                    if (!m_rings[i].m_flags.Test(RingElement::FLAG_GHOST)) {
                        if (boost::shared_ptr<CharInfo> user = use.m_user.lock()) {
                            SendGetItemCommand(user, ITEM_RING, 1, false);
                            AddScore(user, SCORE_RING);
                        }
                    }

                    m_rings[i].m_flags.Set(RingElement::FLAG_GHOST);
                    m_rings[i].Suspend(1.0f);
                    m_rings[i].m_target->SetFlagWord(Target::Status::LightDash);
                } else {
                    CharaColliManagerSingleton::Instance()->Release(&m_rings[i].m_probe);
                    Target::Release(m_rings[i].m_target);
                    m_rings[i].Take();

                    if (boost::shared_ptr<CharInfo> user = use.m_user.lock()) {
                        SendGetItemCommand(user, ITEM_RING, 1, false);
                        AddScore(user, SCORE_RING);
                    }
                }

                command.m_flags |= CharCommand::FLAG_RECEIVED;
                return;
            }
        }
        break;
    }
    }
}

void Ring::SetTargetFlags() {
    for (int i = 0; i < m_count; i++) {
        if (m_rings[i].m_flags.Test(RingElement::FLAG_PRESENT) && m_rings[i].m_target.get() != 0) {
            m_rings[i].m_target->SetFlags(Target::Status::Enabled);
        }
    }
}

void Ring::ClearTargetFlags() {
    for (int i = 0; i < m_count; i++) {
        if (m_rings[i].m_flags.Test(RingElement::FLAG_PRESENT) && m_rings[i].m_target.get() != 0) {
            m_rings[i].m_target->ClearFlags(Target::Status::Enabled);
        }
    }
}

} // namespace RegularRing

void RegularRing::Ring::Initialize() {
    RequestResourceByIndex(CommonGadgetFile::RING_BIN, REQUEST_BIN);
}

void RegularRing::Ring::Finalize() {}

void RegularRing::Ring::Create(SetAdapter *owner) {
    new Ring(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

/* The labels of the values of the "type" and "ghost" parameters, and those that the descriptor
 * shows for "param0" and "param1" for each type. */
static const char *s_typeLabels[4] = {"type : normal", "type : liner", "type : circle",
                                      "type : parabola"};
static const char *s_param0Labels[4] = {"", "length", "radius", "length"};
static const char *s_param1Labels[4] = {"", "", "", "height"};
static const char *s_ghostLabels[2] = {"ghost off", "ghost on"};

/* The label callback of the descriptor's "type", "param0", "param1" and "ghost" entries (name
 * inferred): the labels of "param0" and "param1" follow the type last shown. */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    static s32 s_type = 0;

    if (cursor->m_index == 0) {
        s_type = cursor->m_value;
        return s_typeLabels[cursor->m_value];
    } else if (cursor->m_index == 2) {
        return s_param0Labels[s_type];
    } else if (cursor->m_index == 3) {
        return s_param1Labels[s_type];
    } else if (cursor->m_index == 4) {
        return s_ghostLabels[cursor->m_value];
    }

    return 0;
}

namespace RegularRing {

RingState::RingState(const RingElement *rings, int count) {
    for (int i = 0; i < 4; i++) {
        m_bits[i].Clear();
    }

    for (int i = 0; i < count; i++) {
        if (rings[i].m_flags.Test(RingElement::FLAG_PRESENT) &&
            !rings[i].m_flags.Test(RingElement::FLAG_GHOST)) {
            m_bits[i / 32].Set(i % 32);
        }
    }
}

void RingState::Apply(RingElement *rings, int count, bool ghost) {
    for (int i = 0; i < count; i++) {
        if (m_bits[i / 32].Test(i % 32)) {
            rings[i].m_flags.Set(RingElement::FLAG_PRESENT);
        } else if (ghost) {
            rings[i].m_flags.Set(RingElement::FLAG_GHOST);
        } else {
            rings[i].Take();
        }
    }
}

} // namespace RegularRing

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "type", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "num", 1, 1, 128, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "param0", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "param1", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINT32, "ghost", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_ringGadgetTypeInfo = {
    "RING",
    RegularRing::Ring::Initialize,
    RegularRing::Ring::Finalize,
    RegularRing::Ring::Create,
    0,
    0,
    0x10,
    1,
    0,
    10,
    s_paramInfo,
};
