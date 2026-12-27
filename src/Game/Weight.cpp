/* The WEIGHT gadget (class and behaviour described in Game/Weight.h). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The model attack object's callback and the two probes' collision callbacks are boost::function
 * objects built with boost::bind(&Weight::OnDamage, this, _1) and its siblings; their managers,
 * invokers and copy functions come from the boost headers. */
/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h are included only for the RTTI
 * records that their never-called stand-in functions emit (see the notes there); no code in this
 * file uses them. TNumEdit.h comes first, in the order their names appear in the unit's .rodata
 * (alphabetical order would reverse them). Revisit when the original inline functions or their
 * real callers are recovered. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/Weight.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/SwitchManager.h"
#include "Game/AudioManager.h"
#include "Game/CharaColliManager.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* The unscaled sizes (names inferred from their uses): ApplyScale scales s_modelSize for the
 * model's part 0, s_triggerSize for the trigger probe and s_pressSize for the press probe, and the
 * constructor creates the press and trigger probes with s_pressSize and s_triggerSize.
 *
 * ApplyScale and the static initialiser use the start of .bss (USA (GUPE8P) 0x8057FFA8)
 * as their base. The attack list pool's 0xC-byte registration record precedes the three
 * vectors at offsets 0xC, 0x18 and 0x24. */
static Vector3 s_modelSize(30.0f, 15.0f, 20.0f);
static Vector3 s_triggerSize(30.0f, 15.0f, 20.0f);
static Vector3 s_pressSize(28.0f, 15.0f, 18.0f);

/* The fall and rise steps per update, the full health (set by ReadOwner and again by OnDamage when
 * the pause starts) and how far above the owner's height a caught character is placed (names
 * inferred). */
static const float s_fallStep = 2.5f;
static const float s_riseStep = 1.0f;
static const float s_maxHealth = 10.0f;
static const float s_catchHeight = 1.0f;

namespace Weight {

const char *Weight::s_name = "Weight";

} // namespace Weight

/* What CatchChar needs to know about the weight (name inferred). */
struct WeightHitContext {
    WeightHitContext() : m_height(0.0f), m_caught(false) {}

    /* 0x00 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x08 */ float m_height;                     /* the height of the owner's position */
    /* 0x0C */ boost::weak_ptr<CharInfo> m_target; /* the last character caught */
    /* 0x14 */ bool m_caught;
};
CHECK_SIZEOF(WeightHitContext, 0x18);

/* Catches a player under the falling weight (name inferred): while the weight's character info
 * still exists, sends the player, in this order, a SetPositionCommand to its own x and z one unit
 * above the owner's height, a DamageCommand of 1.0, a Player::StartExternalControlCommand and a
 * ClrVelocityCommand, and stores it as the last player caught. */
static void CatchChar(boost::shared_ptr<CharInfo> hit, void *arg) {
    WeightHitContext *context = static_cast<WeightHitContext *>(arg);
    boost::shared_ptr<GadgetCharInfo> weightInfo = context->m_charInfo.lock();

    if (weightInfo.get() == 0) {
        return;
    }

    if (hit.get() != 0) {
        Vector3 position = hit->m_position;
        position.y = s_catchHeight + context->m_height;
        hit->ReceiveCommand(new SetPositionCommand(position, 4));
        hit->ReceiveCommand(new DamageCommand(1.0f, 4));
        hit->ReceiveCommand(new Player::StartExternalControlCommand(0, 4));
        hit->ReceiveCommand(new ClrVelocityCommand(4));

        context->m_target = hit;
        context->m_caught = true;
    }
}

namespace Weight {

Weight::Weight(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_WEIGHT, CharInfo::CATEGORY_GADGET);
    ReadOwner(m_owner);

    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, "WEIGHT.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack("col");
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&Weight::OnDamage, this, _1));
    }

    /* Each probe is a local of its own block: the original releases the press probe right after
     * its callback is set, before it creates the trigger probe. */
    {
        Vector3 pressSize = s_pressSize;
        boost::shared_ptr<CharaColliBase> probe = CharaColliManagerSingleton::Instance()->CreateBox(
            m_charInfo, pressSize, 4, CULLING_GROUP_GADGET, 0, g_zeroVector, g_zeroRotation,
            ROTATE_ORDER_XYZ);
        m_pressCollision = CreateGadgetCharCollision(probe);

        m_pressCollision->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&Weight::OnPressCollision, this, _1));
    }

    {
        Vector3 triggerSize = s_triggerSize;
        boost::shared_ptr<CharaColliBase> probe = CharaColliManagerSingleton::Instance()->CreateBox(
            m_charInfo->m_position, triggerSize, m_charInfo->m_rotation, ROTATE_ORDER_ZXY, 0x40000,
            CULLING_GROUP_GADGET, 0, g_noOwner, g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
        m_triggerCollision = CreateGadgetCharCollision(probe);

        m_triggerCollision->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&Weight::OnTriggerCollision, this, _1));
    }

    ApplyScale();
    m_holdFlags.Clear();
    UpdateModelMatrix();
}

