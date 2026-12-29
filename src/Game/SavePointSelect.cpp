/* SavePointSelect: the selection screen that the SAVEPOINT gadget opens, its task and the number of
 * save points it is set up with (class names from RTTI; the file name is inferred from them).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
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
#include "Game/Render.h"
#include "Game/Singleton.h"
#include "Game/TCsdSystem.h"
#include "Game/BitSet.h"
#include "Game/StageActionManager.h"
#include "Game/SaveMessageManager.h"
#include "Game/StageStatus.h"
#include "Game/UnkManager_80117578.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/SetControl.h"
#include "Game/ResourceRequest.h"
#include "Game/PadButtonSet.h"
#include "Game/SetManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <cstdio>
#include <dolphin/types.h>

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::RCPtr;
using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* The scenes of the screen's CSD projects (names inferred): the frame, one save point's icon per
 * project and the marker on the current save point. */
static const char *s_boxScene = "Box";
static const char *s_iconScene = "Icons";
static const char *s_shadowScene = "Shadow";

/* Whether SavePointSelect::Initialize found a CHECKPOINT file for the stage (name inferred). */
static bool s_hasCheckpointFile;
/* The number of save points SavePointSelect::Initialize counted (name inferred). */
static int s_savePointCount;

namespace SavePointSelect {

/* SavePointSelect::EventArgs (class name from RTTI, with SetAdapterEventArgs as its only base):
 * the argument of CountSavePoint, which counts the owners of kind 5 in m_count (name inferred). */
class EventArgs : public SetAdapterEventArgs {
  public:
    EventArgs() : m_count(0) {}
    virtual ~EventArgs() {}

    /* 0x8 */ int m_count;
};
CHECK_SIZEOF(EventArgs, 0xC);

/* The screen (see SavePointSelect.h). It keeps one CSD project per icon and draws them through its
 * own render layer. Member names are inferred.
 *
 * How it must be used (from what the functions check and what they do not):
 * - count must be at most 8: the constructor fills that many entries and icon projects without a
 *   check, and at least one entry must be enabled, or the loops that skip disabled entries never
 *   end. The current save point's entry is always enabled when it is in range.
 * - The CHECKPOINT file of the count must be loaded: for a count other than 5 to 8 the
 *   constructor copies a null project.
 * - currentSavePoint must be in 1..count. The constructor sets m_shadow only for the entry
 *   whose id matches it, and SavePoint passes its own value without a range check. For any other
 *   value the original leaves m_shadow uninitialized, and Update, OnDraw and the destructor then
 *   read it (a bug of the original that the matching build keeps; other builds start it null).
 * - The draw callback holds the raw `this`: the layer must not draw after the screen is
 *   destroyed. */
class SavePointSelectImpl {
  public:
    /* m_state values (names inferred from Update, UpdateInput and UpdateClosing). */
    enum State {
        STATE_DELAY_0 = 0, /* first warm-up update before reading input */
        STATE_DELAY_1 = 1, /* second warm-up update before reading input */
        STATE_INPUT = 2,
        STATE_CLOSING = 3
    };

    /* m_flags bits (names inferred from IsSelected, IsCancelled, UpdateInput and UpdateClosing). */
    enum Flag {
        /* Set once the player confirmed another save point and the closing motion has ended. */
        FLAG_SELECTED = 0,
        /* Set once the player cancelled and the closing motion has ended, or saving became blocked
         * while closing (UpdateClosing sets it at once then). */
        FLAG_CANCELLED = 1,
        /* Set when the player confirms another save point (the closing motion runs). */
        FLAG_CONFIRM_PENDING = 2,
        /* Set when the player cancels or saving becomes blocked (the closing motion runs). */
        FLAG_CANCEL_PENDING = 3
    };

    /* An icon of the screen: the save point's id and whether it may be chosen (the player has saved
     * there, or it is the current one). */
    struct Entry {
        Entry() : m_id(-1), m_enabled(false) {}

        /* 0x0 */ s32 m_id;
        /* 0x4 */ bool m_enabled;
    };

    SavePointSelectImpl(int count, int currentSavePoint);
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
        return m_flags.Test(FLAG_SELECTED);
    }
    bool IsCancelled() const {
        return m_flags.Test(FLAG_CANCELLED);
    }

