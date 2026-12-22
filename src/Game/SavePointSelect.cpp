/* SavePointSelect: the checkpoint selection screen that the SAVEPOINT gadget opens, its task and
 * the checkpoint count it is set up with (class names from RTTI; the file name is inferred from
 * them). Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
/* The four TNumEdit type names open the original's .rodata, so TNumEdit.h is included first.
 * Matching workaround: the header's stand-in inline functions (see TNumEdit.h) emit those names,
 * but also three base lists (0x24 bytes) at the start of .data and RTTI records in .sdata. The
 * original has neither here, unlike ArkLaser and BAGunShip, so what put the names into this file
 * is unknown. Revisit when the code that emits only the names is found. */
#include "Game/TNumEdit.h"
#include "Game/SavePointSelect.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/Gadget.h"
#include "Game/GiCsdHelpers.h"
#include "Game/Render.h"
#include "Game/Singleton.h"
#include "Game/TCsdSystem.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkManager_80117578.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/WakeupByRangeEventArgs.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_803560C8.h"
#include "Game/UnkOwnerManager_800C9B84.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <cstdio>
#include <dolphin/types.h>

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;
using Chao::CSD::Vector2;
using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* The scenes of the screen's CSD projects (names inferred): the frame, one checkpoint icon per
 * project and the marker on the current checkpoint. */
static const char *s_boxScene = "Box";
static const char *s_iconScene = "Icons";
static const char *s_shadowScene = "Shadow";

/* Whether fn_80330CC4 found a CHECKPOINT file for the stage (name inferred). */
static bool s_hasCheckpointFile;
/* The number of checkpoints fn_80330CC4 counted (name inferred). */
static int s_checkpointCount;

namespace SavePointSelect {

/* SavePointSelect::EventArgs (class name from RTTI, with SetAdapterEventArgs as its only base):
 * the argument of fn_80330E54, which counts the owners of kind 5 in m_count (name inferred). */
class EventArgs : public SetAdapterEventArgs {
  public:
    EventArgs() : m_count(0) {}
    virtual ~EventArgs() {}

    /* 0x8 */ int m_count;
};
CHECK_SIZEOF(EventArgs, 0xC);

/* The screen (see SavePointSelect.h). It keeps one CSD project per checkpoint icon and draws
 * them through its own render layer. Member names are inferred.
 *
 * The flags in m_flags:
 * - 0: the player has chosen another checkpoint and the closing motion has ended.
 * - 1: the player has cancelled and the closing motion has ended, or saving became blocked
 *   while the screen was closing (UpdateClosing sets it at once then).
 * - 2: the player has confirmed another checkpoint (the closing motion runs).
 * - 3: the player has cancelled (the closing motion runs).
 *
 * How it must be used (from what the functions check and what they do not):
 * - count must be at most 8: the constructor fills that many entries and icon projects without a
 *   check, and at least one entry must be enabled, or the loops that skip disabled entries never
 *   end. The current checkpoint's entry is always enabled when it is in range.
 * - The CHECKPOINT file of the count must be loaded: for a count other than 5 to 8 the
 *   constructor copies a null project.
 * - currentCheckpoint must be in 1..count. The constructor sets m_shadow only for the entry
 *   whose id matches it, and SavePoint passes its own value without a range check. For any other
 *   value the original leaves m_shadow uninitialized, and Update, OnDraw and the destructor then
 *   read it (a bug of the original that the matching build keeps; other builds start it null).
 * - The draw callback holds the raw `this`: the layer must not draw after the screen is
 *   destroyed. */
class SavePointSelectImpl {
  public:
    /* An icon of the screen: the checkpoint id and whether it may be chosen (the checkpoint has
     * been saved, or it is the current one). */
    struct Entry {
        Entry() : m_id(-1), m_enabled(false) {}

        /* 0x0 */ s32 m_id;
        /* 0x4 */ bool m_enabled;
    };

    SavePointSelectImpl(int count, int currentCheckpoint);
    ~SavePointSelectImpl();

    void Update(float dt);
    void OnDraw(RednerDrawArgs &args);

    /* Matching workaround: GetSelectedId, IsSelected and IsCancelled are inferred inline
     * members (names inferred). SavePointSelectTask::Update calls scoped_ptr's operator-> out of
     * line three times (USA 0x80330ECC, 0x80330EF8 and 0x80330F24) and GetSelectedId's copy
     * (0x80330FAC) once, while its first operator-> (for Update) is expanded. This compiler leaves
     * the calls in the arguments of an inline call that is a whole statement or an if condition
     * unexpanded, so each of those calls fits such an inline call: these two flag tests and the
     * Args constructor that receives GetSelectedId's result. This form gives those calls; it
     * does not prove where the original's inline boundaries were. Revisit when the original
     * source of the class is found. */
    s32 GetSelectedId() const {
        return m_entries[m_selection].m_id;
    }
    bool IsSelected() const {
        return m_flags.Test(0);
    }
    bool IsCancelled() const {
        return m_flags.Test(1);
    }