Weight::~Weight() {}

void Weight::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_START:
        if (m_params.sw == 0) {
            m_state = STATE_TOP_WAIT;
        } else {
            m_charInfo->m_position.y = m_baseY;
            m_state = STATE_BOTTOM_WAIT_SWITCH;
        }
        break;

    case STATE_TOP_WAIT_SWITCH:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_timer = 0.0f;
            m_state = STATE_TOP_WAIT;
        }
        break;

    case STATE_BOTTOM_WAIT_SWITCH:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_timer = 0.0f;
            m_state = STATE_BOTTOM_WAIT;
        }
        break;

    case STATE_TOP_WAIT:
        if (m_params.type == 0) {
            m_timer -= dt;
            if (m_timer <= 0.0f) {
                m_state = STATE_FALL;
            }
        }
        break;

    case STATE_BOTTOM_WAIT:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_state = STATE_RISE;
            if (m_pressCollision.get() != 0) {
                m_pressCollision->m_probe->UnkSlot2(-1);
            }
        }
        break;

    case STATE_RISE:
        m_charInfo->m_position.y += s_riseStep;
        if (m_charInfo->m_position.y >= m_baseY + m_params.height) {
            m_charInfo->m_position.y = m_baseY + m_params.height;
            m_state = STATE_TOP_WAIT;
            m_timer = m_params.intervalUpper;

            if (m_holdFlags.Test(0)) {
                if (boost::shared_ptr<CharInfo> target = m_target.lock()) {
                    target->ReceiveCommand(new Player::EndExternalControlCommand(4));
                }
                m_holdFlags.Reset(0);
            }

            if (m_params.sw == 1 && SwitchManager::Instance()->GetState(m_comId) != 1) {
                m_state = STATE_TOP_WAIT_SWITCH;
            }

            if (m_pressCollision.get() != 0) {
                m_pressCollision->m_probe->UnkSlot1(-1);
            }
        }
        break;

    case STATE_FALL:
        m_charInfo->m_position.y -= s_fallStep;
        if (m_charInfo->m_position.y <= m_baseY) {
            m_charInfo->m_position.y = m_baseY;
            m_state = STATE_BOTTOM_WAIT;
            m_timer = m_params.intervalLower;
            AudioManager::Instance()->Play(0x1019, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
        }
        break;

    case STATE_PAUSED:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_state = m_resumeState;
            if (m_state == STATE_BOTTOM_WAIT) {
                m_timer = m_params.intervalLower;
            } else if (m_state == STATE_TOP_WAIT) {
                m_timer = m_params.intervalUpper;
            }
        }
        break;

    case STATE_INACTIVE:
        /* Matching workaround: STATE_INACTIVE (set by ReadOwner when "height" <= 0) does nothing,
         * but the original's jump table has an entry for it (nine entries, bounds check against 8);
         * without this case the table stops at STATE_PAUSED (bounds check against 7). Revisit if a
         * natural form produces the nine-entry table without it. */
        break;
    }

    UpdateModelMatrix();

    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_pressCollision.get() != 0) {
        m_pressCollision->Update(dt);
    }
    if (m_triggerCollision.get() != 0) {
        m_triggerCollision->Update(dt);
    }
}

void Weight::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model.get() != 0) {
        ApplyScale();
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }
    if (m_pressCollision.get() != 0) {
        m_pressCollision->DrawDebug();
    }
    if (m_triggerCollision.get() != 0) {
        m_triggerCollision->DrawDebug();
    }
}

void Weight::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);

    m_baseY = m_charInfo->m_position.y;
    m_charInfo->m_position.y += m_params.height;
    m_timer = 0.0f;
    m_health = s_maxHealth;
    m_holdFlags.Clear();

    if (m_params.height <= 0.0f) {
        m_state = STATE_INACTIVE;
        m_resumeState = STATE_INACTIVE;
    } else {
        m_state = STATE_START;
        m_resumeState = STATE_START;
    }
}

