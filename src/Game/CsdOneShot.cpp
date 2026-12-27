/* CsdOneShot (file name inferred from the class name in RTTI). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/CsdOneShot.h"
#include "Game/CSD/csdmProject.h"
#include "Game/TPjsCsd.h"
#include "Game/Task.h"
#include "Game/AllocateMemory.h"
#include "Game/FileManager.h"
#include "Game/Render.h"
#include "Game/InitManager.h"
#include "Game/TCsdSystem.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

/* CsdOneShot (class name from RTTI, base Task, vtable at USA 0x8055F590): a 0x138-byte task that
 * asynchronously loads a CSD project file, plays one named scene/motion to completion, and finishes
 * once playback finishes or m_stop is set. Method and member names are inferred. */
class CsdOneShot : public Task {
  public:
    /* m_state values (names inferred from Update, OnDraw, StartLoad and OnLoadComplete). Nothing
     * stores STATE_UNUSED_0 or STATE_UNUSED_1. */
    enum State {
        STATE_UNUSED_0 = 0,
        STATE_UNUSED_1 = 1,
        STATE_LOADING = 2,
        STATE_PLAYING = 3,
        STATE_LOAD_FAILED = 4
    };

    /* Constructs the task under parent, creates a draw layer on
     * RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite) (requires
     * RenderLevelManager::Instance() and the returned layer non-null), binds a raw `this` draw
     * callback into m_layer->m_drawCallback, copies fileName, sceneName, and motionName into the
     * 0x20-byte member buffers (each must be a non-null NUL-terminated string shorter than 0x20
     * bytes), and queues the async load via StartLoad().
     *
     * Draw-callback lifetime: m_layer->m_drawCallback is bound before StartLoad() initializes
     * m_state (which OnDraw() reads immediately), so the callback must not dispatch until
     * construction completes. ~CsdOneShot() has an empty body and member destruction destroys
     * m_project and m_csd before releasing m_layer, so no retained layer or callback copy may
     * dispatch once teardown starts or after the task is destroyed.
     *
     * Async-load ordering and rejection: StartLoad() fills a file-scope FileRequest with raw `this`
     * in userData and calls the file manager's LoadAsync before setting m_state to STATE_LOADING
     * and calling InitManager::Register (requires TCsdSystem::Instance() and
     * FileManager::Instance() non-null). LoadAsync copies the request into its queue, so the shared
     * request must stay undisturbed through that copy; OnLoadComplete must dispatch only after
     * StartLoad() finishes (otherwise STATE_LOADING and InitManager::Register would overwrite the
     * callback's state and unregister), and the task must remain live until OnLoadComplete returns.
     * If LoadAsync rejects the request, StartLoad() still sets m_state to STATE_LOADING and
     * attempts registration (unlike a delivered buffer that fails TPjsCsd::fn_8003E750, which
     * enters STATE_LOAD_FAILED, frees request->data, and unregisters). */
    CsdOneShot(Task *parent, const char *fileName, const char *sceneName, const char *motionName);
    virtual ~CsdOneShot();

    /* STATE_PLAYING: finishes the task when m_stop is true or m_csd.field_0x50 is false; otherwise
     * advances m_csd via fn_8003FE2C(). Other states (including STATE_LOADING and
     * STATE_LOAD_FAILED) are no-ops. */
    virtual void Update(f32 deltaTime);

    /* Draws m_csd via fn_8003FDF4() while m_state == STATE_PLAYING. */
    void OnDraw(RednerDrawArgs &args);

    /* Queues the async load of m_fileName into the file-scope request struct, sets m_state to
     * STATE_LOADING, and registers this task with InitManager via InitManager::Register(..., 1,
     * "CsdOneShot"). */
    void StartLoad();

    /* Async file-load callback (USA 0x80352E9C): loads the delivered buffer into m_csd, copies
     * m_sceneName into m_csd.m_sceneName, queues and starts m_motionName (entering STATE_PLAYING on
     * success or STATE_LOAD_FAILED on failure), frees request->data via FreeMemory, and unregisters
     * the task from InitManager via InitManager::Unregister. Requires request and request->userData
     * non-null. */
    static void OnLoadComplete(FileRequest *request);

    /* 0x028 */ State m_state;
    /* 0x02C */ bool m_stop;
    /* 0x030 */ boost::shared_ptr<Render> m_layer;
    /* 0x038 */ TPjsCsd m_csd;
    /* 0x08C */ Chao::CSD::CProject m_project;
    /* 0x0D8 */ char m_fileName[0x20];
    /* 0x0F8 */ char m_sceneName[0x20];
    /* 0x118 */ char m_motionName[0x20];
};
CHECK_SIZEOF(CsdOneShot, 0x138);

static FileRequest s_fileRequest; /* name inferred; USA 0x80585898 */

CsdOneShot *CreateCsdOneShot(const char *file, const char *scene, const char *motion) {
    const char *path = TCsdSystem::Instance()->fn_800423B8(file, 0);
    FileManager *mgr = FileManager::Instance();
    if (mgr->m_exists(path)) {
        return new CsdOneShot(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene), file, scene,
                              motion);
    }
    return 0;
}

CsdOneShot::CsdOneShot(Task *parent, const char *fileName, const char *sceneName,
                       const char *motionName)
    : Task(parent), m_stop(false) {
    m_name = "CsdOneShot";
    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Sprite));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&CsdOneShot::OnDraw, this, _1));
    strcpy(m_fileName, fileName);
    strcpy(m_sceneName, sceneName);
    strcpy(m_motionName, motionName);
    StartLoad();
}

CsdOneShot::~CsdOneShot() {}

void CsdOneShot::Update(f32) {
    switch (m_state) {
    case STATE_PLAYING:
        if (m_stop || !m_csd.field_0x50) {
            Finish();
        } else {
            m_csd.fn_8003FE2C();
        }
        break;
    case STATE_UNUSED_0:
    case STATE_UNUSED_1:
    case STATE_LOADING:
    case STATE_LOAD_FAILED:
        break;
    }
}

void CsdOneShot::OnDraw(RednerDrawArgs &) {
    if (m_state == STATE_PLAYING) {
        m_csd.fn_8003FDF4();
    }
}

void CsdOneShot::StartLoad() {
    s_fileRequest.path = TCsdSystem::Instance()->fn_800423B8(m_fileName, 0);
    s_fileRequest.data = 0;
    s_fileRequest.size = 0;
    s_fileRequest.userData = this;
    s_fileRequest.callback = OnLoadComplete;
    FileManager::Instance()->LoadAsync(&s_fileRequest, READ_PRIORITY_NORMAL);
    m_state = STATE_LOADING;
    InitManagerSingleton::Instance()->Register(this, 1, "CsdOneShot");
}

void CsdOneShot::OnLoadComplete(FileRequest *request) {
    CsdOneShot *self = static_cast<CsdOneShot *>(request->userData);
    if (self->m_csd.fn_8003E750(request->data, request->size)) {
        self->m_csd.SetSceneName(self->m_sceneName);
        self->m_csd.fn_8003E388(self->m_motionName, true);
        self->m_csd.fn_8003FB10();
        self->m_csd.fn_8003FE2C();
        self->m_state = STATE_PLAYING;
    } else {
        self->m_state = STATE_LOAD_FAILED;
    }
    FreeMemory(request->data);
    InitManagerSingleton::Instance()->Unregister(self);
}
