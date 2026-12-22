/* Player path-following implementation (Player::PathImpl, class name from RTTI in .rodata;
 * filename inferred from Player::PathImpl and adjacent Player* units). */
#include "Game/UnkHandle_800ABCE8.h"

#include "Game/CharInfo.h"
#include "Game/PathCtrl.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <list>

namespace {
/* Matching workaround: defining these here lets the compiler fold the values and
 * puts the search radius (40.0f) first in .sdata2. The definitions below put the
 * three axis values and the distance threshold first. Revisit if the original
 * constants or their owning types are recovered. */
extern const float s_zero;
extern const float s_one;
extern const float s_minusOne;
/* Name inferred from the two distance thresholds initialized below. */
extern const float s_defaultDistance;

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer that
 * places these three floats in .sbss and initializes them in __sinit_PlayerPath_cpp (USA (GUPE8P)
 * 0x800AD280 / 0x805EE59C..0x805EE5A4). Revisit when the original initializer is identified. */
const float s_distThreshold1 = UnkStartupFloat_800E2570(s_defaultDistance).value;
const float s_distThreshold2 = UnkStartupFloat_800E2570(s_defaultDistance).value;
const float s_jointSearchDist = UnkStartupFloat_800E2570(600.0f).value;

} // namespace

namespace Player {

class PathImpl {
  public:
    /* Search parameters passed to fn_800ABECC (name inferred). */
    struct SearchParams {
        SearchParams(const Fn8040Vector3 &p, const Fn8040Vector3 &d, float r)
            : pos(p), dir(d), radius(r), flag(false) {}

        /* 0x00 */ Fn8040Vector3 pos;
        /* 0x0C */ Fn8040Vector3 dir;
        /* 0x18 */ float radius;
        /* 0x1C */ bool flag;
    };

    PathImpl(const boost::shared_ptr<PlayerBase> &player);
    ~PathImpl();

    void fn_800ACFF8(const SonicteamUSA::System::PathCtrl *path, int dir);
    void fn_800ACF34();
    bool fn_800ACB90();
    int fn_800ACB2C(const Fn8040Vector3 &pos, const Fn8040Vector3 &dir, float radius, bool flag);
    int fn_800ACADC();
    bool fn_800ACA50();
    void fn_800AC980();
    bool fn_800AC8D4(float distance);
    void fn_800AC854(Fn8040Vector3 *position, Fn8040Vector3 *forward, Fn8040Vector3 *up);
    void fn_800AC724(const Fn8040Vector3 &pos, const UnkRotation3 &rot);
    SonicteamUSA::System::JointPathData *
    fn_800AC4F4(std::list<SonicteamUSA::System::JointPathData> *joints);
    SonicteamUSA::System::JointPathData *
    fn_800AC47C(std::list<SonicteamUSA::System::JointPathData> *joints, bool flag);
    SonicteamUSA::System::JointPathData *
    fn_800AC3EC(SonicteamUSA::System::BranchCallBackParam &param);
    int fn_800ABECC(const SearchParams &params);
    SearchParams fn_800ABEA4(const Fn8040Vector3 &pos, const Fn8040Vector3 &dir, float radius);
    SearchParams fn_800ABDF8(const boost::shared_ptr<PlayerBase> &player);

