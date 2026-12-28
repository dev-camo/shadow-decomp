/* The UNBRK_CONTAINER gadget (class described in Game/ContainerUnbreak.h). File name inferred
 * from the class name. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * The command handler is a boost::function object built with
 * boost::bind(&ContainerUnbreak::OnCommand, this, _1); its manager, invoker and copy functions
 * come from the boost headers. */
#include "Game/ContainerUnbreak.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/CommonGadgetFile.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/CharCommonCommand.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

namespace Container {

const char *ContainerUnbreak::s_name = "ContainerUnbreak";

ContainerUnbreak::ContainerUnbreak(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_kind(0) {
    m_name = s_name;
    owner->GetParams(&m_kind, sizeof(m_kind));
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_CONTAINER, CharInfo::CATEGORY_GADGET);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&ContainerUnbreak::OnCommand, this, _1));
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, CommonGadgetFile::CONTAINERUNBREAK_BIN);
    m_modelKind = m_kind;
    m_model->CreateModel(m_modelKind, 1);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));
    m_state = STATE_START;
    ReadOwner(m_owner);
    UpdateModelMatrix();
}

ContainerUnbreak::~ContainerUnbreak() {}

void ContainerUnbreak::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        if (m_behavior.get() == 0) {
            m_behavior = boost::shared_ptr<ContainerBehavior>(
                new ContainerBehavior(&m_charInfo->m_position, m_model));
        } else {
            m_behavior->Reset(&m_charInfo->m_position, &m_charInfo->m_rotation);
        }
        m_state = STATE_WAITING;
        break;

    case STATE_WAITING:
        if (m_behavior.get() != 0) {
            m_charInfo->m_position.y -= 10.0f;
            m_behavior->SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
            m_behavior->Update();
            m_behavior->GetPosition(&m_charInfo->m_position);
            m_charInfo->m_position.y += 10.0f;
        }
        break;

    case STATE_UNUSED_2:
        break;

    case STATE_FINISHED:
        m_owner->Deactivate();
        Finish();
        break;
    }

    UpdateModelMatrix();
}

void ContainerUnbreak::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);

    if (m_model.get() != 0) {
        if (m_kind != m_modelKind) {
            m_modelKind = m_model->ChangeModel(m_kind, 0);
            m_kind = m_modelKind;
            owner->SetParams(&m_kind, sizeof(m_kind));
        }
        UpdateModelMatrix();
        m_model->DrawDebug();
    }
}

void ContainerUnbreak::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_kind, sizeof(m_kind));
    m_charInfo->m_position.y += 10.0f;
    m_state = STATE_START;
}

void ContainerUnbreak::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

void ContainerUnbreak::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_SET_TRANSPARENT: {
        SetTransparentCommand &transparent = static_cast<SetTransparentCommand &>(command);

        if (transparent.m_alpha < 1.0f) {
            if (m_model.get() != 0) {
                m_model->SetOpacity(transparent.m_alpha);
            }
        } else {
            if (m_model.get() != 0) {
                m_model->ResetOpacity();
            }
        }
        break;
    }
    }
}

} // namespace Container

/* The descriptor's first hook: adds CONTAINERUNBREAK.BIN to the resource requests
 * (RequestResourceByIndex with REQUEST_BIN). */
extern "C" void fn_800FBDEC(void) {
    RequestResourceByIndex(CommonGadgetFile::CONTAINERUNBREAK_BIN, REQUEST_BIN);
}

/* The descriptor's second hook: does nothing. */
extern "C" void fn_800FBDE8(void) {}

void Container::ContainerUnbreak::Create(SetAdapter *owner) {
    new ContainerUnbreak(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "kind", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo lbl_805257A4 = {
    "UNBRK_CONTAINER",
    fn_800FBDEC,
    fn_800FBDE8,
    Container::ContainerUnbreak::Create,
    0,
    0,
    0xB,
    1,
    0,
    10,
    s_paramInfo,
};
