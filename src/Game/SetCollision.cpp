/* The SetCollision gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The callbacks it hands to m_charCollision are boost::function objects built with
 * boost::bind(&SetCollision::method, this, _1); their manager, invoker and copy functions come from
 * the boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCollision.h"
#include "Game/SetCollision.h"
#include "Game/CharInfo.h"
#include "Game/DebugMissionClearCollision.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/StageActionManager.h"
#include "Game/SwitchManager.h"
#include "Game/CharaColliManager.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;

namespace SetCollision {

const char *SetCollision::s_name = "SetCollision";

SetCollision::SetCollision(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));
    m_state = STATE_START;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_NONE, CharInfo::CATEGORY_GADGET, "SetCollision");
    CreateCollision();
    CopyFromOwner(owner);

    if (m_params.appear == APPEAR_ON_SWITCH && m_charCollision.get() != 0) {
        m_charCollision->m_probe->UnkSlot2(-1);
    }
}

SetCollision::~SetCollision() {}

void SetCollision::UpdateBody(float dt) {
    if (m_charCollision.get() != 0) {
        m_charCollision->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        if (m_params.appear == DISAPPEAR_ON_SWITCH) {
            m_state = STATE_ACTIVE;
        } else {
            m_state = STATE_WAIT_APPEAR;
        }
        break;
    case STATE_WAIT_APPEAR:
        if (SwitchManager::Instance()->GetState(m_params.id) == 1) {
            m_state = STATE_ACTIVE;
            if (m_charCollision.get() != 0) {
                m_charCollision->m_probe->UnkSlot1(-1);
            }
        }
        break;
    case STATE_ACTIVE:
        if (m_params.appear == DISAPPEAR_ON_SWITCH &&
            SwitchManager::Instance()->GetState(m_params.id) == 1) {
            m_state = STATE_FINISHED;
        }
        break;
    case STATE_FINISHED:
        Deactivate();
        Finish();
        break;
    }
}

void SetCollision::UpdateDebug(float) {
    if (m_charCollision.get() != 0) {
        m_charCollision->DrawDebug();
    }
}

void SetCollision::ResetFromOwner(SetAdapter *owner) {
    s32 form = m_params.form;
    s32 kind = m_params.kind;

    CopyFromOwner(owner);

    if (form != m_params.form || kind != m_params.kind) {
        m_charCollision.reset();
        CreateCollision();
    }

    if (m_charCollision.get() != 0) {
        m_charCollision->m_probe->SetSize(m_params.x, m_params.y, m_params.z, -2);
    }
}

void SetCollision::CreateCollision() {
    /* Copied from a temporary through the copy constructor, as the original does. */
    Vector3 halfExtents = Vector3(1.0f, 1.0f, 1.0f);

    boost::shared_ptr<CharaColliBase> probe;
    int flags = 0;
    int group = CULLING_GROUP_GADGET;
    CharInfo::Id charInfoId = CharInfo::ID_NONE;

    switch (m_params.kind) {
    case KIND_GUARD:
        flags = 0x102;
        group = CULLING_GROUP_GADGET;
        break;
    case KIND_NOT_AVAILABLE:
    case KIND_START:
    case KIND_GOAL:
    case KIND_OFF:
        flags = 0x40100;
        group = CULLING_GROUP_TRIGGER;
        break;
    case KIND_DAMAGE:
        flags = 0x104;
        group = CULLING_GROUP_GADGET;
        break;
    case KIND_DEAD:
        flags = 0x120;
        group = CULLING_GROUP_GADGET;
        break;
    case KIND_CHAOS_CONTROL_CANCEL_ON:
        flags = 0x40100;
        group = CULLING_GROUP_TRIGGER;
        charInfoId = CharInfo::ID_CHAOS_CONTROL_CANCEL_ON;
        break;
    case KIND_CHAOS_CONTROL_CANCEL_OFF:
        flags = 0x40100;
        group = CULLING_GROUP_TRIGGER;
        charInfoId = CharInfo::ID_CHAOS_CONTROL_CANCEL_OFF;
        break;
    case KIND_CHAOS_CONTROL_STOP:
        flags = 0x40100;
        group = CULLING_GROUP_TRIGGER;
        charInfoId = CharInfo::ID_CHAOS_CONTROL_STOP;
        break;
    case KIND_FLY_END:
        flags = 0x40100;
        group = CULLING_GROUP_TRIGGER;
        charInfoId = CharInfo::ID_FLY_END;
        break;
    case KIND_LAUNCH_CONTINUE:
        flags = 0x40100;
        group = CULLING_GROUP_TRIGGER;
        charInfoId = CharInfo::ID_LAUNCH_CONTINUE;
        break;
    case KIND_NO_INPUT:
        flags = 0x40100;
        group = CULLING_GROUP_TRIGGER;
        charInfoId = CharInfo::ID_NO_INPUT;
        break;
    }

    switch (m_params.form) {
    case FORM_SPHERE:
        probe = CharaColliManagerSingleton::Instance()->CreateSphere(m_charInfo, 1.0f, flags, group,
                                                                     0, g_zeroVector);
        break;
    case FORM_BOX:
        probe = CharaColliManagerSingleton::Instance()->CreateBox(m_charInfo, halfExtents, flags,
                                                                  group, 0, g_zeroVector,
                                                                  g_zeroRotation, ROTATE_ORDER_XYZ);
        break;
    case FORM_CYLINDER:
        probe = CharaColliManagerSingleton::Instance()->CreateCylinder(
            m_charInfo, 1.0f, 1.0f, flags, group, 0, g_zeroVector, g_zeroRotation,
            ROTATE_ORDER_XYZ);
        break;
    }

    if (m_charInfo.get() != 0) {
        m_charInfo->SetId(charInfoId);
    }

    m_charCollision = CreateGadgetCharCollision(probe);

    switch (m_params.kind) {
    case KIND_NOT_AVAILABLE:
        m_charCollision->m_collisionCallback = GadgetColliDetectCallback(
            boost::bind(&SetCollision::OnCollisionNotAvailable, this, _1));
        break;
    case KIND_START:
        m_charCollision->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&SetCollision::OnCollisionStart, this, _1));
        break;
    case KIND_GOAL:
        m_charCollision->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&SetCollision::OnCollisionGoal, this, _1));
        break;
    case KIND_OFF:
        m_charCollision->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&SetCollision::OnCollisionOff, this, _1));
        break;
    }

    m_charCollision->m_probe->SetSize(m_params.x, m_params.y, m_params.z, -2);
}

