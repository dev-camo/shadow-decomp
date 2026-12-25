/* The set object manager (UnkOwnerManager_800C9B84) and the task that updates it. File name
 * inferred from the task's class, which is known from RTTI. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first).
 *
 * The borders (USA (GUPE8P) 0x800CB3AC-0x800CBA58) are inferred. The manager calls small functions
 * of the set objects, fn_800CA2A4 for example, which GC/2.7 would expand if they were in this file.
 * The PS2 release (SLUS-21261) has the function that follows here, fn_800CBA58, far from the
 * manager (0x40D920 and 0x2DAFA0). */
#include "Game/SetManagerTask.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/SetDataControl.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/UnkOwnerManager_800C9B84.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_800CB244.h"
#include "Game/fn_80177CF8.h"
#include "Game/fn_8040_vector_types.h"

UnkOwnerManager_800C9B84::UnkOwnerManager_800C9B84() {
    field_0x0 = new SetDataControl;
    field_0x4 = 1;
}

UnkOwnerManager_800C9B84::~UnkOwnerManager_800C9B84() {
    if (field_0x0 != 0) {
        delete field_0x0;
        field_0x0 = 0;
    }
    field_0x4 = 0;
}

extern "C" {

void fn_800CB86C(UnkOwnerManager_800C9B84 *manager, int stageNumber, int stageIndex) {
    char commonPath[32];
    char difficultyPath[32];
    char normalPath[32];
    char path[32];

    InitializeSetAdapterFlags();
    manager->field_0x0->LoadBitTable("setid.bin");
    manager->field_0x0->fn_800CA408(lbl_8052B080, stageIndex);
    fn_800CB2D4(commonPath, sizeof(commonPath), stageNumber);
    manager->field_0x0->Load(commonPath);
    if (lbl_8057D6A0.field_0xCC.field_0x59 != 0) {
        fn_800CB274(difficultyPath, sizeof(difficultyPath), stageNumber);
        manager->field_0x0->fn_800CAD04(difficultyPath, SetAdapter::FLAG_HARD_SET,
                                        SetAdapter::FLAG_COMMON_SET | SetAdapter::FLAG_NORMAL_SET |
                                            SetAdapter::FLAG_DS1_SET);
    } else {
        fn_800CB2A4(normalPath, sizeof(normalPath), stageNumber);
        manager->field_0x0->fn_800CAD04(normalPath, SetAdapter::FLAG_NORMAL_SET,
                                        SetAdapter::FLAG_COMMON_SET | SetAdapter::FLAG_HARD_SET |
                                            SetAdapter::FLAG_DS1_SET);
    }
    fn_800CB244(path, sizeof(path), stageNumber);
    manager->field_0x0->fn_800CAD04(path, SetAdapter::FLAG_DS1_SET,
                                    SetAdapter::FLAG_COMMON_SET | SetAdapter::FLAG_NORMAL_SET |
                                        SetAdapter::FLAG_HARD_SET);
    manager->field_0x0->fn_800CA398(lbl_8052B080);
    manager->field_0x0->m_types = lbl_8052B080;
    manager->field_0x0->SetUpSetAdapter();
    manager->field_0x4 = 1;
}

void fn_800CB820(UnkOwnerManager_800C9B84 *manager) {
    manager->field_0x0->fn_800CA338(lbl_8052B080);
    manager->field_0x0->fn_800CAB50();
    manager->field_0x0->fn_800CAB08();
    FinalizeSetAdapterFlags();
}

void fn_800CB7E0(UnkOwnerManager_800C9B84 *manager) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_800CA258();
        manager->field_0x4 = 0;
    }
}

void fn_800CB798(UnkOwnerManager_800C9B84 *manager) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_800CA1E0();
        manager->field_0x4 = 1;
    }
    fn_801691F4(UnkManager_800CB69C::Instance());
}

void fn_800CB758(UnkOwnerManager_800C9B84 *manager) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_800CA194();
        manager->field_0x4 = 0;
    }
}

void fn_800CB654(UnkOwnerManager_800C9B84 *manager) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_800CA0CC();
        manager->field_0x4 = 1;
    }
    fn_80169174(UnkManager_800CB69C::Instance());
}

void fn_800CB594(UnkOwnerManager_800C9B84 *manager, float dt) {
    if (manager->field_0x4 != 0 && manager->field_0x0 != 0 && fn_80177CF8() &&
        UnkResourceManager_800122D4::Instance()->m_loadingCount == 0) {
        if (lbl_8057D6A0.field_0xA8.field_0xA != 0) {
            const Vector3 &position0 = UnkManager_80009548::Instance()->GetStart(0);
            const Vector3 &position1 = UnkManager_80009548::Instance()->GetStart(1);
            manager->field_0x0->fn_800CA644(&position0, &position1);
        } else {
            const Vector3 &position = UnkManager_80009548::Instance()->GetStart(0);
            manager->field_0x0->fn_800CA820(&position);
        }
    }
}

SetAdapter *fn_800CB560(UnkOwnerManager_800C9B84 *manager, int id) {
    if (manager->field_0x0 != 0) {
        return manager->field_0x0->fn_800CA2A4(id);
    }
    return 0;
}

void fn_800CB534(UnkOwnerManager_800C9B84 *manager, int id, SetAdapter *owner) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_800CA9C8(id, owner);
    }
}

void fn_800CB508(UnkOwnerManager_800C9B84 *manager) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_800CA098();
    }
}

void fn_800CB4D8(UnkOwnerManager_800C9B84 *manager) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_800CA070();
    }
    SuspendSetAdapters();
}

void fn_800CB4A8(UnkOwnerManager_800C9B84 *manager) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_800CA048();
    }
    ResumeSetAdapters();
}

void fn_800CB47C(UnkOwnerManager_800C9B84 *manager, UnkSetAdapterCallback_800CB47C callback,
                 SetAdapterEventArgs *args) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_800C9F68(callback, args);
    }
}

} // extern "C"

const char *SetManagerTask::s_name = "SetManagerTask";

SetManagerTask::SetManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
}

SetManagerTask::~SetManagerTask() {}

void SetManagerTask::Update(float dt) {
    fn_800CB594(UnkOwnerManager_800C9B84::Instance(), dt);
}
