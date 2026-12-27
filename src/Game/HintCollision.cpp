/* The SetHintCollision gadget (behaviour in the class comment). File name inferred from the class's
 * namespace. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The callback it hands to m_charCollision is a boost::function object built with
 * boost::bind(&SetHintCollision::OnCollision, this, _1); its manager, invoker and copy functions
 * come from the boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h, as
 * in SetCollision.cpp. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/HintCollision.h"
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/Target.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/MissionManager.h"
#include "Game/SwitchManager.h"
#include "Game/CharaColliManager.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;

namespace HintCollision {

const char *SetHintCollision::s_name = "SetHintCollision";

SetHintCollision::SetHintCollision(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_NONE, CharInfo::CATEGORY_GADGET, "SetHintColli");
    CreateCollision();
    CopyFromOwner(owner);
    CreateTarget();
    UpdateTargetPosition();

    if (m_params.appear == 1) {
        if (m_charCollision.get() != 0) {
            m_charCollision->m_probe->UnkSlot2(-1);
        }
        if (m_target.get() != 0) {
            m_target->ClearFlags(1);
        }
    }
}

SetHintCollision::~SetHintCollision() {
    fn_801E7108(m_target);
}

void SetHintCollision::UpdateBody(float dt) {
    if (m_charCollision.get() != 0) {
        m_charCollision->Update(dt);
    }

    switch (m_state) {
    case 0:
        if (m_params.appear == 0) {
            m_state = 2;
        } else {
            m_state = 1;
        }
        break;
    case 1:
        if (SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = 2;
            if (m_charCollision.get() != 0) {
                m_charCollision->m_probe->UnkSlot1(-1);
            }
            if (m_target.get() != 0) {
                m_target->SetFlags(1);
            }
        }
        break;
    case 2:
        if (m_params.appear == 0 && SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_state = 3;
        }
        break;
    case 3:
        Deactivate();
        Finish();
        break;
    }
}

void SetHintCollision::UpdateDebug(float) {
    if (m_charCollision.get() != 0) {
        m_charCollision->DrawDebug();
    }
}

void SetHintCollision::ResetFromOwner(SetAdapter *owner) {
    s32 form = m_params.form;
    s32 flag = m_params.flag;

    CopyFromOwner(owner);
    UpdateTargetPosition();

    if (form != m_params.form) {
        m_charCollision.reset();
        CreateCollision();
    }

    if (flag != m_params.flag) {
        CreateTarget();
    }

    if (m_charCollision.get() != 0) {
        m_charCollision->m_probe->SetSize(m_params.x, -2, m_params.y, m_params.z);
    }
}

void SetHintCollision::CreateCollision() {
    /* Copied from a temporary through the copy constructor, as the original does. */
    Vector3 halfExtents = Vector3(1.0f, 1.0f, 1.0f);

    boost::shared_ptr<CharaColliBase> probe;

    switch (m_params.form) {
    case 0:
        probe = CharaColliManagerSingleton::Instance()->CreateSphere(m_charInfo, 1.0f, 0x40100, 10,
                                                                     0, g_zeroVector);
        break;
    case 1:
        probe = CharaColliManagerSingleton::Instance()->CreateBox(m_charInfo, halfExtents, 0x40100,
                                                                  10, 0, g_zeroVector,
                                                                  g_zeroRotation, ROTATE_ORDER_XYZ);
        break;
    case 2:
        probe = CharaColliManagerSingleton::Instance()->CreateCylinder(
            m_charInfo, 1.0f, 1.0f, 0x40100, 10, 0, g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
        break;
    }

    if (m_charInfo.get() != 0) {
        m_charInfo->SetId(CharInfo::ID_NONE);
    }

    m_charCollision = CreateGadgetCharCollision(probe);
    m_charCollision->m_collisionCallback =
        GadgetColliDetectCallback(boost::bind(&SetHintCollision::OnCollision, this, _1));
    m_charCollision->m_probe->SetSize(m_params.x, -2, m_params.y, m_params.z);
}

void SetHintCollision::CopyFromOwner(SetAdapter *owner) {
    if (m_charInfo.get() != 0) {
        owner->GetPosition(&m_charInfo->m_position);
        owner->GetRotation(&m_charInfo->m_rotation);
    }

    owner->GetComId(&m_comId);
    owner->GetParams(&m_params, sizeof(m_params));
    m_state = 0;
    m_hintFlags.Clear();
}

void SetHintCollision::UpdateTargetPosition() {
    if (m_target.get() != 0) {
        fn_800CCE38(m_target.get(), m_charInfo->m_position);
    }
}

