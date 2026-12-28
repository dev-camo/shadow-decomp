/* The HINTRING gadget (class described in Game/HintRing.h). File name inferred from the class's
 * namespace. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The model's collision callback and the draw layer's callback are boost::function objects built
 * with boost::bind(&SetHintRing::method, this, _1); their managers, invokers and copy functions
 * come from the boost headers. */
/* Matching workaround: the unit's .data holds the base lists of the type records of TNumEdit's and
 * CharaColliBase's derived classes, which TNumEdit.h and CharaColliBaseCharInfo.h emit through
 * their stand-in inline functions (see TNumEdit.h). The three headers come first, in the order of
 * what they put in the unit's .rodata: the TNumEdit names, the axes, then the zero templates of
 * ToRwV3d.h (USA (GUPE8P) 0x804BB9B0), which CharaColliBaseCharInfo.h includes through
 * RangeBase.h, and the CharaColliBase names. Revisit when the original inline functions or their
 * real callers are recovered. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/FrameRotationAxes.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCallback.h"
#include "Game/HintRing.h"
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/GadgetCharCollision.h"
#include "Game/CameraManager.h"
#include "Game/MissionManager.h"
#include "Game/MessageManager.h"
#include "Game/SwitchManager.h"
#include "Game/UnkRegistry_8010A458.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/UnkString_8004F888.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::Camera::CameraManager;

const char *HintRing::SetHintRing::s_name = "SetHintRing";

HintRing::SetHintRing::SetHintRing(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_CONTAINER, CharInfo::CATEGORY_GADGET);

    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, "HINTRING.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&SetHintRing::OnCollision, this, _1));

    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Opeq));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&SetHintRing::OnDraw, this, _1));

    m_clump = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET, "HINTRING01.DFF"));
    UnkRegistry_8010A458::Instance()->Register("HintRing", m_clump);

    ReadOwner(owner);
    CreateTarget();
    UpdateModelMatrix();
}

HintRing::SetHintRing::~SetHintRing() {
    UnkRegistry_8010A458::Instance()->Unregister("HintRing");

    if (m_target.get() != 0) {
        fn_801E7108(m_target);
    }
}

void HintRing::SetHintRing::UpdateBody(float dt) {
    if (m_flags.Test(3)) {
        m_flags.Set(4);
    } else {
        m_flags.Reset(4);
    }

    m_flags.Reset(3);

    if (m_model.get() != 0) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case 0:
        m_state = 1;
        break;

    case 1:
        if (m_comId > 0 && SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_flags.Reset(0);
        } else {
            m_flags.Set(0);
        }

        if (!m_flags.Test(0) && !m_flags.Test(2)) {
            if (m_model.get() != 0) {
                m_model->Hide();
            }

            m_flags.Set(2);
        }

        if (m_flags.Test(0) && m_flags.Test(2)) {
            if (m_model.get() != 0) {
                m_model->Show();
            }

            m_flags.Reset(2);
        }
        break;

    case 2:
        if (MessageManager::Instance()->IsFinished(m_messageId)) {
            m_flags.Set(0);
            m_flags.Reset(5);
            m_state = 1;
        }
        break;

    case 3:
        /* Nothing in this file stores 3 in m_state, but the original switch tests for it. */
        break;
    }
}

void HintRing::SetHintRing::ResetFromOwner(SetAdapter *owner) {
    s32 navi = m_params.navi;

    ReadOwner(owner);
    UpdateModelMatrix();

    if (navi != m_params.navi) {
        CreateTarget();
    }

    if (m_model.get() != 0) {
        m_model->DrawDebug();
    }
}

void HintRing::SetHintRing::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_state = 0;
    m_messageId = 0;
    m_flags.Clear();
    m_flags.Set(0);
}

void HintRing::SetHintRing::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);
    }

    if (m_target.get() != 0) {
        fn_800CCE38(m_target.get(), m_charInfo->m_position);
    }
}

