/* The functions that several gadgets share, and GadgetUtility::Watcher (file name inferred from the
 * namespace of that class, whose name is in the RTTI). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first).
 *
 * Unchecked: the constructor of Watcher stores new WatcherImpl() in m_impl, and Check and Update
 * use it; StageActionManager::Instance() in IsEventAction; the camera manager's units 0 and, in a
 * two-player stage, 1 in IsFarFromCameras; part in the three callbacks (ForAllParts always passes
 * one) and userData in CopyPartFrameMatrix; model in GetPartFrameMatrix. */
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/GameState/GameState.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/System/ClumpUtility.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

using SonicteamUSA::System::Camera::CameraManager;

namespace GadgetUtility {

/* The user data of CopyPartFrameMatrix (names inferred). */
struct PartFrameMatrixSearch {
    /* 0x00 */ Matrix34 *matrix;
    /* 0x04 */ int partId;
    /* 0x08 */ int frameId;
    /* 0x0C */ bool found;
};
CHECK_SIZEOF(PartFrameMatrixSearch, 0x10);

/* The part of Watcher that its header does not show (name inferred from Watcher): the user ids of
 * up to two characters, and for each the time until it is forgotten. m_cooldown, the time at the
 * start, is always 1. */
class WatcherImpl {
  public:
    struct Entry {
        Entry() : timer(0.0f), userID(2) {}
        /* Makes the entry free again. Matching workaround: an inferred inline member (name
         * inferred). Update stays a call in Watcher::Update (USA (GUPE8P) 0x80169800), which the
         * compiler does only to a function that contains a call that could be expanded as well.
         * Revisit when a release with a copy turns up. */
        void Reset() {
            timer = 0.0f;
            userID = 2;
        }

        /* 0x0 */ float timer;
        /* 0x4 */ int userID; /* CharInfo::m_userID; 2 in a free entry */
    };
    CHECK_SIZEOF(Entry, 0x8);

    WatcherImpl();
    ~WatcherImpl() {}
    void Update(float dt);
    bool Check(const boost::weak_ptr<CharInfo> &target);

