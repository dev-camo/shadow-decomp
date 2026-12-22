/* SetGenerator::SetGenerator, SetGenerator::Manager, SetGenerator::SetGeneratorState, and
 * SetGenerator::FindArgs (class names from RTTI). File name inferred from the namespace/class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/DebugDisp.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/PlayerCommands.h"
#include "Game/SetAdapterState.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkGadgetOwner_800C9CD0.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/UnkObject_8027C3C4.h"
#include "Game/UnkOwnerManager_800C9B84.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "Game/WakeupByRangeEventArgs.h"
#include "boost/shared_ptr.hpp"

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the original type of this startup-
 * initialized debug sphere radius (20.0f stored into .sbss by __sinit_SetGenerator_cpp). Revisit
 * when the original startup-float wrapper type is recovered. */
static const float s_debugRadius = UnkStartupFloat_800E2570(20.0f).value;

namespace SetGenerator {

struct FindArgs : public SetAdapterEventArgs {
    FindArgs() : m_found(0) {}
    virtual ~FindArgs() {}

    /* 0x8 */ UnkGadgetOwner_800C9CD0 *m_found;
};
CHECK_SIZEOF(FindArgs, 0xC);

class SetGeneratorState : public SetAdapterState {
  public:
    SetGeneratorState() : m_num(0) {}
    virtual ~SetGeneratorState() {}

    /* 0x4 */ s32 m_num;
};
CHECK_SIZEOF(SetGeneratorState, 0x8);

static UnkGadgetOwner_800C9CD0 *fn_8027CBC4(UnkGadgetOwner_800C9CD0 *owner,
                                            SetAdapterEventArgs *args) {
    if (fn_800C9E80(owner, 0x40000) && args != 0) {
        static_cast<FindArgs *>(args)->m_found = owner;
        return 0;
    }
    return owner;
}

} // namespace SetGenerator

class UnkObjectInner_8027CB14 {
  public:
    explicit UnkObjectInner_8027CB14(UnkObjectParams_8027C3C4 &params);
    ~UnkObjectInner_8027CB14() {}
    void Update(float dt);

    /* 0x00 */ s32 m_state;
    /* 0x04 */ float m_timer;
    /* 0x08 */ UnkObjectParams_8027C3C4 m_params;
    /* 0x14 */ UnkGadgetOwner_800C9CD0 *m_targetOwner;
    /* 0x18 */ UnkBitFlags_80014E04 m_flags;
};
CHECK_SIZEOF(UnkObjectInner_8027CB14, 0x1C);

UnkObjectInner_8027CB14::UnkObjectInner_8027CB14(UnkObjectParams_8027C3C4 &params) {
    m_state = 0;
    m_timer = 0.0f;
    m_targetOwner = 0;
    m_params.comId = params.comId;
    m_params.num = params.num;
    m_params.delay = params.delay;
    m_flags.Clear();
    m_flags.Set(1);
    m_flags.Reset(0);
    if (m_params.num <= 0) {
        m_flags.Set(2);
    }
}

/* Preconditions: state 0 stores a borrowed owner pointer in m_targetOwner and uses it on later
 * frames after the delay timer expires; the found owner must remain live while the generator uses
 * it. State 1 assumes m_targetOwner is non-null (unchecked), and states 2-4 only check for null. */