void HintRing::SetHintRing::CreateTarget() {
    m_target.reset();
    m_flags.Set(1);

    switch (m_params.navi) {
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

    /* 7 is "navi None"; the original's jump table covers 0 to 7, and 7 shares the code of the
     * values above 7. */
    case 7:
    default:
        m_flags.Reset(1);
        break;
    }

    if (m_target.get() != 0) {
        m_target->SetRange(MetersToUnits(m_params.range));
    }
}

void HintRing::SetHintRing::OnCollision(ColliDetectArgs &args) {
    if (m_flags.Test(0)) {
        if (m_flags.Test(1) ? IsTouchedByPlayerOrNpc(args) : IsTouchedByPlayer(args)) {
            m_flags.Set(3);

            if (!m_flags.Test(5) && !m_flags.Test(4)) {
                m_messageId = 0;

                if (m_params.branchId >= 0) {
                    m_messageId = MessageManager::Instance()->EntryMessage(m_params.messageId,
                                                                           m_params.branchId, 1, 0);
                } else {
                    switch (MissionManager::Instance()->m_selected) {
                    case Mission::Type::Normal:
                        m_messageId =
                            MessageManager::Instance()->EntryMessage(m_params.messageId, 1, 1, 0);
                        break;

                    case Mission::Type::Hero:
                        m_messageId =
                            MessageManager::Instance()->EntryMessage(m_params.messageId, 2, 1, 0);
                        break;

                    case Mission::Type::Dark:
                        m_messageId =
                            MessageManager::Instance()->EntryMessage(m_params.messageId, 0, 1, 0);
                        break;
                    }
                }

                if (m_messageId != -1) {
                    AudioManager::Instance()->Play(0xE01B, 0, 0);
                    m_flags.Set(5);
                    m_state = 2;
                }
            }
        }
    }
}

void HintRing::SetHintRing::OnDraw(RednerDrawArgs &args) {
    if (!m_flags.Test(2)) {
        RwSphere sphere;

        sphere.radius = 10.0f;
        sphere.center.x = m_charInfo->m_position.x;
        sphere.center.y = m_charInfo->m_position.y;
        sphere.center.z = m_charInfo->m_position.z;

        if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, &sphere)) {
            RwFrame *frame = static_cast<RwFrame *>(m_clump->object.parent);
            Angle3 angles = CameraManager::Instance()->GetAngles(0);

            RotateZ(frame, rwCOMBINEREPLACE, angles.z);
            RotateX(frame, rwCOMBINEPOSTCONCAT, angles.x);
            RotateY(frame, rwCOMBINEPOSTCONCAT, angles.y);
            RwFrameTranslate(frame, &sphere.center, rwCOMBINEPOSTCONCAT);
            RpClumpRender(m_clump);
        }
    }
}

extern "C" void fn_801099C8(void) {
    RequestResource("HINTRING.BIN", REQUEST_BIN);
}

extern "C" void fn_801099C4(void) {}

void HintRing::SetHintRing::Create(SetAdapter *owner) {
    new SetHintRing(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

/* The labels of the "Brunch" parameter: for a value of 0 or more, and for a negative value. */
static const char *s_branchLabels[2] = {"Brunch Id", "Brunch Id -> Auto"};

/* The labels of the "navi" parameter's values 0 to 7. */
static const char *s_naviLabels[8] = {"navi H",   "navi D",   "navi E",     "navi H+D",
                                      "navi H+E", "navi D+E", "navi H+D+E", "navi None"};

/* The label callback of the descriptor's "Brunch" and "navi" parameters (name inferred). The "navi"
 * value is not range-checked. */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    if (cursor->m_index == 1) {
        if (cursor->m_value >= 0) {
            return s_branchLabels[0];
        }

        return s_branchLabels[1];
    }

    if (cursor->m_index == 4) {
        return s_naviLabels[cursor->m_value];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "Message Id", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Brunch", -1, -1, 65536, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "range", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "sec", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "navi", 7, 0, 7, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo lbl_80526490 = {
    "HINTRING", fn_801099C8, fn_801099C4, HintRing::SetHintRing::Create, 0, 0, 0x11, 1,
    0,          10,          s_paramInfo,
};