    /* Inferred inline accessors: calling these through m_ptr in fn_800ABB48 and fn_800ABAA4 keeps
     * boost::shared_ptr<PathImpl>::operator->() out of line (USA (GUPE8P) 0x800ABAE0). */
    int GetKind() const {
        return m_kind;
    }
    void SetField0x30(bool flag) {
        field_0x30 = flag;
    }

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x08 */ Fn8040Vector3 m_position;
    /* 0x14 */ Fn8040Vector3 m_forward;
    /* 0x20 */ Fn8040Vector3 m_up;
    /* 0x2C */ s32 m_kind; /* name inferred */
    /* 0x30 */ u8 field_0x30;
    /* 0x34 */ SonicteamUSA::System::PathCtrl m_path;
    /* 0x8C */ int m_direction;
};
CHECK_SIZEOF(PathImpl, 0x90);

PathImpl::PathImpl(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player), field_0x30(false) {}

/* Matching workaround: auto_inline around this destructor. The original keeps checked_delete<T>
 * out of line and emits this destructor at its definition; with the stock GC/2.7 compiler and
 * -inline noauto that needs auto_inline here. A tooling constraint, not a claim about the original
 * source; revisit if a destructor called from checked_delete turns out to be inlined in the
 * original. */
#pragma auto_inline on
PathImpl::~PathImpl() {}
#pragma auto_inline reset

void PathImpl::fn_800ACFF8(const SonicteamUSA::System::PathCtrl *path, int dir) {
    m_path = *path;
    m_direction = dir;
}

void PathImpl::fn_800ACF34() {
    if (fn_800ABDCC(&m_path)) {
        m_path.SetBranchCallback(boost::bind(&PathImpl::fn_800AC3EC, this, _1));
    }
}

namespace {

/* Path filter callbacks passed to fn_8001CDA0 (names inferred; mask 0x6000 is used by
 * fn_800ACB90, mask 0x88300 by fn_800ABECC). */
bool FilterMain(const UnkPathFilterRecord_8001CDA0 *record) {
    return (record->field_0x0 & 0x88300) != 0;
}

bool FilterGrind(const UnkPathFilterRecord_8001CDA0 *record) {
    return (record->field_0x0 & 0x6000) != 0;
}

} // namespace

bool PathImpl::fn_800ACB90() {
    UnkPathManager_8001B494 *pathManager = UnkPathManager_8001B494::Instance();
    m_kind = 0;
    Fn8040Vector3 down(s_zero, s_zero, s_minusOne);
    if (pathManager->fn_8001CDA0(&m_path, s_zero, &m_player->m_position, &down, &m_direction,
                                 FilterGrind, 0)) {
        if (m_path.fn_80017E2C()) {
            return false;
        }
        SonicteamUSA::System::UnkJointPathList_80019910 *joints =
            m_path.fn_80016BB4(s_jointSearchDist, 1, 0);
        if (joints != 0) {
            SonicteamUSA::System::JointPathData *chosen = fn_800AC47C(joints, true);
            if (chosen != 0) {
                fn_80018F1C(chosen, &m_path, &m_direction);
            }
            delete joints;
        }
        fn_800AC8D4(s_zero);
        m_direction = 0;
        m_kind = 5;
        m_path.SetBranchCallback(boost::bind(&PathImpl::fn_800AC3EC, this, _1));
        return true;
    }
    return false;
}

int PathImpl::fn_800ACB2C(const Fn8040Vector3 &pos, const Fn8040Vector3 &dir, float radius,
                          bool flag) {
    SearchParams params = fn_800ABEA4(pos, dir, radius);
    params.flag = flag;
    return fn_800ABECC(params);
}

int PathImpl::fn_800ACADC() {
    SearchParams params = fn_800ABDF8(m_player);
    return fn_800ABECC(params);
}

bool PathImpl::fn_800ACA50() {
    SearchParams params = fn_800ABDF8(m_player);
    if (fn_800ABDCC(&m_path)) {
        int dir;
        if (m_path.fn_80018150(&params.pos, &params.dir, &dir, params.radius)) {
            fn_800AC8D4(s_zero);
            return true;
        }
    }
    return false;
}

void PathImpl::fn_800AC980() {
    SearchParams params = fn_800ABDF8(m_player);
    if (fn_800ABDCC(&m_path)) {
        if (m_path.fn_80018150(&params.pos, &params.dir, &m_direction, params.radius)) {
            fn_800AC8D4(s_zero);
        }
    }
}

bool PathImpl::fn_800AC8D4(float distance) {
    UnkPathManager_8001B494 *pathManager = UnkPathManager_8001B494::Instance();
    bool moved = false;
    Fn8040Vector3 pos;
    UnkRotation3 rot;
    rot.x = s_zero;
    rot.y = s_zero;
    rot.z = s_zero;
    if (fn_800ABDCC(&m_path)) {
        moved = !pathManager->fn_8001C91C(&m_path, m_direction, &pos, distance, &rot, field_0x30);
        fn_800AC724(pos, rot);
    }
    return moved;
}

void PathImpl::fn_800AC854(Fn8040Vector3 *position, Fn8040Vector3 *forward, Fn8040Vector3 *up) {
    if (fn_800ABDCC(&m_path)) {
        if (position != 0) {
            *position = m_position;
        }
        if (up != 0) {
            *up = m_up;
        }
        if (forward != 0) {
            *forward = m_forward;
        }
    }
}

void PathImpl::fn_800AC724(const Fn8040Vector3 &pos, const UnkRotation3 &rot) {
    m_position = pos;
    m_up = Fn8040Vector3(s_zero, s_one, s_zero);
    m_up = fn_8040D0AC(m_up, rot.y);
    m_up = fn_8040D118(m_up, rot.x);
    m_up = fn_8040D044(m_up, rot.z);
    /* Matching workaround: a conditional expression swaps f0 and f1 in six
     * instructions. Revisit when the original direction selection is known. */
    float forwardZ;
    if (m_direction == 1) {
        forwardZ = s_one;
    } else {
        forwardZ = s_minusOne;
    }
    m_forward = Fn8040Vector3(s_zero, s_zero, forwardZ);
    m_forward = fn_8040D0AC(m_forward, rot.y);
    m_forward = fn_8040D118(m_forward, rot.x);
    m_forward = fn_8040D044(m_forward, rot.z);
}

SonicteamUSA::System::JointPathData *
PathImpl::fn_800AC4F4(std::list<SonicteamUSA::System::JointPathData> *joints) {
    SonicteamUSA::System::JointPathData *best = 0;
    float bestDot = -100.0f;
    Fn8040Vector3 inputDir = m_player->field_0xB8;
    if (inputDir.x * inputDir.x + inputDir.y * inputDir.y + inputDir.z * inputDir.z < 0.0001f) {
        inputDir = Fn8040Vector3(s_zero, s_zero, s_one);
    } else {
        Fn8040Vector2 angles = fn_8040F664(m_forward);
        /* Matching workaround: using angles.y directly or saving it in a mutable
         * float uses f29 instead of f28 across the first rotation. Revisit with
         * the original rotation helpers. */
        const float angleY = angles.y;
        inputDir = fn_8040D118(inputDir, -angles.x);
        inputDir = fn_8040D0AC(inputDir, -angleY);
        fn_8040CE74(&inputDir);
    }

    for (std::list<SonicteamUSA::System::JointPathData>::iterator it = joints->begin();
         it != joints->end(); it++) {
        SonicteamUSA::System::JointPathData &joint = *it;
        float rx = joint.rot.x;
        float ry = joint.rot.y;
        float rz = joint.rot.z;
        Fn8040Vector3 v(s_zero, s_zero, s_one);
        v = fn_8040D0AC(v, ry);
        v = fn_8040D118(v, rx);
        v = fn_8040D044(v, rz);
        if (!(v.z < -0.12186934f)) {
            float d = fn_8040CF90(v, inputDir);
            if (bestDot < d) {
                bestDot = d;
                best = &joint;
            }
        }
    }
    return best;
}

SonicteamUSA::System::JointPathData *
PathImpl::fn_800AC47C(std::list<SonicteamUSA::System::JointPathData> *joints, bool flag) {
    u32 mask;
    switch (UnkManager_8006D6A8::Instance()->m_selected) {
    case MISSION_DARK:
        mask = 0x40000;
        break;
    case MISSION_HERO:
        mask = 0x20000;
        break;
    default:
        mask = 0;
        break;
    }
    return fn_8001C5D8(joints, mask, flag);
}

SonicteamUSA::System::JointPathData *
PathImpl::fn_800AC3EC(SonicteamUSA::System::BranchCallBackParam &param) {
    SonicteamUSA::System::JointPathData *chosen;
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x14)) {
        chosen = fn_800AC47C(param.joints, false);
    } else {
        chosen = fn_800AC4F4(param.joints);
    }
    if (chosen == 0 && param.joints->size() != 0) {
        chosen = &param.joints->front();
    }
    return chosen;
}