void UnkObjectInner_8027CB14::Update(float dt) {
    switch (m_state) {
    case 0: {
        SetGenerator::FindArgs args;
        args.field_0x0 = m_params.comId;
        fn_800CB47C(UnkOwnerManager_800C9B84::Instance(), SetGenerator::fn_8027CBC4, &args);
        m_targetOwner = args.m_found;
        if (m_targetOwner == 0) {
            m_state = 6;
        } else {
            m_timer = m_params.delay;
            m_state = 5;
        }
        break;
    }
    case 1:
        if (m_flags.Test(0)) {
            if (m_flags.Test(1)) {
                if (fn_800C9E80(m_targetOwner, 0x20000)) {
                    m_state = 2;
                } else {
                    m_state = 4;
                }
                m_flags.Reset(1);
            } else {
                if (!fn_800C9E80(m_targetOwner, 2)) {
                    fn_800C9EB0(m_targetOwner, 0x40);
                    m_state = 2;
                } else {
                    m_state = 4;
                }
            }
        }
        break;
    case 2:
        if (m_targetOwner != 0) {
            fn_800C9E9C(m_targetOwner, 0x20000);
            m_state = 3;
        } else {
            m_state = 6;
        }
        break;
    case 3:
        if (m_targetOwner != 0) {
            Fn8040Vector3 pos;
            UnkRotation3 rot(0.0f, 0.0f, 0.0f);
            fn_800C9F14(m_targetOwner, &pos);
            fn_800C9ED4(m_targetOwner, &rot);
            fn_800C973C(m_targetOwner, new GenerateCommand(pos, rot));
        }
        m_state = 4;
        break;
    case 4:
        if (m_targetOwner != 0) {
            if (!fn_800C9E80(m_targetOwner, 1)) {
                m_timer = m_params.delay;
                m_state = 5;
                if (!m_flags.Test(2)) {
                    m_params.num--;
                    if (m_params.num <= 0) {
                        m_flags.Set(3);
                        m_state = 6;
                    }
                }
            }
        } else {
            m_state = 6;
        }
        break;
    case 5:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_state = 1;
        }
        if (!m_flags.Test(2) && m_params.num <= 0) {
            m_state = 6;
        }
        break;
    case 6:
        m_flags.Set(3);
        break;
    }
}

namespace SetGenerator {

Manager::Manager(UnkObjectParams_8027C3C4 &params)
    : field_0x0(new UnkObjectInner_8027CB14(params)) {}

/* Matching workaround: #pragma auto_inline on/reset around Manager::~Manager() keeps
 * boost::checked_delete<Manager> out of line when called from
 * checked_deleter<Manager>::operator() under GC/2.7 -inline noauto (same checked_delete-chain
 * pattern as ThrowObject/EffectTask). Revisit if compiler flags change. */
#pragma auto_inline on
Manager::~Manager() {}
#pragma auto_inline reset

void Manager::fn_8027C6A8(float dt) {
    field_0x0->Update(dt);
}

void Manager::fn_8027C67C() {
    GetImpl()->m_flags.Set(0);
}

void Manager::fn_8027C650() {
    GetImpl()->m_flags.Reset(0);
}

bool Manager::fn_8027C624() const {
    return GetImpl()->m_flags.Test(3);
}

UnkObjectInner_8027CB14 *Manager::GetImpl() const {
    return field_0x0.get();
}

s32 Manager::fn_8027C5F8() const {
    return GetImpl()->m_params.num;
}

} // namespace SetGenerator

extern "C" boost::shared_ptr<SetGenerator::Manager> fn_8027C3C4(UnkObjectParams_8027C3C4 &params) {
    boost::shared_ptr<SetGenerator::Manager> ptr =
        boost::shared_ptr<SetGenerator::Manager>(new SetGenerator::Manager(params));
    return ptr;
}

namespace SetGenerator {

struct Params {
    Params() : comId(0), id(0), num(0), delay(0.0f), scoreId(0) {}

    /* 0x00 */ s32 comId;
    /* 0x04 */ s32 id;
    /* 0x08 */ s32 num;
    /* 0x0C */ float delay;
    /* 0x10 */ s32 scoreId;
};
CHECK_SIZEOF(Params, 0x14);

class SetGenerator : public Gadget {
  public:
    SetGenerator(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~SetGenerator();
    virtual void UpdateBody(float dt);
    virtual void fn_800CBC1C(float dt);
    virtual void ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner);

