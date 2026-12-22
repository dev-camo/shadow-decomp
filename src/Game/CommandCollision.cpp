#include "Game/CommandCollision.h"

#include "Game/CharaColliBase.h"
#include "Game/GadgetCharInfo.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"

namespace {

static const Fn8040Vector3 s_defaultBoxSize(30.0f, 15.0f, 20.0f);

} // namespace

namespace CommandCollision {

/* Matching workaround: defined inline here rather than in include/Game/CommandCollision.h so
 * CommandCollision.cpp emits the recovered weak/inline bodies without shifting anonymous @NNN
 * numbering in other translation units that include CommandCollision.h (such as BKTankColi.cpp).
 * Only CommandCollision.cpp calls these five methods; revisit if another TU calls them directly. */
inline Params::Params()
    : m_x(1.0f), m_y(1.0f), m_z(1.0f), m_type(0), field_0x10(1.0f), field_0x14(0.0f) {}

inline UnkCallbackSlot_8025E1BC::UnkCallbackSlot_8025E1BC() {}

inline UnkCallbackSlot_8025E1BC::~UnkCallbackSlot_8025E1BC() {}

inline bool UnkCallbackSlot_8025E1BC::IsEmpty() const {
    return m_callback.empty();
}

inline void UnkCallbackSlot_8025E1BC::Invoke(Args &args) {
    if (!m_callback.empty()) {
        m_callback(args);
    }
}

const char *CommandCollision::s_name = "CommandCollision";

CommandCollision::CommandCollision(Task *parent, UnkGadgetOwner_800C9CD0 *owner, int arg2)
    : Gadget(parent, owner) {
    m_name = s_name;
    fn_800C9DBC(owner, &m_params, sizeof(m_params));
    m_charInfo = fn_8015CB88(0x3E, 4, s_name);

    {
        Fn8040Vector3 size = s_defaultBoxSize;
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe =
            fn_800C7C34(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(m_charInfo), size,
                        0x40000, arg2, 0, &lbl_805E07A0, &lbl_805E07B8, 0);
        m_handle = fn_8015B8C4(probe);
        m_handle->field_0x0 =
            GadgetColliDetectCallback(boost::bind(&CommandCollision::OnColliDetect, this, _1));
        m_handle->m_probe->SetSize(m_params.m_x, -2, m_params.m_y, m_params.m_z);
    }

    ReadOwner(owner);
}

CommandCollision::~CommandCollision() {}

void CommandCollision::UpdateBody(float dt) {
    if (m_handle.get() != 0) {
        fn_8015BE9C(m_handle.get(), dt);
    }

    switch (m_state) {
    case 0:
        m_state = 1;
        break;
    case 1:
        if (m_comId > 0 && fn_8016904C(UnkManager_800CB69C::Instance(), m_comId) == 1) {
            m_flags.Set(0);
        }
        if (m_flags.Test(0)) {
            m_state = 2;
        }
        break;
    case 2:
        fn_8015A794(this);
        Task::m_flags |= 1;
        break;
    }
}

void CommandCollision::fn_800CBC1C(float dt) {
    (void)dt;
    if (m_handle.get() != 0) {
        fn_8015BE64(m_handle.get());
    }
}

void CommandCollision::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    ReadOwner(owner);
    if (m_handle.get() != 0) {
        m_handle->m_probe->SetSize(m_params.m_x, -2, m_params.m_y, m_params.m_z);
        fn_8015BE64(m_handle.get());
    }
}

void CommandCollision::ReadOwner(UnkGadgetOwner_800C9CD0 *owner) {
    fn_800C9F14(owner, &m_charInfo->m_position);
    fn_800C9ED4(owner, &m_charInfo->m_rotation);
    fn_800C9DBC(owner, &m_params, sizeof(m_params));
    fn_800C9E50(owner, &m_comId);
    m_state = 0;
    m_flags.Clear();
}

void CommandCollision::OnColliDetect(ColliDetectArgs &args) {
    if (!m_callback.IsEmpty() && !m_flags.Test(0)) {
        Args callbackArgs;
        callbackArgs.m_detectArgs = &args;
        callbackArgs.m_params = &m_params;
        callbackArgs.m_flags = &m_flags;
        m_callback.Invoke(callbackArgs);
    }
}

} // namespace CommandCollision