    /* 0x00 */ boost::shared_ptr<Render> m_layer;
    /* 0x08 */ CProject *m_box;
    /* 0x0C */ CProject *m_icons[8];
    /* 0x2C */ CProject *m_shadow;
    /* 0x30 */ s32 m_state;
    /* 0x34 */ s32 m_selection;
    /* 0x38 */ s32 m_count;
    /* 0x3C */ s32 m_currentCheckpoint;
    /* 0x40 */ Entry m_entries[8];
    /* 0x80 */ UnkBitFlagWord<unsigned long> m_flags;

  private:
    void UpdateInput(float dt);
    void UpdateClosing(float dt);
    bool IsSaveBlocked();

    /* Wraps the selection into the range of the entries and moves it in step until it is on an
     * enabled entry. */
    void SkipDisabled(int step) {
        while (true) {
            if (m_selection < 0) {
                m_selection = m_count - 1;
            } else if (m_selection > m_count - 1) {
                m_selection = 0;
            }
            if (m_entries[m_selection].m_enabled) {
                break;
            }
            m_selection += step;
        }
    }
};
CHECK_SIZEOF(SavePointSelectImpl, 0x84);

SavePointSelectImpl::SavePointSelectImpl(int count, int currentCheckpoint) {
    m_state = 0;
    m_selection = 0;
    m_count = count;
    m_currentCheckpoint = currentCheckpoint;
#ifndef SHADOW_MATCHING
    m_shadow = 0;
#endif

    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    const CProject *resource = 0;
    switch (m_count) {
    case 5:
        resource = static_cast<const CProject *>(resources->GetData(
            RESOURCE_COMMON_GADGET, TCsdSystem::Instance()->fn_8004237C("CHECKPOINT5", 1)));
        break;
    case 6:
        resource = static_cast<const CProject *>(resources->GetData(
            RESOURCE_COMMON_GADGET, TCsdSystem::Instance()->fn_8004237C("CHECKPOINT6", 1)));
        break;
    case 7:
        resource = static_cast<const CProject *>(resources->GetData(
            RESOURCE_COMMON_GADGET, TCsdSystem::Instance()->fn_8004237C("CHECKPOINT7", 1)));
        break;
    case 8:
        resource = static_cast<const CProject *>(resources->GetData(
            RESOURCE_COMMON_GADGET, TCsdSystem::Instance()->fn_8004237C("CHECKPOINT8", 1)));
        break;
    }

    /* The layer name is spelt this way in the original. */
    m_layer =
        fn_8004DFB0(UnkLayerManager_80046178::Instance()->GetLevel(14), "SavePointSelectImpll");
    m_layer->m_drawCallback =
        RenderDrawCallback(boost::bind(&SavePointSelectImpl::OnDraw, this, _1));

    m_box = new CProject(*resource);
    {
        RCPtr<CScene> box = m_box->CreateScene(s_boxScene, 0, 0);
        box->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    }

    UnkManager_80079808 *save = UnkManager_80079808::Instance();
    /* Checkpoint ids start at 1. */
    int id = 1;
    for (int i = 0; i < m_count; i++, id++) {
        if (m_currentCheckpoint == id) {
            m_entries[i].m_enabled = true;
            m_selection = i;
        } else if (!save->m_checkpoints[0][id].m_saved) {
            m_entries[i].m_enabled = false;
        } else {
            m_entries[i].m_enabled = true;
        }
        m_entries[i].m_id = id;
    }
    SkipDisabled(1);

    for (int i = 0; i < m_count; i++) {
        m_icons[i] = new CProject(*resource);
        if (m_entries[i].m_enabled) {
            const char *sceneName;
            int motion;
            if (m_selection == i) {
                sceneName = s_iconScene;
                motion = 3;
            } else {
                sceneName = s_iconScene;
                motion = 1;
            }
            m_icons[i]->CreateScene(sceneName, motion, 0);
            RCPtr<CScene> scene = m_icons[i]->GetScene(sceneName);
            char nodeName[32];
            sprintf(nodeName, "%d", i + 1);
            RCPtr<CNode> node = scene->fn_803666B4(nodeName);
            scene->SetTranslation(node->GetTranslation());
            if (m_selection == i) {
                scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            }
        } else {
            m_icons[i]->CreateScene(s_iconScene, 2, 0);
            RCPtr<CScene> scene = m_icons[i]->GetScene(s_iconScene);
            char nodeName[32];
            sprintf(nodeName, "%d", i + 1);
            RCPtr<CNode> node = scene->fn_803666B4(nodeName);
            scene->SetTranslation(node->GetTranslation());
        }
    }

    for (int i = 0; i < m_count; i++) {
        if (m_entries[i].m_id == m_currentCheckpoint) {
            m_shadow = new CProject(*resource);
            m_shadow->CreateScene(s_shadowScene, 1, 0);
            RCPtr<CScene> scene = m_shadow->GetScene(s_shadowScene);
            char nodeName[32];
            sprintf(nodeName, "%d", i + 1);
            RCPtr<CNode> node = scene->fn_803666B4(nodeName);
            scene->SetTranslation(node->GetTranslation());
        }
    }

    fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE000, 0, 0);
}

