/* Sample (class name from RTTI): a gadget task, derived from Task directly, that registers with
 * its owner and does nothing else of its own. Its descriptor ("Sample", type 0x2586) lists one
 * Single, Hex and Uint32 parameter and thirteen Sint32 ones. File name inferred from the class. Method names marked
 * "(name inferred)" are not original. Definitions are in reverse address order (the compiler
 * emits functions last-defined first). */
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/TaskManager.h"
#include "layout_check.h"

class Sample : public Task {
  public:
    /* Registers the task with owner only when owner is not null. With a null owner m_owner is
     * left uninitialized, and Update and the destructor still read it: callers must pass an owner
     * (Create passes the one it is given, unchecked). */
    Sample(Task *parent, SetAdapter *owner);
    /* Releases the task from m_owner (SetAdapter::DetachTask) and clears it when it is not null. */
    virtual ~Sample();
    /* With an owner: copies the owner's position to m_position when SetAdapter::IsEditing and
     * SetAdapter::IsChanged are both true (SetAdapter::IsEditing always returns false in this
     * build, so this never runs), then finishes the task when SetAdapter::MustFinish or else
     * SetAdapter::IsOutOfRange is true. */
    virtual void Update(float dt);

    /* The descriptor's load hook; does nothing (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the task under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    static const char *s_name;

    /* 0x28 */ Vector3 m_position;
    /* 0x34 */ SetAdapter *m_owner;
};
CHECK_SIZEOF_GC(Sample, 0x38);
CHECK_SIZEOF_PS2(Sample, 0x50);

const char *Sample::s_name = "Sample";

void Sample::Initialize() {}

void Sample::Finalize() {}

void Sample::Create(SetAdapter *owner) {
    new Sample(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

Sample::Sample(Task *parent, SetAdapter *owner) : Task(parent) {
    m_name = s_name;
    if (owner) {
        m_owner = owner;
        m_owner->AttachTask(this);
    }
}

Sample::~Sample() {
    if (m_owner) {
        m_owner->DetachTask();
        m_owner = 0;
    }
}

void Sample::Update(float dt) {
    if (m_owner) {
        if (m_owner->IsEditing() && m_owner->IsChanged()) {
            m_owner->GetPosition(&m_position);
            m_owner->ClearChanged();
        }
        if (m_owner->MustFinish()) {
            Finish();
        } else if (m_owner->IsOutOfRange()) {
            Finish();
        }
    }
}

/* The label callback of the last parameter; returns null (name inferred). */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "Single", 0, 0, 0, 0.0f, 0.0f, 100.0f, GetParamName, 0},
    {PARAM_HEX, "Hex", 0, 0, 0x100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_UINT32, "Uint32", 0, 0, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Sint32", 1, 0, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Sint32", 2, 0, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Sint32", 3, 0, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Sint32", 4, 0, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Sint32", 5, 0, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Sint32", 6, 0, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Sint32", 7, 0, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Sint32", 8, 0, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Sint32", 9, 0, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Sint32", 10, 0, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Sint32", 11, 0, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Sint32", 12, 0, 100, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "Sint32", 13, 0, 100, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_sampleGadgetTypeInfo = {
    "Sample", Sample::Initialize, Sample::Finalize, Sample::Create, 0, 0, 0x2586, 1, 0,
    10,       s_paramInfo,
};
