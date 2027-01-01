/* The path that a player follows (PlayerPath.h) and its implementation, Player::PathImpl
 * (class name from RTTI). The file name is inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerPath.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Path/PathCtrl.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Math/NearZero.h"
#include "Game/Math/Geometry.h"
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

    void SetPath(const SonicteamUSA::System::PathCtrl *path, PathDirection direction);
    void SetBranchCallback();
    bool SearchChaosControlPath();
    Path::Kind SearchAt(const Vector3 &pos, const Vector3 &dir, float radius, bool acceptAny);
    Path::Kind SearchAtPlayer();
    bool MoveToPlayer();
    void AlignToPlayer();
    bool Move(float distance);
    void GetTransform(Vector3 *position, Vector3 *forward, Vector3 *up);
    void SetTransform(const Vector3 &pos, const Angle3 &rot);
    SonicteamUSA::System::JointPathData *
    SelectJointByInput(SonicteamUSA::System::JointPathList *joints);
    SonicteamUSA::System::JointPathData *
    SelectJointByMission(SonicteamUSA::System::JointPathList *joints, bool reversed);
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
    /* 0x30 */ bool m_blendRotation;
    /* 0x34 */ SonicteamUSA::System::PathCtrl m_path;
    /* 0x8C */ PathDirection m_direction;
};
CHECK_SIZEOF_GC(PathImpl, 0x90);
CHECK_SIZEOF_PS2(PathImpl, 0xA0);

PathImpl::PathImpl(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player), m_blendRotation(false) {}

PathImpl::~PathImpl() {}

void PathImpl::SetPath(const SonicteamUSA::System::PathCtrl *path, PathDirection direction) {
    m_path = *path;
    m_direction = direction;
}

void PathImpl::SetBranchCallback() {
    if (m_path.IsValid()) {
        m_path.SetBranchCallback(boost::bind(&PathImpl::OnBranch, this, _1));
    }
}

namespace {

/* The filters that Search and SearchChaosControlPath pass to PathManager::FindNearestPath (names
 * inferred). */
bool IsPlayerPath(const PathFilterRecord *record) {
    return (record->flags &
            (PATH_FLAG_LOOP | PATH_FLAG_GRIND | PATH_FLAG_DARK_SPIN | PATH_FLAG_GRIND_DAMAGE)) != 0;
}

bool IsChaosControlPath(const PathFilterRecord *record) {
    return (record->flags & (PATH_FLAG_CHAOS_CONTROL | PATH_FLAG_UNUSED_4000)) != 0;
}

} // namespace

bool PathImpl::SearchChaosControlPath() {
    PathManager *pathManager = PathManager::Instance();
    m_kind = Path::KIND_NONE;
    Vector3 down(0.0f, 0.0f, -1.0f);
    if (pathManager->FindNearestPath(&m_path, &m_player->m_position, 0.0f, &down, &m_direction,
                                     IsChaosControlPath, 0)) {
        if (m_path.IsAtEnd()) {
            return false;
        }
        SonicteamUSA::System::JointPathList *joints =
            m_path.CollectBranchJoints(s_jointSearchDistance, PATH_DIRECTION_BACKWARD, 0);
        if (joints) {
            SonicteamUSA::System::JointPathData *chosen = SelectJointByMission(joints, true);
            if (chosen) {
                chosen->AttachPath(&m_path, &m_direction);
            }
            delete joints;
        }
        Move(0.0f);
        m_direction = PATH_DIRECTION_FORWARD;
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
        PathDirection dir;
        if (m_path.MoveToNearestPoint(&params.pos, &params.dir, &dir, params.radius)) {
            Move(0.0f);
            return true;
        }
    }
    return false;
}

void PathImpl::AlignToPlayer() {
    SearchParams params = MakeSearchParams(m_player);
    if (m_path.IsValid()) {
        if (m_path.MoveToNearestPoint(&params.pos, &params.dir, &m_direction, params.radius)) {
            Move(0.0f);
        }
    }
}

bool PathImpl::Move(float distance) {
    PathManager *pathManager = PathManager::Instance();
    bool moved = false;
    Vector3 pos;
    Angle3 rot;
    if (m_path.IsValid()) {
        moved = !pathManager->AdvanceAlongPath(&m_path, distance, m_direction, &pos, &rot,
                                               m_blendRotation);
        SetTransform(pos, rot);
    }
    return moved;
}

