/* The CaptureCage gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The attack object's callback and the model's collision callback are boost::function objects
 * built with boost::bind(&CaptureCage::method, this, _1); their managers, invokers and copy
 * functions come from the boost headers. */
/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h are included only for the RTTI
 * records that their never-called stand-in functions emit (see the notes there); no code in this
 * file uses them. TNumEdit.h comes first, in the order their names appear in the unit's .rodata
 * (alphabetical order would reverse them). Revisit when the original inline functions or their
 * real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CaptureCage.h"
#include "Game/CharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/ResourceManager.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The model file that the constructor loads and the descriptor's load hook lists, and the crash
 * effect's clump file. */
static const char *s_modelFile = "CAPTURECAGE.BIN";
static const char *s_crashFile = "CAPTCAGECRSH01.DFF";

namespace CaptureCage {

const char *CaptureCage::s_name = "CaptureCage";

} // namespace CaptureCage

/* What SelectNearest needs (name inferred): the cage's position on input, and the nearest enemy
 * found so far, its squared distance and whether there is one on output. */
struct CaptureCageHitContext {
    CaptureCageHitContext() : m_distanceSquared(100000000.0f), m_found(false) {}

    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ boost::weak_ptr<CharInfo> m_nearest;
    /* 0x14 */ float m_distanceSquared;
    /* 0x18 */ bool m_found;
};
CHECK_SIZEOF(CaptureCageHitContext, 0x1C);

/* Stores an enemy that touches the cage in the context when it is nearer than the ones before (name
 * inferred). */
static void SelectNearest(boost::shared_ptr<CharInfo> hit, void *arg) {
    CaptureCageHitContext *context = static_cast<CaptureCageHitContext *>(arg);

    if (context != 0) {
        const Vector3 &offset = context->m_position - hit->m_position;
        float distanceSquared = offset.LengthSquared();

        if (distanceSquared < context->m_distanceSquared) {
            context->m_distanceSquared = distanceSquared;
            context->m_nearest = hit;
            context->m_found = true;
        }
    }
}

namespace CaptureCage {

CaptureCage::CaptureCage(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_CAPTURE_CAGE, CharInfo::CATEGORY_GADGET, "CaptureCage");
    CopyFromOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, s_modelFile);
    m_model->CreateModel(0, 0);

    if (m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo))) {
        boost::weak_ptr<CharaColliAttack> attackRef = m_model->CreateAttack(0);

        if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback =
                AttackCallback(boost::bind(&CaptureCage::OnDamage, this, _1));
        }
    }

    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&CaptureCage::OnCollision, this, _1));
    m_model->EnableCollisionSetting(1, boost::weak_ptr<CharInfo>(m_charInfo));
    UpdateModelMatrix();
}

CaptureCage::~CaptureCage() {}

void CaptureCage::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_INTACT;
        break;

    case STATE_BREAKING:
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();
        StartCrashEffect();
        m_model->CreateModel(1, 0);
        m_model->EnableCollisionSetting(1, boost::weak_ptr<CharInfo>(m_charInfo));
        UpdateModelMatrix();
        m_timer = 10.0f;
        m_state = STATE_CRASHING;

        if (!m_captured.expired()) {
            if (boost::shared_ptr<CharInfo> captured = m_captured.lock()) {
                captured->ReceiveCommand(new ReleaseCommand(boost::weak_ptr<CharInfo>(m_charInfo)));
            }

            m_captured.reset();
            m_stateFlags.Reset(FLAG_CAPTURED);
        }

        m_stateFlags.Set(FLAG_BROKEN);
        break;

    case STATE_CRASHING:
        m_timer -= dt;

        if (!m_stateFlags.Test(FLAG_BLINKING) && m_timer <= 2.0f) {
            m_model->StartBlink(-1.0f);
            m_stateFlags.Set(FLAG_BLINKING);
        }

        if (m_timer <= 0.0f) {
            m_state = STATE_DONE;
        }
        break;

    case STATE_DONE:
        Deactivate();
        Finish();
        break;
    }
}

void CaptureCage::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();

    if (m_model.get() != 0) {
        m_model->DrawDebug();
    }
}

void CaptureCage::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_state = STATE_START;
    m_health = 5.0f;
    m_timer = 0.0f;
}

void CaptureCage::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

void CaptureCage::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;

    if (m_state == STATE_INTACT) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags & (ATTACK_KIND_BODY | ATTACK_KIND_JUMP)) != 0) {
                /* The original stores the result again here (0x800F3888). */
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }

            m_health -= param.m_damage;

            if (m_health <= 0.0f) {
                param.m_result = ATTACK_RESULT_DESTROYED;
                m_state = STATE_BREAKING;

                if (boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock()) {
                    AddScore(attacker, SCORE_CAPTURE_CAGE);
                }
            } else {
                param.m_result = ATTACK_RESULT_DAMAGED;
            }

            /* Matching workaround: this return ends the block of the locked attack object. The
             * original destroys that pointer at the end of the block and branches to the end of
             * the function (0x800F392C-0x800F3938), and destroys it again on its own for a failed
             * lock (0x800F393C); without the return both paths share one destructor call (79
             * words instead of the original's 83). Revisit if another form gives the original's
             * layout. */
            return;
        }
    }
}

void CaptureCage::StartCrashEffect() {
    RpClump *clump = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET, s_crashFile));

    if (clump != 0) {
        EffectCrash3DRParams effect(m_charInfo, 0);

        effect.position.y += 20.0f;
        effect.speed = 1.3f;
        effect.clump = clump;
        effect.playsEffects = 1;
        effect.time = 150;
        effect.groundY = m_charInfo->m_position.y;
        effect.bounce = 1;
        SetEffectCrash3D_R(&effect);
    }
}

void CaptureCage::OnCollision(ColliDetectArgs &args) {
    if (m_stateFlags.Test(FLAG_BROKEN)) {
        return;
    }

    if (m_stateFlags.Test(FLAG_CAPTURED)) {
        return;
    }

    CaptureCageHitContext context;

    context.m_position = m_charInfo->m_position;
    ForEachHitOfCategory(args, SelectNearest, &context, CharInfo::CATEGORY_ENEMY);

    if (context.m_found) {
        m_captured = context.m_nearest;

        if (boost::shared_ptr<CharInfo> captured = m_captured.lock()) {
            captured->ReceiveCommand(new BindCommand(boost::weak_ptr<CharInfo>(m_charInfo)));
        }
    }
}

} // namespace CaptureCage

/* The descriptor's initialize hook: lists the model file that the constructor loads. */
extern "C" void fn_800F34E0(void) {
    RequestResource(s_modelFile, REQUEST_BIN);
}

/* The descriptor's finalize hook; empty. */
extern "C" void fn_800F34DC(void) {}

void CaptureCage::CaptureCage::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);

    new CaptureCage(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "N/A", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "N/A", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "N/A", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo lbl_80525118 = {
    "CAPTURE_CAGE",
    fn_800F34E0,
    fn_800F34DC,
    CaptureCage::CaptureCage::Create,
    0,
    0,
    0x37,
    1,
    0,
    10,
    s_paramInfo,
};
