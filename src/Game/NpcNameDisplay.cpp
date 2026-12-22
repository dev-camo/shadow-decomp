/* NpcNameDisplay (file name inferred from the class name in RTTI). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/NpcNameDisplay.h"
#include "Game/TPjsCsd.h"
#include "Game/Task.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/Render.h"
#include "Game/UnkManager_80014B90.h"
#include "Game/TCsdSystem.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

/* NpcNameDisplay (class name from RTTI; bases Task at 0 and TPjsCsd at 0x28, also from RTTI;
 * vtable at USA 0x80543CA0): a 0x90-byte task that loads the CSD project of one mission
 * character, plays motion 0 on its "MissionCharacters" scene and draws it until it is asked to
 * finish. Method and member names are inferred. */
class NpcNameDisplay : public Task, public TPjsCsd {
  public:
    /* Constructs the task under parent, stores the instance, starts loading the project of
     * character (StartLoad), creates a draw layer on
     * UnkLayerManager_80046178::Instance()->GetLevel(14) with a raw `this` draw callback and
     * registers the task with the 0x80014B90 manager as "NpcName". Requires
     * UnkLayerManager_80046178::Instance(), TCsdSystem::Instance() and
     * UnkFileManager_800371D8::Instance() to be live, the layer that fn_8004E24C returns to be
     * non-null (the callback is stored through it without a check), and character to be 1 to 12
     * (fn_80204240). The draw callback reads m_state, which is set before the layer is created. */
    NpcNameDisplay(Task *parent, int character);
    /* Forgets the instance when it is this one and unregisters the task from the 0x80014B90
     * manager, then releases this task's reference to the layer. The layer's callback holds the
     * raw `this`, so nothing may draw the layer once the task is destroyed; nothing cancels a load
     * still queued either (see StartLoad). */
    virtual ~NpcNameDisplay();

    /* Once the project has loaded (state 2): marks the task finished (m_flags |= 1) when
     * m_closing is set, otherwise advances the project (fn_8003FE2C). Does nothing while it
     * loads. */
    virtual void Update(f32 deltaTime);

    /* In state 2 calls fn_8003FDF4, which draws only when the project exists and the global CSD
     * draw flag (USA 0x805E3780) is set. */
    void OnDraw(RednerDrawArgs &args);

    /* Fills the file-scope request with the path of s_projectPaths[character], the raw `this`
     * and OnLoadComplete, passes it to the file manager's LoadAsync and sets state 1. The path is
     * the static buffer that fn_800423B8 formats ("<name>.gncp"), and every later call to it
     * overwrites it; LoadAsync copies the request's six words into its queue entry and the path
     * string into the entry's own 0x40-byte buffer before it returns, so neither the static request
     * nor the static path has to outlive the call (the path must fit that buffer, which the longest
     * name here does). The queued copy keeps the raw task pointer: the task must stay live until
     * OnLoadComplete runs, and nothing cancels the load when it is destroyed. The result of
     * LoadAsync is ignored: when the request is not queued the task stays in state 1, never draws
     * and never finishes, even after fn_80204214. */
    void StartLoad(int character);

    /* File-load callback: loads the delivered buffer into the project (fn_8003E750), frees the
     * buffer (fn_80049B34), selects the "MissionCharacters" scene, queues motion 0 and starts
     * it (fn_8003E414, fn_8003FB10), then sets state 2. The result of fn_8003E750 is not
     * checked, but the load must succeed: without a project fn_8003FB10 finds no scene and
     * calls CProject::CreateScene through the null project pointer. State 2 only means this
     * callback reached its last store. Requires request->userData to be a live NpcNameDisplay. */
    static void OnLoadComplete(UnkFileRequest_80045044 *request);

    /* 0x7C */ s32 m_state;    /* 1 while the project loads, 2 once it has loaded */
    /* 0x80 */ bool m_closing; /* set by fn_80204214; Update then marks the task finished */
    /* 0x84 */ boost::shared_ptr<Render> m_layer;
};
CHECK_SIZEOF(NpcNameDisplay, 0x90);

/* The single instance (name inferred; USA 0x805EFC04): the constructor sets it, and
 * fn_80204214 and the destructor clear it. */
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

static UnkFileRequest_80045044 s_fileRequest; /* name inferred; USA 0x80583BA0 */

bool fn_80204240(int character) {
    if (s_instance == 0) {
        new NpcNameDisplay(UnkTaskManager_8001C4F8::Instance()->GetLayer(3), character);
        return true;
    }
    return false;
}

bool fn_80204214(void) {
    if (s_instance != 0) {
        s_instance->m_closing = true;
        s_instance = 0;
        return true;
    }
    return false;
}

NpcNameDisplay::NpcNameDisplay(Task *parent, int character) : Task(parent) {
    m_name = "NpcNameDisplay";
    s_instance = this;
    m_state = 1;
    m_closing = false;
    StartLoad(character);
    m_layer = fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(14));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&NpcNameDisplay::OnDraw, this, _1));
    fn_8025D1C4(UnkManagerSingleton_80014B90::Instance(), this, 1, "NpcName");
}

NpcNameDisplay::~NpcNameDisplay() {
    if (s_instance == this) {
        s_instance = 0;
    }
    fn_8025D144(UnkManagerSingleton_80014B90::Instance(), this);
}

void NpcNameDisplay::Update(f32) {
    switch (m_state) {
    case 2:
        if (m_closing) {
            m_flags |= 1;
        } else {
            fn_8003FE2C();
        }
        break;
    case 1:
        break;
    }
}

void NpcNameDisplay::OnDraw(RednerDrawArgs &) {
    if (m_state == 2) {
        fn_8003FDF4();
    }
}

void NpcNameDisplay::StartLoad(int character) {
    s_fileRequest.path = TCsdSystem::Instance()->fn_800423B8(s_projectPaths[character], 0);
    s_fileRequest.data = 0;
    s_fileRequest.field_0x8 = 0;
    s_fileRequest.userData = this;
    s_fileRequest.callback = OnLoadComplete;
    UnkFileManager_800371D8::Instance()->LoadAsync(&s_fileRequest, 1);
    m_state = 1;
}

void NpcNameDisplay::OnLoadComplete(UnkFileRequest_80045044 *request) {
    NpcNameDisplay *self = static_cast<NpcNameDisplay *>(request->userData);
    self->fn_8003E750(request->data, request->field_0x8);
    fn_80049B34(request->data);
    strcpy(self->m_sceneName, "MissionCharacters");
    self->fn_8003E414(0, true);
    self->fn_8003FB10();
    self->m_state = 2;
}