void PathImpl::GetTransform(Vector3 *position, Vector3 *forward, Vector3 *up) {
    if (m_path.IsValid()) {
        if (position) {
            *position = m_position;
        }
        if (up) {
            *up = m_up;
        }
        if (forward) {
            *forward = m_forward;
        }
    }
}

void PathImpl::SetTransform(const Vector3 &pos, const Angle3 &rot) {
    m_position = pos;
    m_up = Vector3(0.0f, 1.0f, 0.0f);
    m_up = RotateY(m_up, rot.y);
    m_up = RotateX(m_up, rot.x);
    m_up = RotateZ(m_up, rot.z);
    m_forward = Vector3(0.0f, 0.0f, m_direction == PATH_DIRECTION_BACKWARD ? 1.0f : -1.0f);
    m_forward = RotateY(m_forward, rot.y);
    m_forward = RotateX(m_forward, rot.x);
    m_forward = RotateZ(m_forward, rot.z);
}

/* Returns the joint whose path branches off closest to the direction of the player's input, or
 * closest to straight on when there is no input. Skips the paths that turn by more than 97 degrees;
 * returns null when none is left. */
SonicteamUSA::System::JointPathData *
PathImpl::SelectJointByInput(SonicteamUSA::System::JointPathList *joints) {
    SonicteamUSA::System::JointPathData *best = 0;
    float bestDot = -100.0f;
    Vector3 inputDir = m_player->m_inputVector;
    if (IsNearZero(inputDir)) {
        inputDir = Vector3(0.0f, 0.0f, 1.0f);
    } else {
        Angle2 angles = ZAxisToAngles(m_forward);
        inputDir = RotateX(inputDir, -angles.x);
        inputDir = RotateY(inputDir, -angles.y);
        inputDir.Normalize();
    }

    for (std::list<SonicteamUSA::System::JointPathData>::iterator it = joints->begin();
         it != joints->end(); it++) {
        SonicteamUSA::System::JointPathData &joint = *it;
        float rx = joint.rotation.x;
        float ry = joint.rotation.y;
        float rz = joint.rotation.z;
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

/* Returns the joint that SelectJoint finds for the selected mission's route; the normal mission has
 * no flag of its own. */
SonicteamUSA::System::JointPathData *
PathImpl::SelectJointByMission(SonicteamUSA::System::JointPathList *joints, bool reversed) {
    u32 mask;
    switch (MissionManager::Instance()->m_selected) {
    case Mission::Type::Dark:
        mask = PATH_FLAG_DARK;
        break;
    case Mission::Type::Hero:
        mask = PATH_FLAG_HERO;
        break;
    default:
        mask = 0;
        break;
    }
    return joints->SelectJoint(mask, reversed);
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
    if (!chosen && param.joints->size() != 0) {
        chosen = &param.joints->front();
    }
    return chosen;
}

Path::Kind PathImpl::Search(const SearchParams &params) {
    if (PathManager::Instance()->FindNearestPath(&m_path, &params.pos, params.radius, &params.dir,
                                                 &m_direction, IsPlayerPath, 0)) {
        if (params.acceptAny || !(m_path.IsAtStart() | m_path.IsAtEnd())) {
            Move(0.0f);
            m_path.SetBranchCallback(boost::bind(&PathImpl::OnBranch, this, _1));
            u32 flags = m_path.GetFlags();
            if ((flags & (PATH_FLAG_GRIND | PATH_FLAG_GRIND_DAMAGE)) != 0) {
                Vector3 pos;
                GetTransform(&pos, 0, 0);
                if (params.acceptAny || Distance(pos, params.pos) < s_grindDistance) {
                    if ((flags & PATH_FLAG_GRIND_DAMAGE) != 0) {
                        m_kind = Path::KIND_GRIND_DAMAGE;
                    } else {
                        m_kind = Path::KIND_GRIND;
                    }
                    return m_kind;
                }
            }
            if ((flags & PATH_FLAG_LOOP) != 0) {
                m_kind = Path::KIND_LOOP;
                return m_kind;
            }
            if ((flags & PATH_FLAG_DARK_SPIN) != 0) {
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
           PathDirection direction)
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
