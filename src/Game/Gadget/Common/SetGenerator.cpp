/* SetGenerator::SetGenerator, SetGenerator::Manager, SetGenerator::SetGeneratorState, and
 * SetGenerator::FindArgs (class names from RTTI). File name inferred from the namespace/class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Set/SetAdapterState.h"
#include "Game/System/BitSet.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Gadget/Common/SetGeneratorManager.h"
#include "Game/Set/SetManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Gadget/Common/SetControl.h"
#include "boost/shared_ptr.hpp"

/* The radius of the generator's debug sphere (name inferred). */
static const float s_debugRadius = MetersToUnits(2.0f);

namespace SetGenerator {

class FindArgs : public SetAdapterEventArgs {
  public:
    FindArgs() : m_found(0) {}
    virtual ~FindArgs() {}

    /* 0x8 */ SetAdapter *m_found;
};
CHECK_SIZEOF(FindArgs, 0xC);

class SetGeneratorState : public SetAdapterState {
  public:
    SetGeneratorState() : m_num(0) {}
    virtual ~SetGeneratorState() {}

    /* 0x4 */ s32 m_num;
};
CHECK_SIZEOF(SetGeneratorState, 0x8);

/* SetManager::ForEachAdapter callback that records the first generator target (name inferred). */
static SetAdapter *FindGeneratorTarget(SetAdapter *owner, SetAdapterEventArgs *args) {
    if (owner->TestFlags(SetAdapter::FLAG_GENERATOR_TARGET) && args) {
        static_cast<FindArgs *>(args)->m_found = owner;
        return 0;
    }
    return owner;
}

/* Implementation object owned by SetGenerator::Manager (class, enum and member names inferred). */
class ManagerImpl {
  public:
    /* One byte in the PS2 release (SLUS-21261), so an enumeration in the original (0x548B04,
     * 0x548E9C; range 0..6). */
    enum State {
        STATE_FIND_TARGET = 0,
        STATE_WAIT_ENABLE = 1,
        STATE_WAKE_TARGET = 2,
        STATE_SEND_GENERATE = 3,
        STATE_WAIT_TARGET_INACTIVE = 4,
        STATE_WAIT_DELAY = 5,
        STATE_FINISHED = 6
    };

    enum FlagBit { FLAG_ENABLED = 0, FLAG_FIRST_SPAWN = 1, FLAG_UNLIMITED = 2, FLAG_FINISHED = 3 };

    explicit ManagerImpl(ManagerParams &params);
    ~ManagerImpl() {}
    void Update(float dt);

