/* NpcNameDisplay (file name inferred from the class name in RTTI). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/GameInfo/NpcNameDisplay.h"
#include "Game/System/Csd.h"
#include "Game/System/Task.h"
#include "Game/System/Memory.h"
#include "Game/System/FileManager.h"
#include "Game/System/Render.h"
#include "Game/System/InitManager.h"
#include "Game/System/CsdSystem.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* NpcNameDisplay (class name from RTTI; bases Task at 0 and TPjsCsd at 0x28, also from RTTI;
 * vtable at USA 0x80543CA0): a 0x90-byte task that loads the CSD project of one mission
 * character, plays motion 0 on its "MissionCharacters" scene and draws it until it is asked to
 * finish. Method and member names are inferred. */
class NpcNameDisplay : public Task, public TPjsCsd {
  public:
    /* Inferred from m_state's transitions (stored as a single byte in the PS2 release SLUS-21261
     * at 0x4CD87C, 0x4CD944, 0x4CD99C, 0x4CD9DC and 0x4CDEAC). */
    enum State { STATE_LOADING = 1, STATE_LOADED = 2 };

    /* Constructs the task under parent, stores the instance, starts loading the project of
     * character (StartLoad), creates a draw layer on
     * RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite) with a raw `this` draw callback
     * and registers the task with InitManager as "NpcName". Requires
     * RenderLevelManager::Instance(), TCsdSystem::Instance() and FileManager::Instance() to be
     * live, the layer that CreateRender returns to be non-null (the callback is stored through it
     * without a check), and character to be 1 to 12 (OpenNpcNameDisplay). The draw callback reads
     * m_state, which is set before the layer is created. */
    NpcNameDisplay(Task *parent, int character);
    /* Forgets the instance when it is this one and unregisters the task from
     * InitManager, then releases this task's reference to the layer. The layer's callback holds the
     * raw `this`, so nothing may draw the layer once the task is destroyed; nothing cancels a load
     * still queued either (see StartLoad). */
    virtual ~NpcNameDisplay();

    /* Once the project has loaded (STATE_LOADED): finishes the task when m_closing is set,
     * otherwise advances the project (TPjsCsd::Update). Does nothing while it loads. */
    virtual void Update(f32 deltaTime);

    /* In STATE_LOADED calls TPjsCsd::Draw, which draws only when the project exists and
     * g_isCsdDrawEnabled is set. */
    void OnDraw(RednerDrawArgs &args);

    /* Fills the file-scope request with the path of s_projectPaths[character], the raw `this` and
     * OnLoadComplete, passes it to the file manager's LoadAsync and sets STATE_LOADING. The path is
     * the static buffer that TCsdSystem::GetProjectFileName formats ("<name>.gncp"), and every
     * later call to it overwrites it; LoadAsync copies the request's six words into its queue entry
     * and the path string into the entry's own 0x40-byte buffer before it returns, so neither the
     * static request nor the static path has to outlive the call (the path must fit that buffer,
     * which the longest name here does). The queued copy keeps the raw task pointer: the task must
     * stay live until OnLoadComplete runs, and nothing cancels the load when it is destroyed. The
     * result of LoadAsync is ignored: when the request is not queued the task stays in
     * STATE_LOADING, never draws and never finishes, even after CloseNpcNameDisplay. */
    void StartLoad(int character);

    /* File-load callback: loads the delivered buffer into the project (Load), frees the buffer
     * (FreeMemory), selects the "MissionCharacters" scene, queues motion 0 and starts it, then sets
     * STATE_LOADED. The result of Load is not checked, but the load must succeed: without a project
     * StartNextMotion finds no scene and calls CProject::CreateScene through the null project
     * pointer. STATE_LOADED only means this callback reached its last store. Requires
     * request->userData to be a live NpcNameDisplay. */
    static void OnLoadComplete(FileRequest *request);

    /* STATE_LOADING while the project loads, STATE_LOADED once it has loaded. */
    /* 0x7C */ State m_state;
    /* 0x80 */ bool m_closing; /* set by CloseNpcNameDisplay; Update then finishes the task */
    /* 0x84 */ boost::shared_ptr<Render> m_layer;
};
CHECK_SIZEOF_GC(NpcNameDisplay, 0x90);
CHECK_SIZEOF_PS2(NpcNameDisplay, 0x88);

/* The single instance (name inferred; USA 0x805EFC04): the constructor sets it, and
 * CloseNpcNameDisplay and the destructor clear it. */
static NpcNameDisplay *s_instance;

/* The CSD project of each character (name inferred; USA 0x80543C30). Entries 0 and 13 to 19
 * hold no path. */
static const char *s_projectPaths[20] = {
    0,
    "CsdFiles/Mchara_sonic",
    "CsdFiles/Mchara_tails",
    "CsdFiles/Mchara_knuckles",
    "CsdFiles/MChara_amy",
    "CsdFiles/Mchara_rouge",
    "CsdFiles/Mchara_omega",
    "CsdFiles/Mchara_vector",
    "CsdFiles/Mchara_espio",
    "CsdFiles/Mchara_maria",
    "CsdFiles/MChara_charmy",
    "CsdFiles/Mchara_eggman",
    "CsdFiles/MChara_doomeye",
};

static FileRequest s_fileRequest; /* name inferred; USA 0x80583BA0 */

bool OpenNpcNameDisplay(int character) {
    if (!s_instance) {
        new NpcNameDisplay(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene), character);
        return true;
    }
    return false;
}

bool CloseNpcNameDisplay() {
    if (s_instance) {
        s_instance->m_closing = true;
        s_instance = 0;
        return true;
    }
    return false;
}

NpcNameDisplay::NpcNameDisplay(Task *parent, int character) : Task(parent) {
    m_name = "NpcNameDisplay";
    s_instance = this;
    m_state = STATE_LOADING;
    m_closing = false;
    StartLoad(character);
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&NpcNameDisplay::OnDraw, this, _1));
    InitManagerSingleton::Instance()->Register(this, InitManager::KIND_1, "NpcName");
}

NpcNameDisplay::~NpcNameDisplay() {
    if (s_instance == this) {
        s_instance = 0;
    }
    InitManagerSingleton::Instance()->Unregister(this);
}

void NpcNameDisplay::Update(f32) {
    switch (m_state) {
    case STATE_LOADING:
        break;
    case STATE_LOADED:
        if (m_closing) {
            Finish();
        } else {
            TPjsCsd::Update();
        }
        break;
    }
}

void NpcNameDisplay::OnDraw(RednerDrawArgs &) {
    if (m_state == STATE_LOADED) {
        TPjsCsd::Draw();
    }
}

void NpcNameDisplay::StartLoad(int character) {
    s_fileRequest.path =
        TCsdSystem::Instance()->GetProjectFileName(s_projectPaths[character], false);
    s_fileRequest.data = 0;
    s_fileRequest.size = 0;
    s_fileRequest.userData = this;
    s_fileRequest.callback = OnLoadComplete;
    FileManager::Instance()->LoadAsync(&s_fileRequest, READ_PRIORITY_NORMAL);
    m_state = STATE_LOADING;
}

void NpcNameDisplay::OnLoadComplete(FileRequest *request) {
    NpcNameDisplay *self = static_cast<NpcNameDisplay *>(request->userData);
    self->Load(request->data, request->size);
    FreeMemory(request->data);
    self->SetSceneName("MissionCharacters");
    self->AddMotionByIndex(0, true);
    self->StartNextMotion();
    self->m_state = STATE_LOADED;
}
