/* The FireRing gadget (class described in Game/FireRing.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The callbacks it hands to the attack object and to the probes are boost::function objects built
 * with boost::bind(&FireRing::method, this, _1); their manager, invoker and copy functions come
 * from the boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/FireRing.h"
#include "Game/CharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/AudioManager.h"
#include "Game/PlayerUtility.h"
#include "Game/CharaColliManager.h"
#include "Game/Gong.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

namespace FireRing {

const char *FireRing::s_name = "FireRing";

/* What StoreChar fills in (name inferred): the player that touches the probe, and whether there is
 * one. */
struct HitContext {
    HitContext() : m_found(false) {}

    /* 0x0 */ boost::weak_ptr<CharInfo> m_hit;
    /* 0x8 */ bool m_found;
};
CHECK_SIZEOF(HitContext, 0xC);

/* Stores a player that touches the probe in the context; the last one of several stays (name
 * inferred). */
static void StoreChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    HitContext *context = static_cast<HitContext *>(arg);

    if (context != 0) {
        context->m_hit = hit;
        context->m_found = true;
    }
}

FireRing::FireRing(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_FIRE, CharInfo::CATEGORY_GADGET, "FireRing");
    ReadOwner(m_owner);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "FIRERING.BIN");
    m_model->CreateModel("ring", 0);
    m_model->EnableCollisionSetting("ring", boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> attackWeak = m_model->CreateAttack("ring");

    if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&FireRing::OnDamage, this, _1));
    }

    {
        Vector3 offset(0.0f, 0.0f, 14.0f);
        Angle3 rotation = g_zeroRotation;
        boost::shared_ptr<CharaColliBase> probe =
            CharaColliManagerSingleton::Instance()->CreateCylinder(m_charInfo, 3.0f, 18.0f, 0x80000,
                                                                   CULLING_GROUP_TRIGGER, 0, offset,
                                                                   rotation, ROTATE_ORDER_YXZ);

        m_charCollisionA = CreateGadgetCharCollision(probe);
        m_charCollisionA->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&FireRing::OnHitA, this, _1));
    }

    {
        Vector3 offset(0.0f, 0.0f, -14.0f);
        Angle3 rotation = g_zeroRotation;
        boost::shared_ptr<CharaColliBase> probe =
            CharaColliManagerSingleton::Instance()->CreateCylinder(m_charInfo, 3.0f, 18.0f, 0x80000,
                                                                   CULLING_GROUP_TRIGGER, 0, offset,
                                                                   rotation, ROTATE_ORDER_YXZ);

        m_charCollisionB = CreateGadgetCharCollision(probe);
        m_charCollisionB->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&FireRing::OnHitB, this, _1));
    }

    UpdateModelMatrix();
}

FireRing::~FireRing() {}

void FireRing::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }

    m_charCollisionA->Update(dt);
    m_charCollisionB->Update(dt);
    AudioManager::Instance()->Play(SE_Z4068_FIRERING, &m_charInfo->m_position, this,
                                   SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);

    switch (m_state) {
    case STATE_START:
        m_state = STATE_WAITING;

        if (m_model.get() != 0) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }

        if (m_particleCtrl.get() != 0) {
            m_particleCtrl->PlayExternal(-1);
        }
        break;
    case STATE_WAITING:
        if (m_passFlags.Test(FLAG_PASSING)) {
            if (!m_character.expired()) {
                if (IsPlayerOnGround(m_character.lock())) {
                    m_character.reset();
                    m_passFlags.Clear();
                }
            } else {
                m_passFlags.Clear();
            }
        }
        break;
    case STATE_PASSED:
        if (!m_character.expired()) {
            boost::shared_ptr<CharInfo> character = m_character.lock();

            SendGetItemCommand(character, ITEM_RING, 5, false);
            Gong::CSD::GongCSD::Create(Gong::CSD::GongCSD::MOTION_RING_5);
            m_character.reset();
        }

        m_timer = 0.5f;
        m_state = STATE_FINISHING;
        m_charCollisionA->DisableCollisionCallbacks();
        m_charCollisionB->DisableCollisionCallbacks();
        m_model->StartBlink(-1.0f);

        if (m_particleCtrl.get() != 0) {
            m_particleCtrl.reset();
        }
        break;
    case STATE_FINISHING:
        m_timer -= dt;

        if (m_timer <= 0.0f) {
            Deactivate();
            Finish();
        }
        break;
    }
}

void FireRing::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model.get() != 0) {
        m_model->DrawDebug();
        m_charCollisionA->DrawDebug();
        m_charCollisionB->DrawDebug();
    }
}

void FireRing::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    m_state = STATE_START;
    m_timer = 0.0f;
    m_passFlags.Clear();
}

void FireRing::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);
    }
}

void FireRing::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_WAITING) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags & ATTACK_KIND_CHAOS_BLAST) == 0) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }
        }

        param.m_result = ATTACK_RESULT_DESTROYED;
        m_state = STATE_FINISHING;
    } else {
        param.m_result = ATTACK_RESULT_BLOCKED;
    }
}

void FireRing::OnHitA(ColliDetectArgs &args) {
    HitContext context;

    ForEachPlayerCharacterHit(args, StoreChar, &context);

    if (context.m_found) {
        if (m_passFlags.Test(FLAG_PASSING)) {
            if (m_passFlags.Test(FLAG_FROM_B)) {
                m_state = STATE_PASSED;
                m_passFlags.Clear();
            }
        } else {
            m_passFlags.Set(FLAG_FROM_A);
            m_passFlags.Set(FLAG_PASSING);
            m_character = context.m_hit;
        }
    }
}

void FireRing::OnHitB(ColliDetectArgs &args) {
    HitContext context;

    ForEachPlayerCharacterHit(args, StoreChar, &context);

    if (context.m_found) {
        if (m_passFlags.Test(FLAG_PASSING)) {
            if (m_passFlags.Test(FLAG_FROM_A)) {
                m_state = STATE_PASSED;
                m_passFlags = BitSet32(0);
            }
        } else {
            m_passFlags.Set(FLAG_FROM_B);
            m_passFlags.Set(FLAG_PASSING);
            m_character = context.m_hit;
        }
    }
}

} // namespace FireRing

void FireRing::FireRing::Initialize() {
    RequestResource("FIRERING.BIN", REQUEST_BIN);
}

void FireRing::FireRing::Finalize() {}

void FireRing::FireRing::Create(SetAdapter *owner) {
    new FireRing(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_fireRingGadgetTypeInfo = {
    "FIRE_RING",
    FireRing::FireRing::Initialize,
    FireRing::FireRing::Finalize,
    FireRing::FireRing::Create,
    0,
    0,
    0xC85,
    1,
    0,
    10,
    0,
};
