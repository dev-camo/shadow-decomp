/* The path that a player follows (Game/PlayerPath.h) and its implementation, Player::PathImpl
 * (class name from RTTI). The file name is inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/PlayerPath.h"
#include "Game/CharInfo.h"
#include "Game/MetersToUnits.h"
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
/* How far a rail and a Dark Spin path may be from the place of the search for Search to take them,
 * and how far SearchChaosControlPath looks ahead for joints (names inferred). */
const float s_grindDistance = MetersToUnits(1.0f);
const float s_darkSpinDistance = MetersToUnits(1.0f);
const float s_jointSearchDistance = MetersToUnits(60.0f);

} // namespace

namespace Player {

class PathImpl {
  public:
    /* Where Search looks for a path (names inferred). dir picks the direction of travel; acceptAny
     * is the one of Path::SearchAt. */
    struct SearchParams {
        SearchParams(const Vector3 &p, const Vector3 &d, float r)
            : pos(p), dir(d), radius(r), acceptAny(false) {}

        /* 0x00 */ Vector3 pos;
        /* 0x0C */ Vector3 dir;
        /* 0x18 */ float radius;
        /* 0x1C */ bool acceptAny;
    };

    PathImpl(const boost::shared_ptr<PlayerBase> &player);
    ~PathImpl();

    void SetPath(const SonicteamUSA::System::PathCtrl *path, int dir);
    void SetBranchCallback();
    bool SearchChaosControlPath();
    Path::Kind SearchAt(const Vector3 &pos, const Vector3 &dir, float radius, bool acceptAny);
    Path::Kind SearchAtPlayer();
    bool MoveToPlayer();
    void AlignToPlayer();
    bool Move(float distance);
    void GetTransform(Vector3 *position, Vector3 *forward, Vector3 *up);
    void SetTransform(const Vector3 &pos, const UnkRotation3 &rot);
    SonicteamUSA::System::JointPathData *
    SelectJointByInput(SonicteamUSA::System::UnkJointPathList_80019910 *joints);
    SonicteamUSA::System::JointPathData *
    SelectJointByMission(SonicteamUSA::System::UnkJointPathList_80019910 *joints, bool flag);
    SonicteamUSA::System::JointPathData *OnBranch(SonicteamUSA::System::BranchCallBackParam &param);
    Path::Kind Search(const SearchParams &params);
    SearchParams MakeSearchParams(const Vector3 &pos, const Vector3 &dir, float radius);
    SearchParams MakeSearchParams(const boost::shared_ptr<PlayerBase> &player);