void SetHintCollision::CreateTarget() {
    m_target.reset();
    m_hintFlags.Set(0);

    switch (m_params.flag) {
    case 0:
        m_target = fn_801E72DC(0x200000);
        break;
    case 1:
        m_target = fn_801E72DC(0x400000);
        break;
    case 2:
        break;
    case 3:
        m_target = fn_801E72DC(0x600000);
        break;
    case 4:
        m_target = fn_801E72DC(0x200000);
        break;
    case 5:
        m_target = fn_801E72DC(0x400000);
        break;
    case 6:
        m_target = fn_801E72DC(0x600000);
        break;
    case 7:
    default:
        m_hintFlags.Reset(0);
        break;
    }

    if (m_target.get() != 0) {
        m_target->SetRange(MetersToUnits(m_params.range));
    }
}

void SetHintCollision::OnCollision(ColliDetectArgs &args) {
    if (m_hintFlags.Test(1)) {
        return;
    }

    bool hit;
    if (m_hintFlags.Test(0)) {
        hit = IsTouchedByPlayerOrNpc(args);
    } else {
        hit = IsTouchedByPlayer(args);
    }

    if (hit) {
        if (m_params.brunch >= 0) {
            UnkManager_80109D64::Instance()->EntryMessage(m_params.messageId, m_params.brunch, 0,
                                                          0);
        } else {
            /* The cases are in the order of the original's code. */
            switch (MissionManager::Instance()->m_selected) {
            case MISSION_NORMAL:
                UnkManager_80109D64::Instance()->EntryMessage(m_params.messageId, 1, 0, 0);
                break;
            case MISSION_HERO:
                UnkManager_80109D64::Instance()->EntryMessage(m_params.messageId, 2, 0, 0);
                break;
            case MISSION_DARK:
                UnkManager_80109D64::Instance()->EntryMessage(m_params.messageId, 0, 0, 0);
                break;
            }
        }
        m_hintFlags.Set(1);
        m_state = 3;
    }
}

} // namespace HintCollision

void HintCollision::SetHintCollision::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);

    new SetHintCollision(parent, owner);
}

/* The names of the values of the "form", "Brunch", "flag" and "appear" parameters, and the
 * labels of "X", "Y" and "Z" for each form. */
static const char *s_formLabels[3] = {"Sphere", "Box", "Cylinder"};
static const char *s_xLabels[3] = {"Radius", "Width", "Radius"};
static const char *s_yLabels[3] = {"Not in Used", "Height", "Not in Used"};
static const char *s_zLabels[3] = {"Not in Used", "Depth", "Height"};
static const char *s_flagLabels[8] = {"H", "D", "E", "H+D", "H+E", "D+E", "H+D+E", "None"};
static const char *s_brunchLabels[2] = {"Brunch Id", "Brunch Id -> Auto"};
static const char *s_appearLabels[2] = {"Disappear", "Appear"};

/* The label callback of the descriptor's "form", "X", "Y", "Z", "Brunch", "flag" and "appear"
 * entries (name inferred): the labels of "X", "Y" and "Z" follow the form last shown. The tables
 * are indexed without checks: the values must stay in the descriptor's ranges, 0-2 for "form" (so
 * also the remembered form), 0-7 for "flag" and 0-1 for "appear". */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    static s32 s_form = 0;

    if (cursor->m_index == 0) {
        s_form = cursor->m_value;
        return s_formLabels[s_form];
    } else if (cursor->m_index == 1) {
        return s_xLabels[s_form];
    } else if (cursor->m_index == 2) {
        return s_yLabels[s_form];
    } else if (cursor->m_index == 3) {
        return s_zLabels[s_form];
    } else if (cursor->m_index == 5) {
        if (cursor->m_value >= 0) {
            return s_brunchLabels[0];
        }
        return s_brunchLabels[1];
    } else if (cursor->m_index == 8) {
        return s_flagLabels[cursor->m_value];
    } else if (cursor->m_index == 9) {
        return s_appearLabels[cursor->m_value];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "form", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "X", 0, 0, 0, 10.0f, 0.1f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "Y", 0, 0, 0, 10.0f, 0.1f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "Z", 0, 0, 0, 10.0f, 0.1f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINT32, "Message Id", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Brunch", -1, -1, 65536, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "range", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "sec", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "flag", 7, 0, 7, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINT32, "appear", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_hintCollisionGadgetTypeInfo = {
    "HINT COLLISION", 0, 0, HintCollision::SetHintCollision::Create, 0, 0, 0x51, 1, 0, 10,
    s_paramInfo,
};
