/* Sample (class name from RTTI): a gadget task, derived from Task directly, that registers with
 * its owner and does nothing else of its own. Its descriptor ("Sample", type 0x2586) lists one
 * Single, Hex and Uint32 parameter and thirteen Sint32 ones. File name inferred from the class. Method names marked
 * "(name inferred)" are not original. Definitions are in reverse address order (the compiler
 * emits functions last-defined first). */
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "layout_check.h"

class Sample : public Task {
  public:
    /* Registers the task with owner only when owner is not null. With a null owner m_owner is
     * left uninitialized, and Update and the destructor still read it: callers must pass an owner
     * (Create passes the one it is given, unchecked). */
    Sample(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    /* Releases the task from m_owner (fn_800C9BE8) and clears it when it is not null. */
    virtual ~Sample();
    /* With an owner: copies the owner's position to m_position when fn_800C9D0C and fn_800C9D14
     * are both true (fn_800C9D0C always returns false in this build, so this never runs), then
     * marks the task finished (flag 0x01, inferred) when fn_800C9A64 or else fn_800C996C is true. */
    virtual void Update(float dt);

    /* Creates the task under task layer 11 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);

    static const char *s_name;

    /* 0x28 */ Fn8040Vector3 m_position;
    /* 0x34 */ UnkGadgetOwner_800C9CD0 *m_owner;
};
CHECK_SIZEOF(Sample, 0x38);

const char *Sample::s_name = "Sample";

extern "C" void fn_802DF6AC(void) {}

extern "C" void fn_802DF6A8(void) {}

void Sample::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new Sample(UnkTaskManager_8001C4F8::Instance()->GetLayer(11), owner);
}

Sample::Sample(Task *parent, UnkGadgetOwner_800C9CD0 *owner) : Task(parent) {
    m_name = s_name;
    if (owner != 0) {
        m_owner = owner;
        fn_800C9CD0(m_owner, this);
    }
}

Sample::~Sample() {
    if (m_owner != 0) {
        fn_800C9BE8(m_owner);
        m_owner = 0;
    }
}

void Sample::Update(float dt) {
    if (m_owner != 0) {
        if (fn_800C9D0C(m_owner) && fn_800C9D14(m_owner)) {
            fn_800C9F14(m_owner, &m_position);
            fn_800C9CF8(m_owner);
        }
        if (fn_800C9A64(m_owner)) {
            m_flags |= 1;
        } else if (fn_800C996C(m_owner)) {
            m_flags |= 1;
        }
    }
}

/* The label callback of the last parameter: no label (behaviour from its body). */
static const char *fn_802DF4D8(UnkParamCursor_800CBC20 *cursor) {
    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {4, "Single", 0, 0, 0, 0.0f, 0.0f, 100.0f, fn_800CBC20, 0},
    {3, "Hex", 0, 0, 0x100, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {2, "Uint32", 0, 0, 100, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "Sint32", 1, 0, 100, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "Sint32", 2, 0, 100, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "Sint32", 3, 0, 100, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "Sint32", 4, 0, 100, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "Sint32", 5, 0, 100, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "Sint32", 6, 0, 100, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "Sint32", 7, 0, 100, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "Sint32", 8, 0, 100, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "Sint32", 9, 0, 100, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "Sint32", 10, 0, 100, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "Sint32", 11, 0, 100, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "Sint32", 12, 0, 100, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {1, "Sint32", 13, 0, 100, 0.0f, 0.0f, 0.0f, fn_802DF4D8, 0},
    {0},
};

GadgetTypeInfo lbl_805591D0 = {
    "Sample", fn_802DF6AC, fn_802DF6A8, Sample::Create, 0, 0, 0x2586, 1, 0, 10, s_paramInfo,
};
