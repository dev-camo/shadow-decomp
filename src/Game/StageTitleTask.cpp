/* StageTitleTask and the stage title display that owns it (file name inferred from the class name
 * in RTTI). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/StageTitleTask.h"
#include "Game/Singleton.h"
#include "Game/TPjsCsd.h"
#include "Game/Task.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkLayer_8004DFB0.h"
#include <cstdio>
#include <cstring>
#include <dolphin/types.h>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* StageTitleTask (class name from RTTI, base Task, vtable at USA 0x8054417C): the task that keeps
 * the stage title updating and drawing while it shows. It holds no state of its own; its update
 * drives the UnkObject_80208D4C singleton. */
class StageTitleTask : public Task {
  public:
    /* Creates the task under render level 15. */
    StageTitleTask() : Task(fn_80046178()->m_levels[15]) {
        m_name = "StageTitleTask";
    }
    virtual ~StageTitleTask();
    /* Updates the stage title singleton (UnkObject_80208D4C::Update); deltaTime is unused. */
    virtual void Update(f32 deltaTime);
};
CHECK_SIZEOF(StageTitleTask, 0x28);

bool UnkObject_80208D4C::Load(int stage) {
    /* Room for the 30-character directory and base name, any int stage, a three-character
     * language suffix and ".txd"; the language index must be 0-5 (the table has six entries). */
    char textures[0x80];

    if (m_state != 0) {
        return false;
    }
    m_state = 4;
    if (lbl_8057D6A0.field_0xA8.field_0x9) {
        return false;
    }
    sprintf(textures, "csdFiles/stageTitle/StageTitle%04d%s.txd", stage,
            lbl_8051D528[lbl_8057D6A0.field_0x58.field_0x0]);
    UnkFileManager_800371D8 *files = fn_800371D8();
    if (!files->field_0x4(textures)) {
        return false;
    }
    if (m_csd.fn_8003F938("csdFiles/stageTitle/StageTitle", textures)) {
        strcpy(m_csd.m_sceneName, "StageTitle");
        m_csd.fn_8003E414(1, true);
        m_csd.fn_8003E414(2, false);
        m_csd.fn_8003FB10();
        m_state = 1;
        m_csd.fn_8003FE2C();
        return true;
    }
    return false;
}

bool UnkObject_80208D4C::Update() {
    switch (m_state) {
    case 0:
        return false;
    case 1:
        m_csd.fn_8003FE2C();
        m_csd.fn_8003FDF4();
        break;
    case 2:
        m_csd.fn_8003FB10();
        m_state = 3;
        /* fall through */
    case 3:
        if (!m_csd.field_0x50) {
            Reset();
        } else {
            m_csd.fn_8003FE2C();
            m_csd.fn_8003FDF4();
        }
        break;
    case 4:
        break;
    }
    return true;
}

void UnkObject_80208D4C::Start() {
    if (m_state != 0) {
        m_state = 2;
        if (m_task == 0) {
            m_task = new StageTitleTask();
        }
    }
}

void UnkObject_80208D4C::Reset() {
    m_csd.fn_8003E490();
    m_state = 0;
    if (m_task != 0) {
        m_task->m_flags |= 1;
        m_task = 0;
    }
}

UnkObject_80208D4C::UnkObject_80208D4C() : m_state(0) {}

StageTitleTask::~StageTitleTask() {}

void StageTitleTask::Update(f32) {
    Singleton<UnkObject_80208D4C, CreateStatic<UnkObject_80208D4C> >::Instance()->Update();
}
