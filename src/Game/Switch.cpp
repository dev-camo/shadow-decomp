/* The Switch gadget (class described in Game/Switch.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The callbacks it hands to the model and to the attack object are boost::function objects built
 * with boost::bind(&Switch::method, this, _1); their manager, invoker and copy functions come from
 * the boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/Switch.h"
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/SwitchManager.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

namespace Switch {

const char *Switch::s_name = "Switch";

Switch::Switch(Task *parent, SetAdapter *owner) : Gadget(parent, owner), m_type(0) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SWITCH, CharInfo::CATEGORY_GADGET);

    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, 0xE1);
    m_model->CreateModel(0, 0);
    m_onModel = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, 0xE1);
    m_onModel->CreateModel(1, 0);
    m_offModel = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, 0xE1);
    m_offModel->CreateModel(2, 0);

    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionStartCallback =
        ColliDetectCallback(boost::bind(&Switch::OnTouch, this, _1));
    m_model->m_collisionEndCallback =
        ColliDetectCallback(boost::bind(&Switch::OnRelease, this, _1));

    boost::weak_ptr<CharaColliAttack> attackWeak = m_model->CreateAttack(0);

    if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback = AttackCallback(boost::bind(&Switch::OnDamage, this, _1));
    }

    m_target = fn_801E72DC(0x800);
    m_comId = 0;
    ReadOwner(m_owner);
    UpdateModelMatrix();
    ShowState();
}

Switch::~Switch() {
    fn_801E7108(m_target);
}

void Switch::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }

    m_flags.Reset(0);
}

void Switch::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model.get() != 0) {
        m_model->DrawDebug();
    }
}

void Switch::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    owner->GetParams(&m_type, sizeof(m_type));
    m_flags.Clear();
}

void Switch::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);

    if (m_model.get() != 0) {
        m_model->SetMatrix(&matrix);
    }

    if (m_onModel.get() != 0) {
        m_onModel->SetMatrix(&matrix);
    }

    if (m_offModel.get() != 0) {
        m_offModel->SetMatrix(&matrix);
    }

    if (m_target.get() != 0) {
        Vector3 position = m_charInfo->m_position;

        position.y += 5.0f;
        fn_800CCE38(m_target.get(), position);
    }
}

void Switch::OnTouch(ColliDetectArgs &args) {
    if (m_flags.Test(0)) {
        return;
    }

    switch (m_type) {
    case TYPE_ON_OFF:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            SwitchManager::Instance()->SetState(m_comId, 0);
        } else {
            SwitchManager::Instance()->SetState(m_comId, 1);
        }

        AudioManager::Instance()->Play(0xE016, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
        break;

    /* Matching workaround: the two cases repeat the same code, as the original does (it has a
     * copy of the block for each, at 0x80123428 and 0x8012346C); one block under both labels is
     * 20 words shorter. Revisit if the two cases turn out to differ in a way this code hides. */
    case TYPE_ON_TOUCH:
        if (SwitchManager::Instance()->GetState(m_comId) != 1) {
            SwitchManager::Instance()->SetState(m_comId, 1);
            AudioManager::Instance()->Play(0xE016, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
        }
        break;

    case TYPE_ON_ALWAYS:
        if (SwitchManager::Instance()->GetState(m_comId) != 1) {
            SwitchManager::Instance()->SetState(m_comId, 1);
            AudioManager::Instance()->Play(0xE016, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
        }
        break;
    }

    ShowState();
    m_flags.Set(0);
}

void Switch::OnRelease(ColliDetectArgs &args) {
    /* Matching workaround: the switch lists all three values of the "type" parameter, the same
     * three that OnTouch switches on (OnDamage switches on TYPE_ON_OFF and TYPE_ON_ALWAYS), and the
     * TYPE_ON_OFF and TYPE_ON_ALWAYS cases are empty: a release changes nothing for those types.
     * The empty cases are there only because they give the original's comparison tree
     * (0x80123340-0x80123350: cmpwi 1, a beq to the TYPE_ON_TOUCH code, then bge, b and a second b
     * past the switch). With the TYPE_ON_TOUCH case alone the function is 0x50 bytes against the
     * original's 0x58 (2 words shorter), and an if is 0x4C. Revisit if another form gives the same
     * tree. */
    switch (m_type) {
    case TYPE_ON_OFF:
        break;
    case TYPE_ON_TOUCH:
        SwitchManager::Instance()->SetState(m_comId, 0);
        break;
    case TYPE_ON_ALWAYS:
        break;
    }

    ShowState();
}

void Switch::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;

    if (m_flags.Test(0)) {
        return;
    }

    if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
        if ((attack->m_kindFlags & (ATTACK_KIND_BULLET | ATTACK_KIND_EXPLOSION)) == 0) {
            /* Matching workaround: the result is stored again here, as in the original (stw at
             * 0x80123204 and again at 0x80123268); without this store OnDamage is 2 words shorter.
             * Revisit when the original form of this check is known. */
            param.m_result = ATTACK_RESULT_BLOCKED;
            return;
        }
    }

    param.m_result = ATTACK_RESULT_DAMAGED;

    switch (m_type) {
    case TYPE_ON_OFF:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            SwitchManager::Instance()->SetState(m_comId, 0);
        } else {
            SwitchManager::Instance()->SetState(m_comId, 1);
        }
        break;

    case TYPE_ON_ALWAYS:
        SwitchManager::Instance()->SetState(m_comId, 1);
        break;
    }

    ShowState();
    m_flags.Set(0);
}

void Switch::ShowState() {
    if (SwitchManager::Instance()->GetState(m_comId) == 1) {
        m_onModel->Show();
        m_offModel->Hide();
    } else {
        m_onModel->Hide();
        m_offModel->Show();
    }
}

} // namespace Switch

extern "C" void fn_8012315C(void) {
    RequestResourceByIndex(0xE1, REQUEST_BIN);
}

extern "C" void fn_80123158(void) {}

void Switch::Switch::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);

    new Switch(parent, owner);
}

/* The names of the values of the "type" parameter. */
static const char *s_typeLabels[3] = {"type : OnOff", "type : OnTouch", "type : OnAlways"};

/* The label callback of the descriptor's parameter (name inferred). */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    if (cursor->m_index == 0) {
        return s_typeLabels[cursor->m_value];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "type", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo lbl_80527B40 = {
    "SWITCH", fn_8012315C, fn_80123158, Switch::Switch::Create, 0, 0, 0x15, 1, 0, 10, s_paramInfo,
};