    /* 0x00 */ State m_state;
    /* 0x04 */ float m_timer;
    /* 0x08 */ ManagerParams m_params;
    /* 0x14 */ SetAdapter *m_targetOwner;
    /* 0x18 */ BitSet32 m_flags;
};
CHECK_SIZEOF(ManagerImpl, 0x1C);

ManagerImpl::ManagerImpl(ManagerParams &params) {
    m_state = STATE_FIND_TARGET;
    m_timer = 0.0f;
    m_targetOwner = 0;
    m_params.comId = params.comId;
    m_params.num = params.num;
    m_params.delay = params.delay;
    m_flags.Clear();
    m_flags.Set(FLAG_FIRST_SPAWN);
    m_flags.Reset(FLAG_ENABLED);
    if (m_params.num <= 0) {
        m_flags.Set(FLAG_UNLIMITED);
    }
}

/* Preconditions: STATE_FIND_TARGET stores a borrowed owner pointer in m_targetOwner and uses it on
 * later frames after the delay timer expires; the found owner must remain live while the generator
 * uses it. STATE_WAIT_ENABLE assumes m_targetOwner is non-null (unchecked), and STATE_WAKE_TARGET,
 * STATE_SEND_GENERATE and STATE_WAIT_TARGET_INACTIVE only check for null. */
void ManagerImpl::Update(float dt) {
    switch (m_state) {
    case STATE_FIND_TARGET: {
        FindArgs args;
        args.m_comId = m_params.comId;
        SetManager::Instance()->ForEachAdapter(FindGeneratorTarget, &args);
        m_targetOwner = args.m_found;
        if (!m_targetOwner) {
            m_state = STATE_FINISHED;
        } else {
            m_timer = m_params.delay;
            m_state = STATE_WAIT_DELAY;
        }
        break;
    }
    case STATE_WAIT_ENABLE:
        if (m_flags.Test(FLAG_ENABLED)) {
            if (m_flags.Test(FLAG_FIRST_SPAWN)) {
                if (m_targetOwner->TestFlags(SetAdapter::FLAG_ASLEEP)) {
                    m_state = STATE_WAKE_TARGET;
                } else {
                    m_state = STATE_WAIT_TARGET_INACTIVE;
                }
                m_flags.Reset(FLAG_FIRST_SPAWN);
            } else {
                if (!m_targetOwner->TestFlags(SetAdapter::FLAG_HAS_TASK)) {
                    m_targetOwner->SetFlags(SetAdapter::FLAG_REACTIVATE);
                    m_state = STATE_WAKE_TARGET;
                } else {
                    m_state = STATE_WAIT_TARGET_INACTIVE;
                }
            }
        }
        break;
    case STATE_WAKE_TARGET:
        if (m_targetOwner) {
            m_targetOwner->ClearFlags(SetAdapter::FLAG_ASLEEP);
            m_state = STATE_SEND_GENERATE;
        } else {
            m_state = STATE_FINISHED;
        }
        break;
    case STATE_SEND_GENERATE:
        if (m_targetOwner) {
            Vector3 pos;
            Angle3 rot;
            m_targetOwner->GetPosition(&pos);
            m_targetOwner->GetRotation(&rot);
            m_targetOwner->SendCommand(new GenerateCommand(pos, rot));
        }
        m_state = STATE_WAIT_TARGET_INACTIVE;
        break;
    case STATE_WAIT_TARGET_INACTIVE:
        if (m_targetOwner) {
            if (!m_targetOwner->TestFlags(SetAdapter::FLAG_ACTIVE)) {
                m_timer = m_params.delay;
                m_state = STATE_WAIT_DELAY;
                if (!m_flags.Test(FLAG_UNLIMITED)) {
                    m_params.num--;
                    if (m_params.num <= 0) {
                        m_flags.Set(FLAG_FINISHED);
                        m_state = STATE_FINISHED;
                    }
                }
            }
        } else {
            m_state = STATE_FINISHED;
        }
        break;
    case STATE_WAIT_DELAY:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_state = STATE_WAIT_ENABLE;
        }
        if (!m_flags.Test(FLAG_UNLIMITED) && m_params.num <= 0) {
            m_state = STATE_FINISHED;
        }
        break;
    case STATE_FINISHED:
        m_flags.Set(FLAG_FINISHED);
        break;
    }
}

Manager::Manager(ManagerParams &params) : m_impl(new ManagerImpl(params)) {}

Manager::~Manager() {}

void Manager::Update(float dt) {
    m_impl->Update(dt);
}

void Manager::Enable() {
    GetImpl()->m_flags.Set(ManagerImpl::FLAG_ENABLED);
}

void Manager::Disable() {
    GetImpl()->m_flags.Reset(ManagerImpl::FLAG_ENABLED);
}

bool Manager::IsFinished() const {
    return GetImpl()->m_flags.Test(ManagerImpl::FLAG_FINISHED);
}

ManagerImpl *Manager::GetImpl() const {
    return m_impl.get();
}

s32 Manager::GetRemainingCount() const {
    return GetImpl()->m_params.num;
}

