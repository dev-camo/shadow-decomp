/* Player path-following implementation (Player::PathImpl, class name from RTTI in .rodata;
 * filename inferred from Player::PathImpl and adjacent Player* units). */
#include "Game/MetersToUnits.h"
#include "Game/UnkHandle_800ABCE8.h"

#include "Game/CharInfo.h"
#include "Game/PathCtrl.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/MissionManager.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <list>

namespace {
/* The distances from the path position within which fn_800ABECC takes the two kinds of path, and
 * the distance that the joint search covers (names inferred). */
const float s_distThreshold1 = MetersToUnits(1.0f);
const float s_distThreshold2 = MetersToUnits(1.0f);
const float s_jointSearchDist = MetersToUnits(60.0f);

} // namespace

namespace Player {

class PathImpl {
  public:
    /* Search parameters passed to fn_800ABECC (name inferred). */
    struct SearchParams {
        SearchParams(const Vector3 &p, const Vector3 &d, float r)
            : pos(p), dir(d), radius(r), flag(false) {}

        /* 0x00 */ Vector3 pos;
        /* 0x0C */ Vector3 dir;
        /* 0x18 */ float radius;
        /* 0x1C */ bool flag;
    };

    PathImpl(const boost::shared_ptr<PlayerBase> &player);
    ~PathImpl();