    void ReadOwner(UnkGadgetOwner_800C9CD0 *owner);
    static void Create(UnkGadgetOwner_800C9CD0 *owner);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ Params m_params;
    /* 0x4C */ s32 m_state;
    /* 0x50 */ float m_timer;
    /* 0x54 */ s32 m_unused54;
    /* 0x58 */ boost::shared_ptr<Manager> m_manager;
};
CHECK_SIZEOF(SetGenerator, 0x60);

const char *SetGenerator::s_name = "SetGenerator";

SetGenerator::SetGenerator(Task *parent, UnkGadgetOwner_800C9CD0 *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = fn_8015CD90(0x88, 4);
    ReadOwner(owner);
}

/* Preconditions: when m_manager is non-null, m_owner must be non-null; if m_owner->m_adapterState
 * is non-null, it must be a SetGeneratorState and m_manager must hold a live inner implementation
 * (field_0x0 non-null) to save the remaining count. */
SetGenerator::~SetGenerator() {
    if (m_manager) {
        SetGeneratorState *state = static_cast<SetGeneratorState *>(m_owner->m_adapterState);
        if (state != 0) {
            state->m_num = m_manager->fn_8027C5F8();
        }
    }
}

/* Preconditions: state 0 assumes non-null m_owner; if m_owner->m_adapterState is non-null it is
 * cast to SetGeneratorState and read, otherwise a newly allocated SetGeneratorState is
 * dereferenced without a null check. State 0 advances to state 1 after fn_8027C3C4 regardless of
 * whether the outer Manager or its inner UnkObjectInner_8027CB14 allocation succeeded. State 1
 * requires both m_manager and its inner implementation (field_0x0) to be non-null. */
void SetGenerator::UpdateBody(float dt) {
    switch (m_state) {
    case 0: {
        UnkObjectParams_8027C3C4 params;
        params.comId = m_params.comId;
        params.num = m_params.num;
        params.delay = m_params.delay;

        UnkGadgetOwner_800C9CD0 *owner = m_owner;
        if (owner->m_adapterState != 0) {
            params.num = static_cast<SetGeneratorState *>(owner->m_adapterState)->m_num;
        } else {
            SetGeneratorState *state = new SetGeneratorState();
            state->m_num = m_params.num;
            params.num = state->m_num;
            fn_800C9930(owner, state);
        }

        m_manager = fn_8027C3C4(params);
        m_state = 1;
        break;
    }
    case 1:
        if (fn_8016904C(UnkManager_800CB69C::Instance(), m_params.id) == 1) {
            m_manager->fn_8027C67C();
        } else {
            m_manager->fn_8027C650();
        }
        m_manager->fn_8027C6A8(dt);
        if (m_manager->fn_8027C624()) {
            if (m_owner != 0) {
                s32 comId;
                fn_800C9E50(m_owner, &comId);
                if (comId > 0) {
                    fn_801690D0(UnkManager_800CB69C::Instance(), comId, 1);
                }
            }
            fn_8015A794(this);
            m_flags |= 1;
        }
        break;
    case 6:
        break;
    }
}

/* Precondition: m_charInfo must be non-null. */
void SetGenerator::fn_800CBC1C(float dt) {
    fn_802E0E84(&m_charInfo->m_position, lbl_805F1370, s_debugRadius);
}

void SetGenerator::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    ReadOwner(owner);
}

/* Preconditions: owner and m_charInfo must be non-null. */
void SetGenerator::ReadOwner(UnkGadgetOwner_800C9CD0 *owner) {
    fn_800C9F14(owner, &m_charInfo->m_position);
    fn_800C9ED4(owner, &m_charInfo->m_rotation);
    fn_800C9DBC(owner, &m_params, sizeof(m_params));
    m_state = 0;
    m_unused54 = 0;
    m_timer = 0.0f;
}

} // namespace SetGenerator

extern "C" void fn_8027BF70(void) {}
extern "C" void fn_8027BF6C(void) {}

void SetGenerator::SetGenerator::Create(UnkGadgetOwner_800C9CD0 *owner) {
    Task *parent = UnkTaskManager_8001C4F8::Instance()->GetLayer(11);
    new SetGenerator(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {1, "ComId", 0, 0, 0xFF, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "Id", 0, 0, 0xFF, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "num", 0, 0, 0x10000, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {4, "delay", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {1, "scoreId", 0, 0, 0x10000, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {0},
};

GadgetTypeInfo lbl_8054DDB8 = {
    "SET GENERATOR",
    fn_8027BF70,
    fn_8027BF6C,
    SetGenerator::SetGenerator::Create,
    0,
    0,
    0x2593,
    1,
    0,
    10,
    s_paramInfo,
};