int PathImpl::fn_800ABECC(const SearchParams &params) {
    if (UnkPathManager_8001B494::Instance()->fn_8001CDA0(
            &m_path, params.radius, &params.pos, &params.dir, &m_direction, FilterMain, 0)) {
        if (params.flag || !(m_path.fn_80018030() | m_path.fn_80017E2C())) {
            fn_800AC8D4(s_zero);
            m_path.SetBranchCallback(boost::bind(&PathImpl::fn_800AC3EC, this, _1));
            u32 flags = m_path.GetFlags();
            if ((flags & 0x80200) != 0) {
                Fn8040Vector3 pos;
                fn_800AC854(&pos, 0, 0);
                if (params.flag || fn_8040D1B4(&pos, &params.pos) < s_distThreshold1) {
                    if ((flags & 0x80000) != 0) {
                        m_kind = 3;
                    } else {
                        m_kind = 2;
                    }
                    return m_kind;
                }
            }
            if ((flags & 0x100) != 0) {
                m_kind = 1;
                return m_kind;
            }
            if ((flags & 0x8000) != 0) {
                Fn8040Vector3 pos;
                fn_800AC854(&pos, 0, 0);
                if (params.flag || fn_8040D1B4(&pos, &params.pos) < s_distThreshold2) {
                    m_kind = 4;
                    return m_kind;
                }
            }
        }
    }
    m_kind = 0;
    return m_kind;
}