void Weight::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);

        matrix.Scale(Vector3(m_params.scaleX, m_params.scaleY, m_params.scaleZ));
        m_model->SetMatrix(&matrix);
    }

    if (m_triggerCollision.get() != 0) {
        Vector3 position;
        UnkRotation3 rotation;

        if (m_owner != 0) {
            m_owner->GetPosition(&position);
            m_owner->GetRotation(&rotation);
        }

        m_triggerCollision->m_probe->SetPosition(position);
        m_triggerCollision->m_probe->SetRotation(rotation);
    }
}

void Weight::ApplyScale() {
    if (m_model.get() != 0) {
        Vector3 size = s_modelSize;
        size.x *= m_params.scaleX;
        size.y *= m_params.scaleY;
        size.z *= m_params.scaleZ;
        m_model->SetCollisionSize(0, -2, size.x, size.y, size.z);

        Vector3 offset(0.0f, size.y, 0.0f);

        m_model->SetCollisionOffset(0, &offset, -2);
    }

    if (m_pressCollision.get() != 0) {
        Vector3 size = s_pressSize;
        size.x *= m_params.scaleX;
        size.z *= m_params.scaleZ;
        m_pressCollision->m_probe->SetSize(size.x, -2, size.y, size.z);
    }

    if (m_triggerCollision.get() != 0) {
        Vector3 size = s_triggerSize;
        size.x *= m_params.scaleX;
        size.y = 0.5f * m_params.height;
        size.z *= m_params.scaleZ;
        m_triggerCollision->m_probe->SetSize(size.x, -2, size.y, size.z);

        Vector3 offset(0.0f, size.y, 0.0f);

        m_triggerCollision->m_probe->UnkSlot17(&offset, -2);
    }
}

void Weight::OnPressCollision(ColliDetectArgs &args) {
    if (m_state == STATE_FALL) {
        WeightHitContext context;

        context.m_charInfo = m_charInfo;

        Vector3 position;

        m_owner->GetPosition(&position);
        context.m_height = position.y;
        ForEachPlayerHit(args, CatchChar, &context);

        if (context.m_caught) {
            m_holdFlags.Set(0);
            m_target = context.m_target;
        }
    }
}

void Weight::OnTriggerCollision(ColliDetectArgs &args) {
    if (m_params.type == 1 && m_state == STATE_TOP_WAIT && IsTouchedByPlayer(args)) {
        m_state = STATE_FALL;
    }
}

void Weight::OnDamage(AttackCallbackParam &param) {
    if (m_state != STATE_PAUSED) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if (attack->m_kindFlags & ATTACK_KIND_JUMP) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }
        }

        param.m_result = ATTACK_RESULT_DAMAGED;
        m_health -= param.m_damage;
        if (m_health <= 0.0f) {
            m_resumeState = m_state;
            m_state = STATE_PAUSED;
            m_health = s_maxHealth;
            m_timer = m_params.intervalDamage;
        }
    } else {
        param.m_result = ATTACK_RESULT_BLOCKED;
    }
}

} // namespace Weight

extern "C" void fn_8012AC28(void) {
    RequestResource("WEIGHT.BIN", REQUEST_BIN);
}

extern "C" void fn_8012AC24(void) {}

void Weight::Weight::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);

    new Weight(parent, owner);
}

/* The names of the values of the "type" and "sw" parameters. */
static const char *s_typeLabels[2] = {"type : Piston", "type : Fall"};
static const char *s_switchLabels[2] = {"switch : disable", "switch : enable"};

/* The label callback of the descriptor's "type" and "sw" parameters (name inferred). */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    if (cursor->m_index == 0) {
        return s_typeLabels[cursor->m_value];
    }
    if (cursor->m_index == 5) {
        return s_switchLabels[cursor->m_value];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "type", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "height", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "intv upper(sec)", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "intv lower(sec)", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "intv damage(sec)", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "sw", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "scale X", 0, 0, 0, 1.0f, 1.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "scale Y", 0, 0, 0, 1.0f, 1.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "scale Z", 0, 0, 0, 1.0f, 1.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo lbl_80528344 = {
    "WEIGHT", fn_8012AC28, fn_8012AC24, Weight::Weight::Create, 0, 0, 0x19, 1, 0, 10, s_paramInfo,
};
