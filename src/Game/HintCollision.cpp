/* The SetHintCollision gadget (behaviour in the class comment). File name inferred from the
 * class's namespace. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The callback it hands to the handle target is a boost::function object built with
 * boost::bind(&SetHintCollision::OnCollision, this, _1); its manager, invoker and copy functions
 * come from the boost headers. */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h, as
 * in SetCollision.cpp. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/HintCollision.h"
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/Target.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8005AE20.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;

namespace HintCollision {

const char *SetHintCollision::s_name = "SetHintCollision";

SetHintCollision::SetHintCollision(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : Gadget(parent, owner) {
    m_name = s_name;
    fn_800C9DBC(owner, &m_params, sizeof(m_params));
    m_charInfo = fn_8015CB88(0, 4, "SetHintColli");
    CreateCollision();
    CopyFromOwner(owner);
    CreateTarget();
    UpdateTargetPosition();

    if (m_params.appear == 1) {
        if (m_handle.get() != 0) {
            m_handle->m_probe->UnkSlot2(-1);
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
    if (m_handle.get() != 0) {
        fn_8015BE9C(m_handle.get(), dt);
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
        if (fn_8016904C(UnkManager_800CB69C::Instance(), m_comId) == 1) {
            m_state = 2;
            if (m_handle.get() != 0) {
                m_handle->m_probe->UnkSlot1(-1);
            }
            if (m_target.get() != 0) {
                m_target->SetFlags(1);
            }
        }
        break;
    case 2:
        if (m_params.appear == 0 && fn_8016904C(UnkManager_800CB69C::Instance(), m_comId) == 1) {
            m_state = 3;
        }
        break;
    case 3:
        fn_8015A794(this);
        m_flags |= 1;
        break;
    }
}

void SetHintCollision::fn_800CBC1C(float) {
    if (m_handle.get() != 0) {
        fn_8015BE64(m_handle.get());
    }
}

void SetHintCollision::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    s32 form = m_params.form;
    s32 flag = m_params.flag;

    CopyFromOwner(owner);
    UpdateTargetPosition();

    if (form != m_params.form) {
        m_handle.reset();
        CreateCollision();
    }

    if (flag != m_params.flag) {
        CreateTarget();
    }

    if (m_handle.get() != 0) {
        m_handle->m_probe->SetSize(m_params.x, -2, m_params.y, m_params.z);
    }
}

void SetHintCollision::CreateCollision() {
    /* Copied from a temporary through the copy constructor, as the original does. */
    Fn8040Vector3 halfExtents = Fn8040Vector3(1.0f, 1.0f, 1.0f);

    boost::shared_ptr<CharaColliBase> probe;

    switch (m_params.form) {
    case 0:
        probe = fn_800C7DEC(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(m_charInfo), 1.0f,
                            0x40100, 10, 0, &lbl_805E07A0);
        break;
    case 1:
        probe = fn_800C7C34(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(m_charInfo),
                            halfExtents, 0x40100, 10, 0, &lbl_805E07A0, &lbl_805E07B8, 0);
        break;
    case 2:
        probe = fn_800C7A84(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(m_charInfo), 1.0f,
                            1.0f, 0x40100, 10, 0, &lbl_805E07A0, &lbl_805E07B8, 0);
        break;
    }

    if (m_charInfo.get() != 0) {
        m_charInfo->SetField0x50(0);
    }

    m_handle = fn_8015B8C4(probe);
    m_handle->field_0x0 =
        GadgetColliDetectCallback(boost::bind(&SetHintCollision::OnCollision, this, _1));
    m_handle->m_probe->SetSize(m_params.x, -2, m_params.y, m_params.z);
}

void SetHintCollision::CopyFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    if (m_charInfo.get() != 0) {
        fn_800C9F14(owner, &m_charInfo->m_position);
        fn_800C9ED4(owner, &m_charInfo->m_rotation);
    }

    fn_800C9E50(owner, &m_comId);
    fn_800C9DBC(owner, &m_params, sizeof(m_params));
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
        m_target->SetField20(fn_8005AE20(m_params.range));
    }
}

void SetHintCollision::OnCollision(ColliDetectArgs &args) {
    if (m_hintFlags.Test(1)) {
        return;
    }

    bool hit;
    if (m_hintFlags.Test(0)) {
        hit = fn_8015B1C4(args);
    } else {
        hit = fn_8015AC84(args);
    }

    if (hit) {
        if (m_params.brunch >= 0) {
            fn_801FAF00(UnkManager_80109D64::Instance(), m_params.messageId, m_params.brunch, 0, 0);
        } else {
            /* The cases are in the order of the original's code. */
            switch (UnkManager_8006D6A8::Instance()->m_selected) {
            case MISSION_NORMAL:
                fn_801FAF00(UnkManager_80109D64::Instance(), m_params.messageId, 1, 0, 0);
                break;
            case MISSION_HERO:
                fn_801FAF00(UnkManager_80109D64::Instance(), m_params.messageId, 2, 0, 0);
                break;
            case MISSION_DARK:
                fn_801FAF00(UnkManager_80109D64::Instance(), m_params.messageId, 0, 0, 0);
                break;
            }
        }
        m_hintFlags.Set(1);
        m_state = 3;
    }
}

} // namespace HintCollision

void HintCollision::SetHintCollision::Create(UnkGadgetOwner_800C9CD0 *owner) {
    Task *parent = UnkTaskManager_8001C4F8::Instance()->GetLayer(11);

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
 * entries: the labels of "X", "Y" and "Z" follow the form last shown (behaviour inferred). The
 * tables are indexed without checks: the values must stay in the descriptor's ranges, 0-2 for
 * "form" (so also the remembered form), 0-7 for "flag" and 0-1 for "appear". */
static const char *fn_8020751C(UnkParamCursor_800CBC20 *cursor) {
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
    {1, "form", 0, 0, 2, 0.0f, 0.0f, 0.0f, fn_8020751C, 0},
    {4, "X", 0, 0, 0, 10.0f, 0.1f, 65536.0f, fn_8020751C, 0},
    {4, "Y", 0, 0, 0, 10.0f, 0.1f, 65536.0f, fn_8020751C, 0},
    {4, "Z", 0, 0, 0, 10.0f, 0.1f, 65536.0f, fn_8020751C, 0},
    {1, "Message Id", 0, 0, 0x10000, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "Brunch", static_cast<u32>(-1), static_cast<u32>(-1), 0x10000, 0.0f, 0.0f, 0.0f,
     fn_8020751C, 0},
    {4, "range", 0, 0, 0, 10.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "sec", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {1, "flag", 7, 0, 7, 0.0f, 0.0f, 0.0f, fn_8020751C, 0},
    {1, "appear", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_8020751C, 0},
    {0},
};

GadgetTypeInfo lbl_805440AC = {
    "HINT COLLISION", 0, 0, HintCollision::SetHintCollision::Create, 0, 0, 0x51, 1, 0, 10,
    s_paramInfo,
};