/* Matching workaround: auto_inline around this destructor. The original keeps checked_delete<T>
 * out of line and emits this destructor at its definition; with the stock GC/2.7 compiler and
 * -inline noauto that needs auto_inline here. A tooling constraint, not a claim about the original
 * source; revisit if a destructor called from checked_delete turns out to be inlined in the
 * original. */
#pragma auto_inline on
SavePointSelectImpl::~SavePointSelectImpl() {
    if (m_shadow != 0) {
        m_shadow->RemoveAllScenes();
        delete m_shadow;
        m_shadow = 0;
    }
    for (int i = 0; i < m_count; i++) {
        if (m_icons[i] != 0) {
            m_icons[i]->RemoveAllScenes();
            delete m_icons[i];
            m_icons[i] = 0;
        }
    }
    if (m_box != 0) {
        m_box->RemoveAllScenes();
        delete m_box;
        m_box = 0;
    }
}
#pragma auto_inline reset

void SavePointSelectImpl::Update(float dt) {
    if (m_box != 0) {
        m_box->Update(dt);
    }
    for (int i = 0; i < m_count; i++) {
        if (m_icons[i] != 0) {
            m_icons[i]->Update(dt);
        }
    }
    if (m_shadow != 0) {
        m_shadow->Update(dt);
    }

    switch (m_state) {
    case 0:
        m_state = 1;
        break;
    case 1:
        m_state = 2;
        break;
    case 2:
        UpdateInput(dt);
        break;
    case 3:
        UpdateClosing(dt);
        break;
    }
}

/* Reads the buttons: A on another checkpoint confirms it, A on the current one or B cancels, and
 * the left and right buttons (sets 5 and 6 of fn_80356260; meaning inferred) move the selection
 * over the enabled entries. Once confirmed or cancelled (or once saving is blocked), every icon
 * plays its closing motion and the screen goes to state 3. */
void SavePointSelectImpl::UpdateInput(float dt) {
    int previous = m_selection;

    if (fn_80356260(1, 4)) {
        if (m_entries[m_selection].m_id == m_currentCheckpoint) {
            m_flags.Set(3);
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE004, 0, 0);
        } else {
            m_flags.Set(2);
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE003, 0, 0);
        }
    } else if (fn_80356260(2, 4)) {
        m_flags.Set(3);
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE004, 0, 0);
    } else if (fn_80356260(6, 4)) {
        m_selection++;
        SkipDisabled(1);
    } else if (fn_80356260(5, 4)) {
        m_selection--;
        SkipDisabled(-1);
    }

    if (previous != m_selection) {
        m_icons[m_selection]->RemoveAllScenes();
        {
            RCPtr<CScene> scene = m_icons[m_selection]->CreateScene(s_iconScene, 3, 0);
            char nodeName[32];
            sprintf(nodeName, "%d", m_selection + 1);
            RCPtr<CNode> node = scene->fn_803666B4(nodeName);
            scene->SetTranslation(node->GetTranslation());
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }

        m_icons[previous]->RemoveAllScenes();
        {
            RCPtr<CScene> scene = m_icons[previous]->CreateScene(s_iconScene, 1, 0);
            char nodeName[32];
            sprintf(nodeName, "%d", previous + 1);
            RCPtr<CNode> node = scene->fn_803666B4(nodeName);
            scene->SetTranslation(node->GetTranslation());
        }
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE002, 0, 0);
    }

    if (IsSaveBlocked()) {
        m_flags.Set(3);
    }

    if (m_flags.Test(2) || m_flags.Test(3)) {
        if (m_shadow != 0) {
            m_shadow->RemoveAllScenes();
            delete m_shadow;
            m_shadow = 0;
        }
        for (int i = 0; i < m_count; i++) {
            m_icons[i]->RemoveAllScenes();
            RCPtr<CScene> scene = m_icons[i]->CreateScene(s_iconScene, 4, 0);
            char nodeName[32];
            sprintf(nodeName, "%d", i + 1);
            RCPtr<CNode> node = scene->fn_803666B4(nodeName);
            scene->SetTranslation(node->GetTranslation());
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }
        if (m_box != 0) {
            m_box->RemoveAllScenes();
            RCPtr<CScene> scene = m_box->CreateScene(s_boxScene, 1, 0);
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }
        m_state = 3;
    }
}