    void fn_800ACFF8(const SonicteamUSA::System::PathCtrl *path, int dir);
    void fn_800ACF34();
    bool fn_800ACB90();
    int fn_800ACB2C(const Vector3 &pos, const Vector3 &dir, float radius, bool flag);
    int fn_800ACADC();
    bool fn_800ACA50();
    void fn_800AC980();
    bool fn_800AC8D4(float distance);
    void fn_800AC854(Vector3 *position, Vector3 *forward, Vector3 *up);
    void fn_800AC724(const Vector3 &pos, const UnkRotation3 &rot);
    SonicteamUSA::System::JointPathData *
    fn_800AC4F4(SonicteamUSA::System::UnkJointPathList_80019910 *joints);
    SonicteamUSA::System::JointPathData *
    fn_800AC47C(SonicteamUSA::System::UnkJointPathList_80019910 *joints, bool flag);
    SonicteamUSA::System::JointPathData *
    fn_800AC3EC(SonicteamUSA::System::BranchCallBackParam &param);
    int fn_800ABECC(const SearchParams &params);
    SearchParams fn_800ABEA4(const Vector3 &pos, const Vector3 &dir, float radius);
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
    /* 0x08 */ Vector3 m_position;
    /* 0x14 */ Vector3 m_forward;
    /* 0x20 */ Vector3 m_up;
    /* 0x2C */ s32 m_kind; /* name inferred */
    /* 0x30 */ u8 field_0x30;
    /* 0x34 */ SonicteamUSA::System::PathCtrl m_path;
    /* 0x8C */ int m_direction;
};
CHECK_SIZEOF(PathImpl, 0x90);

PathImpl::PathImpl(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player), field_0x30(false) {}

PathImpl::~PathImpl() {}

void PathImpl::fn_800ACFF8(const SonicteamUSA::System::PathCtrl *path, int dir) {
    m_path = *path;
    m_direction = dir;
}

void PathImpl::fn_800ACF34() {
    if (m_path.IsValid()) {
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
    Vector3 down(0.0f, 0.0f, -1.0f);
    if (pathManager->fn_8001CDA0(&m_path, 0.0f, &m_player->m_position, &down, &m_direction,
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
        fn_800AC8D4(0.0f);
        m_direction = 0;
        m_kind = 5;
        m_path.SetBranchCallback(boost::bind(&PathImpl::fn_800AC3EC, this, _1));
        return true;
    }
    return false;
}

int PathImpl::fn_800ACB2C(const Vector3 &pos, const Vector3 &dir, float radius, bool flag) {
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
    if (m_path.IsValid()) {
        int dir;
        if (m_path.fn_80018150(&params.pos, &params.dir, &dir, params.radius)) {
            fn_800AC8D4(0.0f);
            return true;
        }
    }
    return false;
}

void PathImpl::fn_800AC980() {
    SearchParams params = fn_800ABDF8(m_player);
    if (m_path.IsValid()) {
        if (m_path.fn_80018150(&params.pos, &params.dir, &m_direction, params.radius)) {
            fn_800AC8D4(0.0f);
        }
    }
}

bool PathImpl::fn_800AC8D4(float distance) {
    UnkPathManager_8001B494 *pathManager = UnkPathManager_8001B494::Instance();
    bool moved = false;
    Vector3 pos;
    UnkRotation3 rot;
    if (m_path.IsValid()) {
        moved = !pathManager->fn_8001C91C(&m_path, m_direction, &pos, distance, &rot, field_0x30);
        fn_800AC724(pos, rot);
    }
    return moved;
}

void PathImpl::fn_800AC854(Vector3 *position, Vector3 *forward, Vector3 *up) {
    if (m_path.IsValid()) {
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

void PathImpl::fn_800AC724(const Vector3 &pos, const UnkRotation3 &rot) {
    m_position = pos;
    m_up = Vector3(0.0f, 1.0f, 0.0f);
    m_up = RotateY(m_up, rot.y);
    m_up = RotateX(m_up, rot.x);
    m_up = RotateZ(m_up, rot.z);
    m_forward = Vector3(0.0f, 0.0f, m_direction == 1 ? 1.0f : -1.0f);
    m_forward = RotateY(m_forward, rot.y);
    m_forward = RotateX(m_forward, rot.x);
    m_forward = RotateZ(m_forward, rot.z);
}

SonicteamUSA::System::JointPathData *
PathImpl::fn_800AC4F4(SonicteamUSA::System::UnkJointPathList_80019910 *joints) {
    SonicteamUSA::System::JointPathData *best = 0;
    float bestDot = -100.0f;
    Vector3 inputDir = m_player->m_inputVector;
    if (inputDir.x * inputDir.x + inputDir.y * inputDir.y + inputDir.z * inputDir.z < 0.0001f) {
        inputDir = Vector3(0.0f, 0.0f, 1.0f);
    } else {
        Vector2 angles = fn_8040F664(m_forward);
        inputDir = RotateX(inputDir, -angles.x);
        inputDir = RotateY(inputDir, -angles.y);
        inputDir.Normalize();
    }

    for (std::list<SonicteamUSA::System::JointPathData>::iterator it = joints->begin();
         it != joints->end(); it++) {
        SonicteamUSA::System::JointPathData &joint = *it;
        float rx = joint.rot.x;
        float ry = joint.rot.y;
        float rz = joint.rot.z;
        Vector3 v(0.0f, 0.0f, 1.0f);
        v = RotateY(v, ry);
        v = RotateX(v, rx);
        v = RotateZ(v, rz);
        if (!(v.z < -0.12186934f)) {
            float d = Dot(v, inputDir);
            if (bestDot < d) {
                bestDot = d;
                best = &joint;
            }
        }
    }
    return best;
}

SonicteamUSA::System::JointPathData *
PathImpl::fn_800AC47C(SonicteamUSA::System::UnkJointPathList_80019910 *joints, bool flag) {
    u32 mask;
    switch (MissionManager::Instance()->m_selected) {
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
    return joints->fn_8001C5D8(mask, flag);
}

SonicteamUSA::System::JointPathData *
PathImpl::fn_800AC3EC(SonicteamUSA::System::BranchCallBackParam &param) {
    SonicteamUSA::System::JointPathData *chosen;
    if (m_player->m_status.Test(PlayerStatus::ChaosControl)) {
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
            fn_800AC8D4(0.0f);
            m_path.SetBranchCallback(boost::bind(&PathImpl::fn_800AC3EC, this, _1));
            u32 flags = m_path.GetFlags();
            if ((flags & 0x80200) != 0) {
                Vector3 pos;
                fn_800AC854(&pos, 0, 0);
                if (params.flag || Distance(pos, params.pos) < s_distThreshold1) {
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
                Vector3 pos;
                fn_800AC854(&pos, 0, 0);
                if (params.flag || Distance(pos, params.pos) < s_distThreshold2) {
                    m_kind = 4;
                    return m_kind;
                }
            }
        }
    }
    m_kind = 0;
    return m_kind;
}

PathImpl::SearchParams PathImpl::fn_800ABEA4(const Vector3 &pos, const Vector3 &dir, float radius) {
    return SearchParams(pos, dir, radius);
}

PathImpl::SearchParams PathImpl::fn_800ABDF8(const boost::shared_ptr<PlayerBase> &player) {
    return SearchParams(player->m_position, player->GetForward(),
                        player->GetRadius() + MetersToUnits(4.0f));
}

} // namespace Player

/* Matching workaround: order-only stand-in for a function that the linker removed from the shipped
 * binary (its name and body are unknown). The compiler writes its copy of an inline function behind
 * the first function that uses it. The copy of PathCtrl::IsValid stands here (USA (GUPE8P)
 * 0x800ABDCC), between two functions that do not use it, so another function that uses it was
 * defined here. In the RC1 prototype (disc ID GUPP8P), whose fn_800ACF34, fn_800ACA50, fn_800AC980
 * and fn_800AC8D4 do not test the path yet, the copy stands behind fn_800AC854 (0x800AB60C).
 * Revisit if the original function is found. */
bool UnkDeadStripped_800ABDCC(const SonicteamUSA::System::PathCtrl &path) {
    return path.IsValid();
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
                           const boost::shared_ptr<Player::PlayerBase> &player, const Vector3 &pos,
                           const Vector3 &dir, float radius, bool arg5) {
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

extern "C" void fn_800ABAE8(const UnkHandle_800ABCE8 *handle, Vector3 *position, Vector3 *forward,
                            Vector3 *up) {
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

/* Matching workaround: order-only stand-in for a function that the linker removed from the shipped
 * binary (its name and body are unknown). .sdata2 starts with 0, 1, -1 and 10 (USA (GUPE8P)
 * 0x805F2C30-0x805F2C3C), in front of the 40 of fn_800ABDF8, although only functions behind
 * fn_800ABDF8 and the static initialiser load them. The compiler creates a function's constants
 * when it generates the function, and it generates the last function of a file first, so one or
 * more functions in front of fn_800ABDF8, that is further down in the source, used the four values
 * in this order. One function at the end of the file stands for them. Revisit if they are found. */
void UnkDeadStripped_800AB8BC(Vector3 *up, Vector3 *forward, float *distance) {
    up->Set(0.0f, 1.0f, 0.0f);
    forward->Set(0.0f, 0.0f, -1.0f);
    *distance = MetersToUnits(1.0f);
}
