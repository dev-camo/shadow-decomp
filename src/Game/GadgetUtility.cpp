/* GadgetUtility (file name inferred from RTTI class name GadgetUtility::Watcher):
 * gadget utility helpers for frame/LTM lookup, camera distance culling, effect wrappers, and
 * watcher cooldown tracking.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * Preconditions:
 * - fn_801697CC, fn_801697F0: both object and its owned m_impl must be non-null (dereferenced
 *   unchecked); fn_801695B8's Watcher ctor stores new WatcherImpl() in m_impl without checking it.
 * - fn_80169BE4: position must be non-null, and fn_80010244 for camera 0 (also camera 1 when
 *   lbl_8057D6A0.field_0xA8.field_0xA is non-zero) must return non-null.
 * - fn_80169CD0: UnkManager_80074470::Instance() must return non-null.
 * - fn_80169D00, fn_80169E8C, fn_80169F5C: part must be non-null (as supplied by
 *   GadgetModelInfo::fn_8015FA78); fn_80169F5C also requires non-null userData.
 * - fn_80169EF0: model must be non-null, and matrix must be non-null whenever a matching part and
 *   frame with a non-null LTM are found. */
#include "Game/CharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/UnkFrameSearch_80169E8C.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkObject_801695B8.h"
#include "Game/fn_80169BB0.h"
#include "Game/GadgetParticleCtrl.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_80169BE4.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

extern "C" {
boost::weak_ptr<Vibration::RequestHandle> fn_8034DD9C(int kind, const Fn8040Vector3 *position,
                                                      int arg2);
}

struct UnkFrameLtmSearch_80169EF0 {
    /* 0x00 */ Fn8040Matrix34 *matrix;
    /* 0x04 */ int partId;
    /* 0x08 */ int frameId;
    /* 0x0C */ bool found;
};
CHECK_SIZEOF(UnkFrameLtmSearch_80169EF0, 0x10);

namespace GadgetUtility {

/* GadgetUtility::WatcherImpl (name inferred from GadgetUtility::Watcher): 0x14-byte cooldown
 * tracker with 2 slots holding (remainingTime, charId) and a 1.0f default cooldown duration. */
class WatcherImpl {
  public:
    struct Entry {
        Entry() : timer(0.0f), charId(2) {}

        /* 0x0 */ float timer;
        /* 0x4 */ s32 charId;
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

class Watcher {
  public:
    Watcher();
    ~Watcher();