/* Waits for the frame's closing motion to end, then sets flag 0 (confirmed) or 1 (cancelled).
 * When saving becomes blocked it sets flag 1 at once. */
void SavePointSelectImpl::UpdateClosing(float dt) {
    if (IsSaveBlocked()) {
        m_flags.Set(1);
        return;
    }
    if (m_box != 0) {
        RCPtr<CScene> scene = m_box->GetScene(s_boxScene);
        if (IsScenePaused(scene.operator->())) {
            if (m_flags.Test(2)) {
                m_flags.Set(0);
            } else if (m_flags.Test(3)) {
                m_flags.Set(1);
            }
        }
    }
}

void SavePointSelectImpl::OnDraw(RednerDrawArgs &args) {
    if (m_box != 0) {
        m_box->Draw();
    }
    for (int i = 0; i < m_count; i++) {
        if (m_icons[i] != 0) {
            m_icons[i]->Draw();
        }
    }
    if (m_shadow != 0) {
        m_shadow->Draw();
    }
}

/* Whether saving cannot go on: the opposite of SavePoint::CanSave without its first test. */
bool SavePointSelectImpl::IsSaveBlocked() {
    if (!fn_8020261C(
            Singleton<UnkManager_80117578, CreateStatic<UnkManager_80117578> >::Instance())) {
        return true;
    }
    if (UnkManager_80074470::Instance()->field_0x8 == 6) {
        return true;
    }
    return !fn_802E5810(
        Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance());
}

/* The name of the task (name inferred). */
static const char *s_taskName = "SavePointSelectTask";

SavePointSelectTask::SavePointSelectTask(Task *parent, int currentCheckpoint)
    : Task(parent), m_impl(new SavePointSelectImpl(s_checkpointCount, currentCheckpoint)) {
    m_name = s_taskName;
}

SavePointSelectTask::~SavePointSelectTask() {}

void SavePointSelectTask::Update(float dt) {
    m_impl->Update(dt);
    if (m_impl->IsSelected()) {
        if (!m_onSelect.IsEmpty()) {
            Args args(m_impl->GetSelectedId());
            m_onSelect.Invoke(args);
        }
        Finish();
    } else if (m_impl->IsCancelled()) {
        if (!m_onCancel.IsEmpty()) {
            Args args(-1);
            m_onCancel.Invoke(args);
        }
        Finish();
    }
}

} // namespace SavePointSelect

/* Counts the owners of kind 5 (checkpoints, inferred from the CHECKPOINT5 to CHECKPOINT8 files
 * that fn_80330CC4 picks by the count). */
static UnkGadgetOwner_800C9CD0 *fn_80330E54(UnkGadgetOwner_800C9CD0 *owner,
                                            SetAdapterEventArgs *baseArgs) {
    SavePointSelect::EventArgs *args = static_cast<SavePointSelect::EventArgs *>(baseArgs);
    if (owner != 0 && fn_800C9D24(owner) == 5 && args != 0) {
        args->m_count++;
    }
    return owner;
}

extern "C" {

void fn_80330CC4(void) {
    SavePointSelect::EventArgs args;
    args.field_0x0 = 0;
    fn_800CB47C(UnkOwnerManager_800C9B84::Instance(), fn_80330E54, &args);

    s_hasCheckpointFile = true;
    s_checkpointCount = args.m_count;
    switch (args.m_count) {
    case 5:
        fn_8006B474(TCsdSystem::Instance()->fn_8004237C("CHECKPOINT5", 1), 0);
        break;
    case 6:
        fn_8006B474(TCsdSystem::Instance()->fn_8004237C("CHECKPOINT6", 1), 0);
        break;
    case 7:
        fn_8006B474(TCsdSystem::Instance()->fn_8004237C("CHECKPOINT7", 1), 0);
        break;
    case 8:
        fn_8006B474(TCsdSystem::Instance()->fn_8004237C("CHECKPOINT8", 1), 0);
        break;
    default:
        s_hasCheckpointFile = false;
        break;
    }
}

void fn_80330CB8(void) {
    s_hasCheckpointFile = false;
}

bool fn_80330CB0(void) {
    return s_hasCheckpointFile;
}

} // extern "C"