    /* Matching workaround: inferred inline functions (names inferred), of which no copy is known.
     * Path::GetKind and Path::SetRotationBlend call the shared pointer's operator-> out of line
     * (its copy is at 0x800ABAE0 in USA (GUPE8P)), which this compiler does when the operator
     * supplies the object of an expanded inline call. When they use the members directly through
     * m_impl, it expands the operator in place (measured). Revisit if a build that keeps the
     * functions turns up. */
    Path::Kind GetKind() const {
        return m_kind;
    }
    void SetRotationBlend(bool blend) {
        m_blendRotation = blend;
    }

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x08 */ Vector3 m_position;
    /* 0x14 */ Vector3 m_forward;
    /* 0x20 */ Vector3 m_up;
    /* 0x2C */ Path::Kind m_kind;
    /* 0x30 */ u8 m_blendRotation; /* a u8 like the parameter of AdvanceAlongPath that takes it */
    /* 0x34 */ SonicteamUSA::System::PathCtrl m_path;
    /* 0x8C */ int m_direction;
};
CHECK_SIZEOF(PathImpl, 0x90);

PathImpl::PathImpl(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player), m_blendRotation(false) {}

PathImpl::~PathImpl() {}

void PathImpl::SetPath(const SonicteamUSA::System::PathCtrl *path, int dir) {
    m_path = *path;
    m_direction = dir;
}

void PathImpl::SetBranchCallback() {
    if (m_path.IsValid()) {
        m_path.SetBranchCallback(boost::bind(&PathImpl::OnBranch, this, _1));
    }
}

namespace {

/* The filters that Search and SearchChaosControlPath pass to
 * UnkPathManager_8001B494::FindNearestPath (names inferred). The first takes loops (0x100), rails
 * (0x200, and 0x80000 for those that hurt) and Dark Spin paths (0x8000). */
bool IsPlayerPath(const UnkPathFilterRecord_8001CDA0 *record) {
    return (record->field_0x0 & 0x88300) != 0;
}

bool IsChaosControlPath(const UnkPathFilterRecord_8001CDA0 *record) {
    return (record->field_0x0 & 0x6000) != 0;
}

} // namespace

bool PathImpl::SearchChaosControlPath() {
    UnkPathManager_8001B494 *pathManager = UnkPathManager_8001B494::Instance();
    m_kind = Path::KIND_NONE;
    Vector3 down(0.0f, 0.0f, -1.0f);
    if (pathManager->FindNearestPath(&m_path, 0.0f, &m_player->m_position, &down, &m_direction,
                                     IsChaosControlPath, 0)) {
        if (m_path.IsAtEnd()) {
            return false;
        }
        SonicteamUSA::System::UnkJointPathList_80019910 *joints =
            m_path.CollectBranchJoints(s_jointSearchDistance, 1, 0);
        if (joints != 0) {
            SonicteamUSA::System::JointPathData *chosen = SelectJointByMission(joints, true);
            if (chosen != 0) {
                AttachPathToJoint(chosen, &m_path, &m_direction);
            }
            delete joints;
        }
        Move(0.0f);
        m_direction = 0;
        m_kind = Path::KIND_CHAOS_CONTROL;
        m_path.SetBranchCallback(boost::bind(&PathImpl::OnBranch, this, _1));
        return true;
    }
    return false;
}

Path::Kind PathImpl::SearchAt(const Vector3 &pos, const Vector3 &dir, float radius,
                              bool acceptAny) {
    SearchParams params = MakeSearchParams(pos, dir, radius);
    params.acceptAny = acceptAny;
    return Search(params);
}

Path::Kind PathImpl::SearchAtPlayer() {
    SearchParams params = MakeSearchParams(m_player);
    return Search(params);
}

bool PathImpl::MoveToPlayer() {
    SearchParams params = MakeSearchParams(m_player);
    if (m_path.IsValid()) {
        int dir;
        if (m_path.FindNearestOnLink(&params.pos, &params.dir, &dir, params.radius)) {
            Move(0.0f);
            return true;
        }
    }
    return false;
}

void PathImpl::AlignToPlayer() {
    SearchParams params = MakeSearchParams(m_player);
    if (m_path.IsValid()) {
        if (m_path.FindNearestOnLink(&params.pos, &params.dir, &m_direction, params.radius)) {
            Move(0.0f);
        }
    }
}

bool PathImpl::Move(float distance) {
    UnkPathManager_8001B494 *pathManager = UnkPathManager_8001B494::Instance();
    bool moved = false;
    Vector3 pos;
    UnkRotation3 rot;
    if (m_path.IsValid()) {
        moved = !pathManager->AdvanceAlongPath(&m_path, m_direction, &pos, distance, &rot,
                                               m_blendRotation);
        SetTransform(pos, rot);
    }
    return moved;
}

void PathImpl::GetTransform(Vector3 *position, Vector3 *forward, Vector3 *up) {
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

void PathImpl::SetTransform(const Vector3 &pos, const UnkRotation3 &rot) {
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

/* Returns the joint whose path branches off closest to the direction of the player's input, or
 * closest to straight on when there is no input. Skips the paths that turn by more than 97 degrees;
 * returns null when none is left. */
SonicteamUSA::System::JointPathData *
PathImpl::SelectJointByInput(SonicteamUSA::System::UnkJointPathList_80019910 *joints) {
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

/* Returns the joint that SelectJoint finds with the path flag of the selected mission's route:
 * 0x40000 for the dark mission, 0x20000 for the hero mission, none for the normal one. */
SonicteamUSA::System::JointPathData *
PathImpl::SelectJointByMission(SonicteamUSA::System::UnkJointPathList_80019910 *joints, bool flag) {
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
    return joints->SelectJoint(mask, flag);
}

/* Chooses the path to go on with where several meet: by the selected mission during Chaos Control,
 * otherwise by the player's input. Takes the first one when that gives none. */
SonicteamUSA::System::JointPathData *
PathImpl::OnBranch(SonicteamUSA::System::BranchCallBackParam &param) {
    SonicteamUSA::System::JointPathData *chosen;
    if (m_player->m_status.Test(PlayerStatus::ChaosControl)) {
        chosen = SelectJointByMission(param.joints, false);
    } else {
        chosen = SelectJointByInput(param.joints);
    }
    if (chosen == 0 && param.joints->size() != 0) {
        chosen = &param.joints->front();
    }
    return chosen;
}

Path::Kind PathImpl::Search(const SearchParams &params) {
    if (UnkPathManager_8001B494::Instance()->FindNearestPath(
            &m_path, params.radius, &params.pos, &params.dir, &m_direction, IsPlayerPath, 0)) {
        if (params.acceptAny || !(m_path.IsAtStart() | m_path.IsAtEnd())) {
            Move(0.0f);
            m_path.SetBranchCallback(boost::bind(&PathImpl::OnBranch, this, _1));
            u32 flags = m_path.GetFlags();
            if ((flags & 0x80200) != 0) {
                Vector3 pos;
                GetTransform(&pos, 0, 0);
                if (params.acceptAny || Distance(pos, params.pos) < s_grindDistance) {
                    if ((flags & 0x80000) != 0) {
                        m_kind = Path::KIND_GRIND_DAMAGE;
                    } else {
                        m_kind = Path::KIND_GRIND;
                    }
                    return m_kind;
                }
            }
            if ((flags & 0x100) != 0) {
                m_kind = Path::KIND_LOOP;
                return m_kind;
            }
            if ((flags & 0x8000) != 0) {
                Vector3 pos;
                GetTransform(&pos, 0, 0);
                if (params.acceptAny || Distance(pos, params.pos) < s_darkSpinDistance) {
                    m_kind = Path::KIND_DARK_SPIN;
                    return m_kind;
                }
            }
        }
    }
    m_kind = Path::KIND_NONE;
    return m_kind;
}

PathImpl::SearchParams PathImpl::MakeSearchParams(const Vector3 &pos, const Vector3 &dir,
                                                  float radius) {
    return SearchParams(pos, dir, radius);
}

PathImpl::SearchParams PathImpl::MakeSearchParams(const boost::shared_ptr<PlayerBase> &player) {
    return SearchParams(player->m_position, player->GetForward(),
                        player->GetRadius() + MetersToUnits(4.0f));
}

} // namespace Player

/* Matching workaround: order-only stand-in for a function that the linker removed from the shipped
 * binary (its name and body are unknown). The compiler writes its copy of an inline function behind
 * the first function that uses it. The copy of PathCtrl::IsValid stands here (USA (GUPE8P)
 * 0x800ABDCC), between two functions that do not use it, so another function that uses it was
 * defined here. In the RC1 prototype (disc ID GUPP8P), whose SetBranchCallback, MoveToPlayer,
 * AlignToPlayer and Move do not test the path yet, the copy stands behind GetTransform
 * (0x800AB60C). Revisit if the original function is found. */
bool UnkDeadStripped_800ABDCC(const SonicteamUSA::System::PathCtrl &path) {
    return path.IsValid();
}

namespace Player {

Path::Path() : m_impl() {}

Path::Path(const boost::weak_ptr<CharInfo> &character, SonicteamUSA::System::PathCtrl *pathCtrl,
           int direction)
    : m_impl() {
    boost::shared_ptr<PlayerBase> player =
        boost::dynamic_pointer_cast<PlayerBase>(character.lock());
    if (player) {
        CreateImpl(player);
        m_impl->SetPath(pathCtrl, direction);
        m_impl->SetBranchCallback();
    }
}

Path::~Path() {}

bool Path::SearchChaosControlPath(const boost::shared_ptr<PlayerBase> &player) {
    CreateImpl(player);
    return m_impl->SearchChaosControlPath();
}

Path::Kind Path::SearchAt(const boost::shared_ptr<PlayerBase> &player, const Vector3 &position,
                          const Vector3 &direction, float radius, bool acceptAny) {
    CreateImpl(player);
    return m_impl->SearchAt(position, direction, radius, acceptAny);
}

Path::Kind Path::SearchAtPlayer(const boost::shared_ptr<PlayerBase> &player) {
    CreateImpl(player);
    return m_impl->SearchAtPlayer();
}

bool Path::MoveToPlayer(const boost::shared_ptr<PlayerBase> &player) {
    CreateImpl(player);
    return m_impl->MoveToPlayer();
}

void Path::AlignToPlayer() {
    m_impl->AlignToPlayer();
}

Path::Kind Path::GetKind() {
    if (m_impl) {
        return m_impl->GetKind();
    }
    return KIND_NONE;
}

bool Path::Move(float distance) {
    if (m_impl) {
        return m_impl->Move(distance);
    }
    return false;
}

void Path::GetTransform(Vector3 *position, Vector3 *forward, Vector3 *up) const {
    if (m_impl) {
        m_impl->GetTransform(position, forward, up);
    }
}

void Path::SetRotationBlend(bool blend) {
    if (m_impl) {
        m_impl->SetRotationBlend(blend);
    }
}

/* Makes the implementation if there is none yet. */
void Path::CreateImpl(const boost::shared_ptr<PlayerBase> &player) {
    if (!m_impl) {
        m_impl = boost::shared_ptr<PathImpl>(new PathImpl(player));
    }
}

} // namespace Player

/* Matching workaround: order-only stand-in for a function that the linker removed from the shipped
 * binary (its name and body are unknown). .sdata2 starts with 0, 1, -1 and 10 (USA (GUPE8P)
 * 0x805F2C30-0x805F2C3C), in front of the 40 of MakeSearchParams, although only functions behind
 * MakeSearchParams and the static initialiser load them. The compiler creates a function's
 * constants when it generates the function, and it generates the last function of a file first, so
 * one or more functions in front of MakeSearchParams, that is further down in the source, used the
 * four values in this order. One function at the end of the file stands for them. Revisit if they
 * are found. */
void UnkDeadStripped_800AB8BC(Vector3 *up, Vector3 *forward, float *distance) {
    up->Set(0.0f, 1.0f, 0.0f);
    forward->Set(0.0f, 0.0f, -1.0f);
    *distance = MetersToUnits(1.0f);
}