    /* 0x00 */ Entry m_entries[2];
    /* 0x10 */ float m_cooldown;
};
CHECK_SIZEOF(WatcherImpl, 0x14);

/* The callback of GetPartFrameMatrix (name inferred). */
GadgetModelPart *CopyPartFrameMatrix(GadgetModelPart *part, void *userData) {
    PartFrameMatrixSearch *search = static_cast<PartFrameMatrixSearch *>(userData);
    if (part->id == search->partId) {
        RpClump *clump = part->clump;
        if (clump) {
            RwFrame *rootFrame = reinterpret_cast<RwFrame *>(clump->object.parent);
            if (rootFrame) {
                RwFrame *frame = nRenderWare::SearchFrameFromFrameID(rootFrame, search->frameId);
                if (frame) {
                    RwMatrix *ltm = RwFrameGetLTM(frame);
                    if (ltm) {
                        Matrix34 *dst = search->matrix;
                        dst->values[0][0] = ltm->right.x;
                        dst->values[0][1] = ltm->up.x;
                        dst->values[0][2] = ltm->at.x;
                        dst->values[0][3] = ltm->pos.x;
                        dst->values[1][0] = ltm->right.y;
                        dst->values[1][1] = ltm->up.y;
                        dst->values[1][2] = ltm->at.y;
                        dst->values[1][3] = ltm->pos.y;
                        dst->values[2][0] = ltm->right.z;
                        dst->values[2][1] = ltm->up.z;
                        dst->values[2][2] = ltm->at.z;
                        dst->values[2][3] = ltm->pos.z;
                        search->found = true;
                    }
                }
            }
        }
        return 0;
    }
    return part;
}

bool GetPartFrameMatrix(Matrix34 *matrix, boost::shared_ptr<GadgetModelInfo> model, int partId,
                        int frameId) {
    PartFrameMatrixSearch search = {0, 0, 0, false};
    search.matrix = matrix;
    search.partId = partId;
    search.frameId = frameId;
    model->ForAllParts(CopyPartFrameMatrix, &search);
    return search.found;
}

GadgetModelPart *FindFrame(GadgetModelPart *part, void *userData) {
    FrameSearch *search = static_cast<FrameSearch *>(userData);
    if (search && part->clump) {
        search->frame = nRenderWare::SearchFrameFromFrameID(
            reinterpret_cast<RwFrame *>(part->clump->object.parent), search->id);
        if (search->frame) {
            return 0;
        }
    }
    return part;
}

GadgetModelPart *AddPartToParticleCtrl(GadgetModelPart *part, void *userData) {
    if (userData) {
        WeakGadgetParticleCtrl *weakParticleCtrl = static_cast<WeakGadgetParticleCtrl *>(userData);
        if (boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> particleCtrl =
                weakParticleCtrl->ptr.lock()) {
            particleCtrl->AddClump(part->clump);
        }
    }
    return part;
}

bool IsEventAction() {
    if (StageActionManager::Instance()->m_actionId == StageAction::Event) {
        return true;
    }
    return false;
}

bool IsFarFromCameras(const Vector3 *position, float squaredDistance) {
    if (g_gameState.currentStage.isTwoPlayer) {
        bool outOfRange = true;
        if ((CameraManager::Instance()->GetEye(0) - *position).LengthSquared() < squaredDistance) {
            outOfRange = false;
        }
        if ((CameraManager::Instance()->GetEye(1) - *position).LengthSquared() < squaredDistance) {
            outOfRange = false;
        }
        return outOfRange;
    }
    return !((CameraManager::Instance()->GetEye(0) - *position).LengthSquared() < squaredDistance);
}

boost::weak_ptr<Vibration::RequestHandle> StartVibration(const boost::weak_ptr<CharInfo> &target,
                                                         int presetType) {
    (void)target;
    return Vibration::Start(presetType, 0);
}

boost::weak_ptr<Vibration::RequestHandle> StartVibrationWithPos(int presetType,
                                                                const Vector3 *position) {
    return Vibration::StartWithPos(presetType, position, Vibration::PAD_ALL);
}

boost::weak_ptr<Vibration::RequestHandle>
StartLoopVibration(const boost::weak_ptr<CharInfo> &target, int presetType) {
    (void)target;
    return Vibration::StartLoop(presetType, 0);
}

boost::weak_ptr<Vibration::RequestHandle> StartLoopVibrationWithPos(int presetType,
                                                                    const Vector3 *position) {
    return Vibration::StartLoopWithPos(presetType, position, Vibration::PAD_ALL);
}

boost::weak_ptr<Vibration::RequestHandle>
StartTimedVibrationWithPos(int presetType, float totalDuration, const Vector3 *position) {
    return Vibration::StartTimedWithPos(presetType, totalDuration, position, Vibration::PAD_ALL);
}

WatcherImpl::WatcherImpl() {
    for (int i = 0; i < 2; ++i) {
        m_entries[i].Reset();
    }
    m_cooldown = 1.0f;
}

void WatcherImpl::Update(float dt) {
    for (int i = 0; i < 2; ++i) {
        if (m_entries[i].timer > 0.0f) {
            m_entries[i].timer -= dt;
            if (m_entries[i].timer <= 0.0f) {
                m_entries[i].Reset();
            }
        }
    }
}

bool WatcherImpl::Check(const boost::weak_ptr<CharInfo> &target) {
    if (boost::shared_ptr<CharInfo> info = target.lock()) {
        const int userID = info->GetUserID();
        for (int i = 0; i < 2; ++i) {
            if (userID == m_entries[i].userID) {
                return true;
            }
        }
        for (int i = 0; i < 2; ++i) {
            Entry &entry = m_entries[i];
            if (entry.timer <= 0.0f) {
                entry.timer = m_cooldown;
                entry.userID = userID;
                return false;
            }
        }
    }
    return true;
}

Watcher::Watcher() : m_impl(new WatcherImpl()) {}

Watcher::~Watcher() {}

void Watcher::Update(float dt) {
    m_impl->Update(dt);
}

bool Watcher::Check(const boost::weak_ptr<CharInfo> &target) {
    return m_impl->Check(target);
}

boost::shared_ptr<Watcher> CreateWatcher() {
    boost::shared_ptr<Watcher> watcher(new Watcher());
    return watcher;
}

void ReleaseWatcher(boost::shared_ptr<Watcher> &watcher) {
    watcher.reset();
}

} // namespace GadgetUtility