    /* 0x0 */ boost::scoped_ptr<WatcherImpl> m_impl;
};
CHECK_SIZEOF(Watcher, 0x4);

} // namespace GadgetUtility

extern "C" UnkModelPart_8015FA78 *fn_80169F5C(UnkModelPart_8015FA78 *part, void *userData) {
    UnkFrameLtmSearch_80169EF0 *search = static_cast<UnkFrameLtmSearch_80169EF0 *>(userData);
    if (part->field_0x8 == search->partId) {
        RpClump *clump = part->clump;
        if (clump != 0) {
            RwFrame *rootFrame = reinterpret_cast<RwFrame *>(clump->object.parent);
            if (rootFrame != 0) {
                RwFrame *frame = fn_80038E84(rootFrame, search->frameId);
                if (frame != 0) {
                    RwMatrix *ltm = RwFrameGetLTM(frame);
                    if (ltm != 0) {
                        Fn8040Matrix34 *dst = search->matrix;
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

extern "C" bool fn_80169EF0(Fn8040Matrix34 *matrix, boost::shared_ptr<GadgetModelInfo> model,
                            int partId, int frameId) {
    UnkFrameLtmSearch_80169EF0 search = {0, 0, 0, false};
    search.matrix = matrix;
    search.partId = partId;
    search.frameId = frameId;
    model->fn_8015FA78(fn_80169F5C, &search);
    return search.found;
}

extern "C" UnkModelPart_8015FA78 *fn_80169E8C(UnkModelPart_8015FA78 *part, void *userData) {
    UnkFrameSearch_80169E8C *search = static_cast<UnkFrameSearch_80169E8C *>(userData);
    if (search != 0 && part->clump != 0) {
        search->frame =
            fn_80038E84(reinterpret_cast<RwFrame *>(part->clump->object.parent), search->id);
        if (search->frame != 0) {
            return 0;
        }
    }
    return part;
}

extern "C" UnkModelPart_8015FA78 *fn_80169D00(UnkModelPart_8015FA78 *part, void *userData) {
    if (userData != 0) {
        boost::weak_ptr<GadgetParticle::GadgetParticleCtrl> *weakTarget =
            static_cast<boost::weak_ptr<GadgetParticle::GadgetParticleCtrl> *>(userData);
        if (boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> target = weakTarget->lock()) {
            target->fn_80166FDC(part->clump);
        }
    }
    return part;
}

extern "C" bool fn_80169CD0(void) {
    if (UnkManager_80074470::Instance()->field_0x8 == 4) {
        return true;
    }
    return false;
}

extern "C" bool fn_80169BE4(const Fn8040Vector3 *position, float squaredDistance) {
    if (lbl_8057D6A0.field_0xA8.field_0xA != 0) {
        bool outOfRange = true;
        if (fn_8040CF2C(*fn_80010244(UnkManager_80009548::Instance(), 0) - *position) <
            squaredDistance) {
            outOfRange = false;
        }
        if (fn_8040CF2C(*fn_80010244(UnkManager_80009548::Instance(), 1) - *position) <
            squaredDistance) {
            outOfRange = false;
        }
        return outOfRange;
    }
    return !(fn_8040CF2C(*fn_80010244(UnkManager_80009548::Instance(), 0) - *position) <
             squaredDistance);
}

extern "C" boost::weak_ptr<Vibration::RequestHandle>
fn_80169BB0(const boost::weak_ptr<CharInfo> &target, int kind) {
    (void)target;
    return fn_8034DF48(kind, 0);
}

extern "C" boost::weak_ptr<Vibration::RequestHandle> fn_80169B80(int kind,
                                                                 const Fn8040Vector3 *position) {
    return fn_8034DE08(kind, position, -2);
}

extern "C" boost::weak_ptr<Vibration::RequestHandle>
fn_80169B4C(const boost::weak_ptr<CharInfo> &target, int kind) {
    (void)target;
    return fn_8034DEE4(kind, 0);
}

extern "C" boost::weak_ptr<Vibration::RequestHandle> fn_80169B1C(int kind,
                                                                 const Fn8040Vector3 *position) {
    return fn_8034DD9C(kind, position, -2);
}

extern "C" boost::weak_ptr<Vibration::RequestHandle> fn_80169AEC(int kind, float arg1,
                                                                 const Fn8040Vector3 *position) {
    return fn_8034DD24(kind, arg1, position, -2);
}

namespace GadgetUtility {

WatcherImpl::WatcherImpl() {
    for (int i = 0; i < 2; ++i) {
        m_entries[i].timer = 0.0f;
        m_entries[i].charId = 2;
    }
    m_cooldown = 1.0f;
}

void WatcherImpl::Update(float dt) {
    for (int i = 0; i < 2; ++i) {
        if (m_entries[i].timer > 0.0f) {
            m_entries[i].timer -= dt;
            if (m_entries[i].timer <= 0.0f) {
                m_entries[i].timer = 0.0f;
                m_entries[i].charId = 2;
            }
        }
    }
}

bool WatcherImpl::Check(const boost::weak_ptr<CharInfo> &target) {
    if (boost::shared_ptr<CharInfo> info = target.lock()) {
        const s32 charId = info->field_0x54;
        for (int i = 0; i < 2; ++i) {
            if (charId == m_entries[i].charId) {
                return true;
            }
        }
        for (int i = 0; i < 2; ++i) {
            Entry &entry = m_entries[i];
            if (entry.timer <= 0.0f) {
                entry.timer = m_cooldown;
                entry.charId = charId;
                return false;
            }
        }
    }
    return true;
}

Watcher::Watcher() : m_impl(new WatcherImpl()) {}

/* Matching workaround: #pragma auto_inline on on Watcher::~Watcher keeps
 * boost::checked_delete<Watcher> out of line under -inline noauto (same pattern as
 * AirWingCamera.cpp and PlayerShadowTarget.cpp). Revisit if a cleaner inline trigger is found. */
#pragma auto_inline on
Watcher::~Watcher() {}
#pragma auto_inline reset

} // namespace GadgetUtility

/* Watcher::Check and Watcher::Update are fn_801697CC and fn_801697F0 directly. */
extern "C" void fn_801697F0(UnkObject_801695B8 *object, float dt) {
    object->m_impl->Update(dt);
}

extern "C" bool fn_801697CC(UnkObject_801695B8 *object, const boost::weak_ptr<CharInfo> &target) {
    return object->m_impl->Check(target);
}

extern "C" boost::shared_ptr<UnkObject_801695B8> fn_801695B8(void) {
    boost::shared_ptr<GadgetUtility::Watcher> watcher(new GadgetUtility::Watcher());
    return watcher;
}

extern "C" void fn_8016952C(boost::shared_ptr<UnkObject_801695B8> &object) {
    object.reset();
}