    /* 0x00 */ boost::shared_ptr<Render> m_layer;
    /* 0x08 */ CProject *m_box;
    /* 0x0C */ CProject *m_icons[8];
    /* 0x2C */ CProject *m_shadow;
    /* 0x30 */ State m_state;
    /* 0x34 */ s32 m_selection;
    /* 0x38 */ s32 m_count;
    /* 0x3C */ s32 m_currentSavePoint;
    /* 0x40 */ Entry m_entries[8];
    /* 0x80 */ BitSet32 m_flags; /* Flag bits */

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

SavePointSelectImpl::SavePointSelectImpl(int count, int currentSavePoint) {
    m_state = STATE_DELAY_0;
    m_selection = 0;
    m_count = count;
    m_currentSavePoint = currentSavePoint;
#ifndef SHADOW_MATCHING
    m_shadow = 0;
#endif

    ResourceManager *resources = ResourceManager::Instance();
    const CProject *resource = 0;
    switch (m_count) {
    case 5:
        resource = static_cast<const CProject *>(resources->GetData(
            RESOURCE_COMMON_GADGET,
            TCsdSystem::Instance()->GetProjectResourceName("CHECKPOINT5", true)));
        break;
    case 6:
        resource = static_cast<const CProject *>(resources->GetData(
            RESOURCE_COMMON_GADGET,
            TCsdSystem::Instance()->GetProjectResourceName("CHECKPOINT6", true)));
        break;
    case 7:
        resource = static_cast<const CProject *>(resources->GetData(
            RESOURCE_COMMON_GADGET,
            TCsdSystem::Instance()->GetProjectResourceName("CHECKPOINT7", true)));
        break;
    case 8:
        resource = static_cast<const CProject *>(resources->GetData(
            RESOURCE_COMMON_GADGET,
            TCsdSystem::Instance()->GetProjectResourceName("CHECKPOINT8", true)));
        break;
    }

    /* The layer name is spelt this way in the original. */
    m_layer = CreateNamedRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite),
                                "SavePointSelectImpll");
    m_layer->m_drawCallback =
        RenderDrawCallback(boost::bind(&SavePointSelectImpl::OnDraw, this, _1));

    m_box = new CProject(*resource);
    {
        RCPtr<CScene> box = m_box->CreateScene(s_boxScene, 0, 0);
        box->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
    }

    StageStatus *stageStatus = StageStatus::Instance();
    /* Save point ids start at 1; number 0 is the start of the stage (SavePoints::Reset). */
    int id = 1;
    for (int i = 0; i < m_count; i++, id++) {
        if (m_currentSavePoint == id) {
            m_entries[i].m_enabled = true;
            m_selection = i;
        } else if (!stageStatus->m_savePoints.m_table.points[0][id].saved) {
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
            RCPtr<CNode> node = scene->GetNode(nodeName);
            scene->SetTranslation(node->GetTranslation());
            if (m_selection == i) {
                scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
            }
        } else {
            m_icons[i]->CreateScene(s_iconScene, 2, 0);
            RCPtr<CScene> scene = m_icons[i]->GetScene(s_iconScene);
            char nodeName[32];
            sprintf(nodeName, "%d", i + 1);
            RCPtr<CNode> node = scene->GetNode(nodeName);
            scene->SetTranslation(node->GetTranslation());
        }
    }

    for (int i = 0; i < m_count; i++) {
        if (m_entries[i].m_id == m_currentSavePoint) {
            m_shadow = new CProject(*resource);
            m_shadow->CreateScene(s_shadowScene, 1, 0);
            RCPtr<CScene> scene = m_shadow->GetScene(s_shadowScene);
            char nodeName[32];
            sprintf(nodeName, "%d", i + 1);
            RCPtr<CNode> node = scene->GetNode(nodeName);
            scene->SetTranslation(node->GetTranslation());
        }
    }

    AudioManager::Instance()->Play(SE_SY00_WINOPEN, 0, 0);
}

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
    case STATE_DELAY_0:
        m_state = STATE_DELAY_1;
        break;
    case STATE_DELAY_1:
        m_state = STATE_INPUT;
        break;
    case STATE_INPUT:
        UpdateInput(dt);
        break;
    case STATE_CLOSING:
        UpdateClosing(dt);
        break;
    }
}

/* Reads the buttons: BUTTON_SET_DECIDE on another save point confirms it, BUTTON_SET_DECIDE on the
 * current one or BUTTON_SET_CANCEL cancels, and left and right move the selection over the enabled
 * entries. Once confirmed or cancelled (or once saving is blocked), every icon plays its closing
 * motion and the screen goes to STATE_CLOSING. */