void SetCollision::CopyFromOwner(SetAdapter *owner) {
    if (m_charInfo.get() != 0) {
        owner->GetPosition(&m_charInfo->m_position);
        owner->GetRotation(&m_charInfo->m_rotation);
    }

    owner->GetParams(&m_params, sizeof(m_params));
}

void SetCollision::OnCollisionNotAvailable(ColliDetectArgs &args) {}

void SetCollision::OnCollisionStart(ColliDetectArgs &args) {
    if (m_state == STATE_ACTIVE && IsTouchedByPlayerOrNpc(args.m_hits)) {
        SwitchManager::Instance()->SetState(m_params.id, 1);
        m_state = STATE_FINISHED;
    }
}

void SetCollision::OnCollisionGoal(ColliDetectArgs &args) {
    if (m_state == STATE_ACTIVE && IsTouchedByPlayerOrNpc(args.m_hits)) {
        StageActionManager::Instance()->ChangeEntry(StageAction::Goal, false);
        m_state = STATE_FINISHED;
    }
}

void SetCollision::OnCollisionOff(ColliDetectArgs &args) {
    if (m_state == STATE_ACTIVE && IsTouchedByPlayerOrNpc(args.m_hits)) {
        SwitchManager::Instance()->SetState(m_params.id, 0);
        m_state = STATE_FINISHED;
    }
}

} // namespace SetCollision

void SetCollision::SetCollision::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SetCollision(parent, owner);
}

/* The names of the values of the "kind", "form" and "appear" parameters, and the labels of "X",
 * "Y" and "Z" for each form. */
static const char *s_kindLabels[13] = {
    "Guard",
    "Not Available",
    "Start",
    "Damage",
    "Dead",
    "ChaosControlCancelOn",
    "ChaosControlCancelOff",
    "ChaosControlStop",
    "FlyEnd",
    "LaunchContinue",
    "NoInput",
    "Goal",
    "Off",
};
static const char *s_formLabels[3] = {"Sphere", "Box", "Cylinder"};
static const char *s_xLabels[3] = {"Radius", "Width", "Radius"};
static const char *s_yLabels[3] = {"", "Height", ""};
static const char *s_zLabels[3] = {"", "Depth", "Height"};
static const char *s_appearLabels[3] = {"Disappear", "Appear", "No Use"};

/* The label callback of the descriptor's "kind", "form", "X", "Y", "Z" and "appear" entries (name
 * inferred): the labels of "X", "Y" and "Z" follow the form last shown. The kind last shown is
 * stored but not read. */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    static s32 s_kind = 0;
    static s32 s_form = 0;

    if (cursor->m_index == 0) {
        s_kind = cursor->m_value;
        return s_kindLabels[s_kind];
    } else if (cursor->m_index == 1) {
        s_form = cursor->m_value;
        return s_formLabels[s_form];
    } else if (cursor->m_index == 2) {
        return s_xLabels[s_form];
    } else if (cursor->m_index == 3) {
        return s_yLabels[s_form];
    } else if (cursor->m_index == 4) {
        return s_zLabels[s_form];
    } else if (cursor->m_index == 6) {
        return s_appearLabels[cursor->m_value];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "kind", 0, 0, 12, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "form", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "X", 0, 0, 0, 10.0f, 0.1f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "Y", 0, 0, 0, 10.0f, 0.1f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "Z", 0, 0, 0, 10.0f, 0.1f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINT32, "Id", 0, 0, 255, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "appear", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_setCollisionGadgetTypeInfo = {
    "SETCOLLISION", 0, 0, SetCollision::SetCollision::Create, 0, 0, 0x50, 1, 0, 10, s_paramInfo,
};