PathImpl::SearchParams PathImpl::fn_800ABEA4(const Fn8040Vector3 &pos, const Fn8040Vector3 &dir,
                                             float radius) {
    return SearchParams(pos, dir, radius);
}

PathImpl::SearchParams PathImpl::fn_800ABDF8(const boost::shared_ptr<PlayerBase> &player) {
    /* Matching workaround: keeping the height and extra radius separate loads the height
     * first. Folding 40.0f into the sum or making extraRadius const reverses the two loads.
     * Revisit when the original search constants are identified. */
    const float height = player->field_0x274;
    float extraRadius = 40.0f;
    return SearchParams(player->m_position, fn_800796DC(player.get()), height + extraRadius);
}

} // namespace Player

extern "C" bool fn_800ABDCC(SonicteamUSA::System::PathCtrl *path) {
    return !path->m_data.expired();
}

static void EnsureImpl(UnkHandle_800ABCE8 *handle,
                       const boost::shared_ptr<Player::PlayerBase> &player);

UnkHandle_800ABCE8::UnkHandle_800ABCE8() : m_ptr() {}

UnkHandle_800ABCE8::UnkHandle_800ABCE8(const boost::weak_ptr<CharInfo> &target,
                                       SonicteamUSA::System::PathCtrl *path, int result)
    : m_ptr() {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(target.lock());
    if (player) {
        EnsureImpl(this, player);
        m_ptr->fn_800ACFF8(path, result);
        m_ptr->fn_800ACF34();
    }
}

UnkHandle_800ABCE8::~UnkHandle_800ABCE8() {}

extern "C" bool fn_800ABC68(UnkHandle_800ABCE8 *handle,
                            const boost::shared_ptr<Player::PlayerBase> &player) {
    EnsureImpl(handle, player);
    return handle->m_ptr->fn_800ACB90();
}

extern "C" int fn_800ABC0C(UnkHandle_800ABCE8 *handle,
                           const boost::shared_ptr<Player::PlayerBase> &player,
                           const Fn8040Vector3 &pos, const Fn8040Vector3 &dir, float radius,
                           bool arg5) {
    EnsureImpl(handle, player);
    return handle->m_ptr->fn_800ACB2C(pos, dir, radius, arg5);
}

extern "C" int fn_800ABBD8(UnkHandle_800ABCE8 *handle,
                           const boost::shared_ptr<Player::PlayerBase> &player) {
    EnsureImpl(handle, player);
    return handle->m_ptr->fn_800ACADC();
}

extern "C" bool fn_800ABBA4(UnkHandle_800ABCE8 *handle,
                            const boost::shared_ptr<Player::PlayerBase> &player) {
    EnsureImpl(handle, player);
    return handle->m_ptr->fn_800ACA50();
}

extern "C" void fn_800ABB80(UnkHandle_800ABCE8 *handle) {
    handle->m_ptr->fn_800AC980();
}

extern "C" int fn_800ABB48(UnkHandle_800ABCE8 *handle) {
    if (handle->m_ptr) {
        return handle->m_ptr->GetKind();
    }
    return 0;
}

extern "C" bool fn_800ABB14(UnkHandle_800ABCE8 *handle, float distance) {
    if (handle->m_ptr) {
        return handle->m_ptr->fn_800AC8D4(distance);
    }
    return false;
}

extern "C" void fn_800ABAE8(const UnkHandle_800ABCE8 *handle, Fn8040Vector3 *position,
                            Fn8040Vector3 *forward, Fn8040Vector3 *up) {
    if (handle->m_ptr) {
        handle->m_ptr->fn_800AC854(position, forward, up);
    }
}

extern "C" void fn_800ABAA4(UnkHandle_800ABCE8 *handle, bool flag) {
    if (handle->m_ptr) {
        handle->m_ptr->SetField0x30(flag);
    }
}

static void EnsureImpl(UnkHandle_800ABCE8 *handle,
                       const boost::shared_ptr<Player::PlayerBase> &player) {
    if (!handle->m_ptr) {
        handle->m_ptr = boost::shared_ptr<Player::PathImpl>(new Player::PathImpl(player));
    }
}

namespace {
const float s_zero = 0.0f;
const float s_one = 1.0f;
const float s_minusOne = -1.0f;
const float s_defaultDistance = 10.0f;
} // namespace