void SavePointSelectImpl::UpdateInput(float dt) {
    int previous = m_selection;

    if (IsButtonSetPressed(BUTTON_SET_DECIDE, 4)) {
        if (m_entries[m_selection].m_id == m_currentSavePoint) {
            m_flags.Set(FLAG_CANCEL_PENDING);
            AudioManager::Instance()->Play(SE_SY04_CANCEL, 0, 0);
        } else {
            m_flags.Set(FLAG_CONFIRM_PENDING);
            AudioManager::Instance()->Play(SE_SY03_OK, 0, 0);
        }
    } else if (IsButtonSetPressed(BUTTON_SET_CANCEL, 4)) {
        m_flags.Set(FLAG_CANCEL_PENDING);
        AudioManager::Instance()->Play(SE_SY04_CANCEL, 0, 0);
    } else if (IsButtonSetPressed(BUTTON_SET_RIGHT, 4)) {
        m_selection++;
        SkipDisabled(1);
    } else if (IsButtonSetPressed(BUTTON_SET_LEFT, 4)) {
        m_selection--;
        SkipDisabled(-1);
    }

    if (previous != m_selection) {
        m_icons[m_selection]->RemoveAllScenes();
        {
            RCPtr<CScene> scene = m_icons[m_selection]->CreateScene(s_iconScene, 3, 0);
            char nodeName[32];
            sprintf(nodeName, "%d", m_selection + 1);
            RCPtr<CNode> node = scene->GetNode(nodeName);
            scene->SetTranslation(node->GetTranslation());
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }

        m_icons[previous]->RemoveAllScenes();
        {
            RCPtr<CScene> scene = m_icons[previous]->CreateScene(s_iconScene, 1, 0);
            char nodeName[32];
            sprintf(nodeName, "%d", previous + 1);
            RCPtr<CNode> node = scene->GetNode(nodeName);
            scene->SetTranslation(node->GetTranslation());
        }
        AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, 0);
    }

    if (IsSaveBlocked()) {
        m_flags.Set(FLAG_CANCEL_PENDING);
    }

    if (m_flags.Test(FLAG_CONFIRM_PENDING) || m_flags.Test(FLAG_CANCEL_PENDING)) {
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
            RCPtr<CNode> node = scene->GetNode(nodeName);
            scene->SetTranslation(node->GetTranslation());
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }
        if (m_box != 0) {
            m_box->RemoveAllScenes();
            RCPtr<CScene> scene = m_box->CreateScene(s_boxScene, 1, 0);
            scene->SetEndRepeatType(Chao::CSD::MOTION_REPEAT_ONCE);
        }
        m_state = STATE_CLOSING;
    }
}

/* Waits for the frame's closing motion to end, then sets FLAG_SELECTED or FLAG_CANCELLED. When
 * saving becomes blocked it sets FLAG_CANCELLED at once. */
void SavePointSelectImpl::UpdateClosing(float dt) {
    if (IsSaveBlocked()) {
        m_flags.Set(FLAG_CANCELLED);
        return;
    }
    if (m_box != 0) {
        RCPtr<CScene> scene = m_box->GetScene(s_boxScene);
        if (scene->IsPaused()) {
            if (m_flags.Test(FLAG_CONFIRM_PENDING)) {
                m_flags.Set(FLAG_SELECTED);
            } else if (m_flags.Test(FLAG_CANCEL_PENDING)) {
                m_flags.Set(FLAG_CANCELLED);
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
    if (!Singleton<UnkManager_80117578, CreateStatic<UnkManager_80117578> >::Instance()
             ->IsFinished()) {
        return true;
    }
    if (StageActionManager::Instance()->m_actionId == StageAction::Goal) {
        return true;
    }
    return !Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->IsHidden();
}

/* The name of the task (name inferred). */
static const char *s_taskName = "SavePointSelectTask";

SavePointSelectTask::SavePointSelectTask(Task *parent, int currentSavePoint)
    : Task(parent), m_impl(new SavePointSelectImpl(s_savePointCount, currentSavePoint)) {
    m_name = s_taskName;
}

SavePointSelectTask::~SavePointSelectTask() {}

void SavePointSelectTask::Update(float dt) {
    m_impl->Update(dt);
    if (m_impl->IsSelected()) {
        if (!m_onSelect.IsEmpty()) {
            Args args(m_impl->GetSelectedId());
            m_onSelect(args);
        }
        Finish();
    } else if (m_impl->IsCancelled()) {
        if (!m_onCancel.IsEmpty()) {
            Args args(-1);
            m_onCancel(args);
        }
        Finish();
    }
}

} // namespace SavePointSelect

/* Counts the owners of kind 5 (save points, inferred from the CHECKPOINT5 to CHECKPOINT8 files that
 * SavePointSelect::Initialize picks by the count; name inferred). */
static SetAdapter *CountSavePoint(SetAdapter *owner, SetAdapterEventArgs *baseArgs) {
    SavePointSelect::EventArgs *args = static_cast<SavePointSelect::EventArgs *>(baseArgs);
    if (owner != 0 && owner->GetKind() == 5 && args != 0) {
        args->m_count++;
    }
    return owner;
}

namespace SavePointSelect {

void Initialize() {
    EventArgs args;
    args.m_comId = 0;
    SetManager::Instance()->ForEachAdapter(CountSavePoint, &args);

    s_hasCheckpointFile = true;
    s_savePointCount = args.m_count;
    switch (args.m_count) {
    case 5:
        RequestResource(TCsdSystem::Instance()->GetProjectResourceName("CHECKPOINT5", true),
                        REQUEST_FILE);
        break;
    case 6:
        RequestResource(TCsdSystem::Instance()->GetProjectResourceName("CHECKPOINT6", true),
                        REQUEST_FILE);
        break;
    case 7:
        RequestResource(TCsdSystem::Instance()->GetProjectResourceName("CHECKPOINT7", true),
                        REQUEST_FILE);
        break;
    case 8:
        RequestResource(TCsdSystem::Instance()->GetProjectResourceName("CHECKPOINT8", true),
                        REQUEST_FILE);
        break;
    default:
        s_hasCheckpointFile = false;
        break;
    }
}

void Finalize() {
    s_hasCheckpointFile = false;
}

bool HasCheckpointFile() {
    return s_hasCheckpointFile;
}

} // namespace SavePointSelect