boost::shared_ptr<Manager> CreateManager(ManagerParams &params) {
    boost::shared_ptr<Manager> ptr = boost::shared_ptr<Manager>(new Manager(params));
    return ptr;
}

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
    /* One byte in the PS2 release (SLUS-21261), so an enumeration in the original (0x548394,
     * 0x548414, 0x5484B0; enumerator names inferred). */
    enum State { STATE_INIT = 0, STATE_RUNNING = 1, STATE_DONE = 6 };

    SetGenerator(Task *parent, SetAdapter *owner);
    virtual ~SetGenerator();
    virtual void UpdateBody(float dt);
    virtual void UpdateDebug(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    void ReadOwner(SetAdapter *owner);
    /* Gadget type hooks (names inferred). */
    static void Initialize();
    static void Finalize();
    static void Create(SetAdapter *owner);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ Params m_params;
    /* 0x4C */ State m_state;
    /* 0x50 */ float m_timer;
    /* 0x54 */ s32 m_unused54;
    /* 0x58 */ boost::shared_ptr<Manager> m_manager;
};
CHECK_SIZEOF(SetGenerator, 0x60);

const char *SetGenerator::s_name = "SetGenerator";

SetGenerator::SetGenerator(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SET_GENERATOR, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);
}

/* Preconditions: when m_manager is non-null, m_owner must be non-null; if m_owner->m_adapterState
 * is non-null, it must be a SetGeneratorState and m_manager must hold a live implementation object
 * (m_impl non-null) to save the remaining count. */
SetGenerator::~SetGenerator() {
    if (m_manager) {
        SetGeneratorState *state = static_cast<SetGeneratorState *>(m_owner->m_adapterState);
        if (state) {
            state->m_num = m_manager->GetRemainingCount();
        }
    }
}

/* Preconditions: STATE_INIT assumes non-null m_owner; if m_owner->m_adapterState is non-null it is
 * cast to SetGeneratorState and read, otherwise a newly allocated SetGeneratorState is
 * dereferenced without a null check. STATE_INIT advances to STATE_RUNNING after CreateManager
 * regardless of whether the outer Manager or its ManagerImpl allocation succeeded. STATE_RUNNING
 * requires both m_manager and its implementation object (m_impl) to be non-null. */
void SetGenerator::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_INIT: {
        ManagerParams params;
        params.comId = m_params.comId;
        params.num = m_params.num;
        params.delay = m_params.delay;

        SetAdapter *owner = m_owner;
        if (owner->m_adapterState != 0) {
            params.num = static_cast<SetGeneratorState *>(owner->m_adapterState)->m_num;
        } else {
            SetGeneratorState *state = new SetGeneratorState();
            state->m_num = m_params.num;
            params.num = state->m_num;
            owner->SetState(state);
        }

        m_manager = CreateManager(params);
        m_state = STATE_RUNNING;
        break;
    }
    case STATE_RUNNING:
        if (SwitchManager::Instance()->GetState(m_params.id) == 1) {
            m_manager->Enable();
        } else {
            m_manager->Disable();
        }
        m_manager->Update(dt);
        if (m_manager->IsFinished()) {
            if (m_owner) {
                s32 comId;
                m_owner->GetComId(&comId);
                if (comId > 0) {
                    SwitchManager::Instance()->SetState(comId, 1);
                }
            }
            Deactivate();
            Finish();
        }
        break;
    case STATE_DONE:
        break;
    }
}

/* Precondition: m_charInfo must be non-null. */
void SetGenerator::UpdateDebug(float dt) {
    DrawDebugSphere(m_charInfo->m_position, s_debugRadius, g_colorGreen);
}

void SetGenerator::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
}

/* Preconditions: owner and m_charInfo must be non-null. */
void SetGenerator::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_state = STATE_INIT;
    m_unused54 = 0;
    m_timer = 0.0f;
}

void SetGenerator::Initialize() {}

void SetGenerator::Finalize() {}

void SetGenerator::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);
    new SetGenerator(parent, owner);
}

} // namespace SetGenerator

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "ComId", 0, 0, 255, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Id", 0, 0, 255, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "num", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "delay", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "scoreId", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

/* Descriptor for the "SET GENERATOR" gadget type (name inferred). */
GadgetTypeInfo g_setGeneratorGadgetTypeInfo = {
    "SET GENERATOR",
    SetGenerator::SetGenerator::Initialize,
    SetGenerator::SetGenerator::Finalize,
    SetGenerator::SetGenerator::Create,
    0,
    0,
    0x2593,
    1,
    0,
    10,
    s_paramInfo,
};
