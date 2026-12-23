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
#include "Game/GadgetTypeInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

namespace Container {

const char *ContainerUnbreak::s_name = "ContainerUnbreak";

ContainerUnbreak::ContainerUnbreak(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : Gadget(parent, owner), m_kind(0) {
    m_name = s_name;
    fn_800C9DBC(owner, &m_kind, sizeof(m_kind));
    m_charInfo = fn_8015CD90(4, 4);
    fn_8015CF7C(m_charInfo.get());
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&ContainerUnbreak::OnCommand, this, _1));
    m_model = fn_8015F9D8(RESOURCE_COMMON_GADGET, 0xCD);
    m_modelKind = m_kind;
    m_model->fn_80162A68(m_modelKind, 1);
    m_model->fn_80161F08("col", boost::weak_ptr<CharInfo>(m_charInfo));
    m_state = STATE_START;
    ReadOwner(m_owner);
    UpdateModelMatrix();
}

ContainerUnbreak::~ContainerUnbreak() {}

void ContainerUnbreak::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->fn_80162FB0(dt);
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

    case STATE_FINISHED:
        fn_800C9B34(m_owner);
        m_flags |= 1;
        break;
    }

    UpdateModelMatrix();
}

void ContainerUnbreak::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    ReadOwner(owner);

    if (m_model.get() != 0) {
        if (m_kind != m_modelKind) {
            m_modelKind = m_model->fn_801625D8(m_kind, 0);
            m_kind = m_modelKind;
            fn_800C9D68(owner, &m_kind, sizeof(m_kind));
        }
        UpdateModelMatrix();
        m_model->fn_8016108C();
    }
}

void ContainerUnbreak::ReadOwner(UnkGadgetOwner_800C9CD0 *owner) {
    fn_800C9F14(owner, &m_charInfo->m_position);
    fn_800C9ED4(owner, &m_charInfo->m_rotation);
    fn_800C9DBC(owner, &m_kind, sizeof(m_kind));
    m_charInfo->m_position.y += 10.0f;
    m_state = STATE_START;
}

void ContainerUnbreak::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Fn8040Matrix34 matrix;

        fn_8040C148(&matrix, &lbl_805E0720);
        fn_8040B59C(&matrix, m_charInfo->m_position);
        fn_8040B848(&matrix, m_charInfo->m_rotation.y);
        m_model->fn_801633DC(&matrix);
    }
}

void ContainerUnbreak::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case 0x17: { /* SetTransparentCommand */
        SetTransparentCommand &transparent = static_cast<SetTransparentCommand &>(command);

        if (transparent.m_alpha < 1.0f) {
            if (m_model.get() != 0) {
                fn_8015FDD8(m_model.get(), transparent.m_alpha);
            }
        } else {
            if (m_model.get() != 0) {
                fn_8015FD10(m_model.get());
            }
        }
        break;
    }
    }
}

} // namespace Container

/* The descriptor's first hook: adds the resource 0xCD to the resource list (fn_8006B50C with 1). */
extern "C" void fn_800FBDEC(void) {
    fn_8006B50C(0xCD, 1);
}

/* The descriptor's second hook: does nothing. */
extern "C" void fn_800FBDE8(void) {}

void Container::ContainerUnbreak::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new ContainerUnbreak(UnkTaskManager_8001C4F8::Instance()->GetLayer(11), owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {1, "kind", 0, 0, 2, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {0},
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
