/* CsdOneShot (file name inferred from the class name in RTTI). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/CsdOneShot.h"
#include "Game/CSD/csdmProject.h"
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

/* CsdOneShot (class name from RTTI, base Task, vtable at USA 0x8055F590): a 0x138-byte task that
 * asynchronously loads a CSD project file, plays one named scene/motion to completion, and marks
 * itself dead (Task::m_flags |= 1) once playback finishes or m_stop is set. Method and member
 * names are inferred. */
class CsdOneShot : public Task {
  public:
    /* Constructs the task under parent, creates a draw layer on
     * UnkLayerManager_80046178::Instance()->GetLevel(14) (requires
     * UnkLayerManager_80046178::Instance() and the returned layer non-null), binds a raw `this`
     * draw callback into m_layer->m_drawCallback, copies fileName, sceneName, and motionName into
     * the 0x20-byte member buffers (each must be a non-null NUL-terminated string shorter than 0x20
     * bytes), and queues the async load via StartLoad().
     *
     * Draw-callback lifetime: m_layer->m_drawCallback is bound before StartLoad() initializes
     * m_state (which OnDraw() reads immediately), so the callback must not dispatch until
     * construction completes. ~CsdOneShot() has an empty body and member destruction destroys
     * m_project and m_csd before releasing m_layer, so no retained layer or callback copy may
     * dispatch once teardown starts or after the task is destroyed.
     *
     * Async-load ordering and rejection: StartLoad() fills a file-scope UnkFileRequest_80045044
     * with raw `this` in userData and calls the file manager's LoadAsync before setting m_state = 2
     * and calling fn_8025D1C4 (requires TCsdSystem::Instance() and
     * UnkFileManager_800371D8::Instance() non-null). LoadAsync copies the request into its queue,
     * so the shared request must stay undisturbed through that copy; OnLoadComplete must dispatch
     * only after StartLoad() finishes (otherwise m_state = 2 and fn_8025D1C4 would overwrite the
     * callback's state and unregister), and the task must remain live until OnLoadComplete returns.
     * If LoadAsync rejects the request, StartLoad() still sets m_state = 2 and attempts
     * registration (unlike a delivered buffer that fails TPjsCsd::fn_8003E750, which enters state
     * 4, frees request->data, and unregisters). */
    CsdOneShot(Task *parent, const char *fileName, const char *sceneName, const char *motionName);
    virtual ~CsdOneShot();

    /* State 3 (playing): sets m_flags |= 1 when m_stop is true or m_csd.field_0x50 is false;
     * otherwise advances m_csd via fn_8003FE2C(). Other states (including 2 = loading and
     * 4 = load failed) are no-ops. */
    virtual void Update(f32 deltaTime);

    /* Draws m_csd via fn_8003FDF4() while m_state == 3. */
    void OnDraw(RednerDrawArgs &args);

    /* Queues the async load of m_fileName into the file-scope request struct, sets m_state = 2,
     * and registers this task with the 0x80014B90 manager via fn_8025D1C4(..., 1, "CsdOneShot"). */
    void StartLoad();

    /* Async file-load callback (USA 0x80352E9C): loads the delivered buffer into m_csd, copies
     * m_sceneName into m_csd.m_sceneName, queues and starts m_motionName (entering state 3 on
     * success or state 4 on failure), frees request->data via fn_80049B34, and unregisters the
     * task from the 0x80014B90 manager via fn_8025D144. Requires request and request->userData
     * non-null. */
    static void OnLoadComplete(UnkFileRequest_80045044 *request);

    /* 0x028 */ s32 m_state; /* 2 = loading, 3 = playing, 4 = load failed */
    /* 0x02C */ bool m_stop;
    /* 0x030 */ boost::shared_ptr<Render> m_layer;
    /* 0x038 */ TPjsCsd m_csd;
    /* 0x08C */ Chao::CSD::CProject m_project;
    /* 0x0D8 */ char m_fileName[0x20];
    /* 0x0F8 */ char m_sceneName[0x20];
    /* 0x118 */ char m_motionName[0x20];
};
CHECK_SIZEOF(CsdOneShot, 0x138);

static UnkFileRequest_80045044 s_fileRequest; /* name inferred; USA 0x80585898 */

CsdOneShot *fn_8035367C(const char *file, const char *scene, const char *motion) {
    const char *path = TCsdSystem::Instance()->fn_800423B8(file, 0);
    UnkFileManager_800371D8 *mgr = UnkFileManager_800371D8::Instance();
    if (mgr->m_exists(path)) {
        return new CsdOneShot(UnkTaskManager_8001C4F8::Instance()->GetLayer(3), file, scene,
                              motion);
    }
    return 0;
}

CsdOneShot::CsdOneShot(Task *parent, const char *fileName, const char *sceneName,
                       const char *motionName)
    : Task(parent), m_stop(false) {
    m_name = "CsdOneShot";
    m_layer = fn_8004E24C(UnkLayerManager_80046178::Instance()->GetLevel(14));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&CsdOneShot::OnDraw, this, _1));
    strcpy(m_fileName, fileName);
    strcpy(m_sceneName, sceneName);
    strcpy(m_motionName, motionName);
    StartLoad();
}

CsdOneShot::~CsdOneShot() {}

void CsdOneShot::Update(f32) {
    switch (m_state) {
    case 3:
        if (m_stop || !m_csd.field_0x50) {
            m_flags |= 1;
        } else {
            m_csd.fn_8003FE2C();
        }
        break;
    case 0:
    case 1:
    case 2:
    case 4:
        break;
    }
}

void CsdOneShot::OnDraw(RednerDrawArgs &) {
    if (m_state == 3) {
        m_csd.fn_8003FDF4();
    }
}

void CsdOneShot::StartLoad() {
    s_fileRequest.path = TCsdSystem::Instance()->fn_800423B8(m_fileName, 0);
    s_fileRequest.data = 0;
    s_fileRequest.field_0x8 = 0;
    s_fileRequest.userData = this;
    s_fileRequest.callback = OnLoadComplete;
    UnkFileManager_800371D8::Instance()->LoadAsync(&s_fileRequest, 1);
    m_state = 2;
    fn_8025D1C4(UnkManagerSingleton_80014B90::Instance(), this, 1, "CsdOneShot");
}

void CsdOneShot::OnLoadComplete(UnkFileRequest_80045044 *request) {
    CsdOneShot *self = static_cast<CsdOneShot *>(request->userData);
    if (self->m_csd.fn_8003E750(request->data, request->field_0x8)) {
        strcpy(self->m_csd.m_sceneName, self->m_sceneName);
        self->m_csd.fn_8003E388(self->m_motionName, true);
        self->m_csd.fn_8003FB10();
        self->m_csd.fn_8003FE2C();
        self->m_state = 3;
    } else {
        self->m_state = 4;
    }
    fn_80049B34(request->data);
    fn_8025D144(UnkManagerSingleton_80014B90::Instance(), self);
}
