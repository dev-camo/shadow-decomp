#ifndef GAME_PATH_PATHCTRL_H
#define GAME_PATH_PATHCTRL_H

/* <list> comes before boost/function.hpp: GC/2.7 emits the members of class templates in the order
 * in which the templates are defined, and PathCtrl.cpp has list's before function1's. */
#include <list>
#include <vector>
#include "Game/System/Callback.h"
#include "Game/Path/PathDirection.h"
#include "Game/Math/Plane.h"
#include "Game/Math/RotateOrder.h"
#include "Game/System/Singleton.h"
#include "Game/System/AllocateMemory.h"
#include "Game/Math/Geometry.h"
#include "rw/rwcore.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The bits of a path's flags. The names of the paths have an abbreviation for each bit that a file
 * sets: stg0100_jn_cc_010, for example, has the flags 0x2001. In all 974 paths of the discs of USA
 * (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P) a bit is set exactly when its abbreviation is in the
 * name. The words here are inferred from the abbreviations and from what the code does with such a
 * path. */
enum PathFlag {
    PATH_FLAG_JOINT = 0x1,            /* "jn": RegisterPath joins it to other paths */
    PATH_FLAG_CIRCLE = 0x2,           /* "cr": its end leads to its start */
    PATH_FLAG_PRIORITY = 0x4,         /* "pr": preferred where several paths meet */
    PATH_FLAG_LOOP = 0x100,           /* "lp": Player::Path::KIND_LOOP */
    PATH_FLAG_GRIND = 0x200,          /* "gr": a rail (KIND_GRIND) */
    PATH_FLAG_ENEMY = 0x400,          /* "en": for enemies; no code tests it */
    PATH_FLAG_OBJECT = 0x800,         /* "ob": for the stage's objects; no code tests it */
    PATH_FLAG_CHAOS_CONTROL = 0x2000, /* "cc": KIND_CHAOS_CONTROL */
    PATH_FLAG_UNUSED_4000 = 0x4000,   /* accepted for Chaos Control, but in no file */
    PATH_FLAG_DARK_SPIN = 0x8000,     /* "ds": KIND_DARK_SPIN */
    PATH_FLAG_AIR_WING = 0x10000,     /* "aw": for the vehicles AirWing and AirBolt */
    PATH_FLAG_HERO = 0x20000,         /* "hr": the way of Chaos Control in a hero mission */
    PATH_FLAG_DARK = 0x40000,         /* "dr": the way of Chaos Control in a dark mission */
    PATH_FLAG_GRIND_DAMAGE = 0x80000, /* "gd": a rail that hurts (KIND_GRIND_DAMAGE) */
    PATH_FLAG_USER_1 = 0x400000,      /* "u1": its use depends on the stage */
    PATH_FLAG_USER_2 = 0x800000       /* "u2": one path of stage 300; no code tests it */
};

namespace SonicteamUSA {
namespace System {

struct PathData;
class PathCtrl;
struct JointPathData;

/* Paths that are joined to each other (the class and its names are inferred from the functions). A
 * path without joints has a group of its own. */
struct PathGroup {
    /* 0x00 */ float length;    /* the lengths of all its paths together */
    /* 0x04 */ Vector3 boxHigh; /* corners of the box around the paths */
    /* 0x10 */ Vector3 boxLow;
    /* 0x1C */ boost::weak_ptr<PathData> startPath; /* the path that the group begins with */
    /* 0x24 */ boost::weak_ptr<PathData> endPath;   /* the path that it ends with */
    /* 0x2C */ std::list<boost::shared_ptr<PathData> > paths;
    /* 0x38 */ bool hasBranch;             /* an end of a path has more than one joint */
    /* 0x39 */ char name[0x14];            /* the first path's name, cut to 19 characters */
    /* 0x4D */ u8 field_0x4D[0x54 - 0x4D]; /* unknown: RegisterPath allocates 0x54 bytes */

    /* Starts a group with path as its only path (USA 0x8001B748). */
    PathGroup(boost::shared_ptr<PathData> path);
    /* Takes the group out of the path manager's list. */
    ~PathGroup();
    /* Groups come from AllocateMemory (USA 0x80019AD8); JoinPaths's delete frees them with
     * FreeMemory. */
    static void *operator new(size_t size);
    static void operator delete(void *memory) {
        FreeMemory(memory);
    }

    /* Puts path on the point of the group's paths that is nearest to pos and returns whether there
     * is one within radius (at any distance when radius is 0). path must be on this group already:
     * the group's box is read through it. dir may be zero but not null. When it is not zero and
     * outDir is not null, outDir becomes PATH_DIRECTION_BACKWARD if the path, from its first point
     * to its last, runs against dir there, else PATH_DIRECTION_FORWARD. Unlike FindNearestPath it
     * leaves the m_reversed of path as it is. */
    bool FindNearestPoint(PathCtrl *path, const Vector3 *pos, const Vector3 *dir,
                          PathDirection *outDir, float radius);
    /* Sets joint's rotation to the turn from the direction of data, at its start (atStart) or its
     * end, to the direction of the joined path where the two meet. */
    void ComputeJointRotation(boost::shared_ptr<PathData> data, JointPathData &joint, bool atStart);
    /* Sets each path's startDistance to the summed lengths of the paths before it in the list. */
    void UpdateStartDistances();
    /* Calls ComputeJointRotation for every joint of every path. */
    void UpdateJointRotations();
    /* Joins two paths where they meet: from, a path of this group, with its start (fromStart) or
     * its end, and to with its opposite end, or with the same end when reversed is set. Each of the
     * two gets a joint for the other. to is then added to this group; when it has joints in another
     * group already, that group's paths and length are added and the group is deleted. As in the
     * original the box grows by that of to alone, also in the second case. */
    void JoinPaths(boost::shared_ptr<PathData> from, boost::shared_ptr<PathData> to, bool fromStart,
                   bool reversed);
    /* Calls JoinPaths for every end of the group's other paths that is at most 1 unit from one of
     * path's ends. Returns whether path has a joint then. */
    bool TryJoinPath(boost::shared_ptr<PathData> path);
};
CHECK_SIZEOF(PathGroup, 0x54);

/* SonicteamUSA::System::JointPathData (class name from RTTI in PlayerPath.cpp): the place where
 * another path joins one end of a path. A path has a list of them for each end, and the branch
 * callback chooses one from such a list. The names of the members and functions are inferred. */
struct JointPathData {
    /* 0x00 */ Angle3 rotation;                /* the turn onto the joined path */
    /* 0x0C */ boost::weak_ptr<PathData> data; /* the joined path */
    /* 0x14 */ bool atStart;                   /* it joins with its start, not with its end */
    /* 0x15 */ bool reversed; /* two starts or two ends meet: the direction of travel turns round */

    JointPathData() : atStart(false), reversed(false) {}

    /* The flags of the joined path, 0 when it does not exist any more. */
    u32 GetFlags() const;

    /* Puts path on the end of the joined path that is at the joint and sets outDir to the direction
     * that leads away from there: forward from its start, backward from its end. path becomes a new
     * PathCtrl, without a branch callback. When the joint is at the joined path's end and that path
     * does not exist any more, nothing changes. A member function in the North American Xbox
     * release (0x45F50). */
    void AttachPath(PathCtrl *path, PathDirection *outDir);
};
CHECK_SIZEOF(JointPathData, 0x18);
CHECK_OFFSETOF(JointPathData, data, 0xC);
CHECK_OFFSETOF(JointPathData, atStart, 0x14);

/* A point of a path in the path files (name inferred). */
struct PathPoint {
    /* The bits of lowerFlags, one for x, y and z: the next point has the lower coordinate, so that
     * the range tests of FindNearestPoint and FindNearestPath take their lower bound from it and
     * not from this point. Where both coordinates are equal the choice makes no difference, and the
     * game's files set some of these bits as well; LoadTransformedPath, which computes the flags
     * again, leaves them clear. The original has named constants for the bits: LoadTransformedPath
     * loads the three values from .sdata2 (0x805F18F4-0x805F1900 in the USA release), as this
     * compiler does for a static const integer on the right of |=, while the value of an enumerator
     * or a literal becomes part of the instruction. The names are inferred, and so is the class:
     * constants of the file give the same code. */
    static const u32 kLowerX = 1;
    static const u32 kLowerY = 2;
    static const u32 kLowerZ = 4;

    /* 0x00 */ RwV3d position;
    /* 0x0C */ Angle3 rotation;
    /* 0x18 */ float segmentLength; /* from this point to the next */
    /* 0x1C */ u32 lowerFlags;      /* the kLower bits */
};
CHECK_SIZEOF(PathPoint, 0x20);

/* A path in the path files (names inferred): a .PTB file has one, a stage's PATH.PTP a list of
 * pointers to them. */
struct PathPointList {
    /* 0x00 */ s32 count;
    /* 0x04 */ float length;
    /* 0x08 */ PathPoint *points;
    /* 0x0C */ u32 flags; /* PathFlag bits */
    /* 0x10 */ RwV3d boxHigh;
    /* 0x1C */ u32 id;
    /* 0x20 */ RwV3d boxLow;
    /* 0x2C */ const char *name;
};
CHECK_SIZEOF(PathPointList, 0x30);

/* The joints at one end of a path (names inferred). In USA (GUPE8P), Japan (GUPJ8P) and PAL
 * (GUPP8P) its destructor (0x80019910) stands one layer above the three destructors of the list,
 * and AddJoint and SelectJoint are members, so it is a class of the game that derives from
 * std::list. */
class JointPathList : public std::list<JointPathData> {
  public:
    /* In the North American Xbox release it is a member function, which takes the weak pointer by
     * value (0x46580, ret 0x10). */
    void AddJoint(boost::weak_ptr<PathData> data, bool atStart, bool reversed) {
        JointPathData joint;
        joint.data = data;
        joint.atStart = atStart;
        joint.reversed = reversed;
        push_back(joint);
    }
    /* Looks among the joints with this value of reversed. Returns the first whose path has a flag
     * of mask; without one, the last whose path has PATH_FLAG_PRIORITY, else the first of them.
     * Null when there is none. In the North American Xbox release it is a member function (0x47280,
     * ret 8). */
    JointPathData *SelectJoint(u32 mask, bool reversed);
};
CHECK_SIZEOF(JointPathList, 0xC);

/* SonicteamUSA::System::PathData (class name from the RTTI strings of its shared pointer's counter,
 * USA (GUPE8P) 0x804AA72C): a path of the stage. The names of the members and functions are
 * inferred. */
struct PathData {
    /* 0x00 */ u32 flags;           /* PathFlag bits */
    /* 0x04 */ u32 id;              /* what gadgets call "path id" or "PATH_NO" */
    /* 0x08 */ float startDistance; /* the summed lengths of the paths before it in its group */
    /* 0x0C */ Vector3 boxHigh;     /* corners of the box around its points */
    /* 0x18 */ Vector3 boxLow;
    /* 0x24 */ const PathPointList *pointList;
    /* 0x28 */ std::vector<float> pointDistances; /* each point's distance from the first one */
    /* 0x34 */ JointPathList startJoints;
    /* 0x40 */ JointPathList endJoints;
    /* 0x4C */ PathGroup *group;
    /* 0x50 */ bool ownsPoints;   /* the destructor frees pointList */
    /* 0x51 */ bool noStartJoint; /* TryJoinPath joins nothing to its start; never set */
    /* 0x52 */ bool noEndJoint;   /* TryJoinPath joins nothing to its end; never set */

    /* Takes the flags, the id and the box from points (USA 0x8001995C). With owned the destructor
     * frees points with FreeMemory. startDistance is only set by PathGroup::UpdateStartDistances,
     * which the path manager calls for groups without a branch. */
    PathData(const PathPointList *points, bool owned);
    ~PathData();
    /* Path data come from AllocateMemory (USA 0x80019394); the deleting destructor (USA 0x8001977C)
     * frees them with FreeMemory. */
    static void *operator new(size_t size);
    static void operator delete(void *memory) {
        FreeMemory(memory);
    }

    /* The PS2 release (SLUS-21261) keeps a copy of it (0x2A4750), which its versions of
     * JointPathData::AttachPath and ComputeJointRotation call. */
    int GetPointCount() const {
        return pointList->count;
    }
    /* The point with this index, null when it is out of range. */
    PathPoint *GetPoint(int index);
    /* The segment index counted from the start of the travel direction: index, or the index from
     * the last segment when reversed.
     *
     * This function and the two for the points are inline in the original too: their copies (USA
     * (GUPE8P) 0x80017094, 0x800176B4 and 0x800176D8) stand in PathCtrl.cpp, behind the
     * functions that call them. The other members are in PathData.cpp. */
    int GetSegmentIndex(int index, bool reversed) {
        if (reversed) {
            return GetPointCount() - 2 - index;
        }
        return index;
    }
    /* Fills pointDistances. */
    void BuildCumulativeDistances();
    /* Point index in travel order and back: count - 1 - index when reversed. The two bodies are
     * identical; which one converts which way is inferred from their use in StepForwardSegment. */
    int ToTravelPointIndex(int index, bool reversed) {
        if (reversed) {
            return GetPointCount() - 1 - index;
        }
        return index;
    }
    int FromTravelPointIndex(int index, bool reversed) {
        if (reversed) {
            return GetPointCount() - 1 - index;
        }
        return index;
    }
};
CHECK_SIZEOF(PathData, 0x54);

/* SonicteamUSA::System::BranchCallBackParam (class name from RTTI in PlayerPath.cpp): what a branch
 * callback gets when several paths join the end that a PathCtrl passes. It returns the joint to go
 * on with. */
struct BranchCallBackParam {
    /* 0x0 */ JointPathList *joints;
    /* 0x4 */ int arg; /* PathCtrl::m_branchCallbackArg */
};
CHECK_SIZEOF(BranchCallBackParam, 0x8);

/* SonicteamUSA::System::PathCtrl (class name from the RTTI strings of its shared pointer's counter
 * in the Coaster unit's .rodata, whose deleter calls the destructor at 0x80018770): a place on a
 * path and the direction of travel there. The names of the members and functions are inferred. */
class PathCtrl {
  public:
    typedef boost::function1<JointPathData *, BranchCallBackParam &> BranchCallback;

    PathCtrl()
        : m_pointIndex(0), m_fraction(0.0f), m_jointOwner(0), m_branchCallbackArg(0),
          m_reversed(false) {}
    ~PathCtrl();

    void SetBranchCallback(const BranchCallback &cb) {
        m_branchCallback = cb;
    }

    /* The group of the path, null without a path. */
    PathGroup *GetGroup() const;
    /* Whether it stands on the last point of the path in the direction of travel, and the group (if
     * there is one) ends with this path. m_fraction 1 on the last segment, index count - 2, counts
     * as well. With m_reversed set the original tests for index 1 there, which is not the last
     * segment. */
    bool IsAtEnd();
    /* Whether it stands on the first point of the path in the direction of travel, and the group
     * (if there is one) begins with this path. */
    bool IsAtStart();
    boost::shared_ptr<PathData> LockData() const {
        return m_data.lock();
    }
    /* Goes to the last point that the end path of the group has. As in the original it stays on its
     * own path, although the index is one of the end path. Does nothing without a group. */
    void MoveToEnd();
    /* Goes to the first point, also on its own path. Does nothing without a group. */
    void MoveToStart();
    /* The length of the group, without one that of the path, and 0 without a path. */
    float GetLength();
    /* The place between the current point and the next one; the zero vector without a path. */
    Vector3 GetPosition();
    /* The rotation at the point where it stands; between two points that of the first one, or with
     * blend the one in between. Travelling backwards turns the y angle by pi, wrapped back into
     * range. unused is not read; AdvanceAlongPath passes its direction. */
    Angle3 GetRotation(bool blend, PathDirection unused);
    /* Goes to the point of the group that is nearest to pos (PathGroup::FindNearestPoint). Returns
     * false when there is none within radius and when there is no group. */
    bool MoveToNearestPoint(const Vector3 *pos, const Vector3 *dir, PathDirection *outDir,
                            float radius);
    /* The path, null when it does not exist any more. The pointer stays valid only while its group
     * keeps the path. */
    PathData *GetData() const {
        return m_data.expired() ? 0 : m_data.lock().get();
    }
    /* The index of the current segment, counted in the direction of travel. When it travels
     * backwards and stands on the path's last point, it first moves to the end of the segment that
     * leads there, which is segment 0. The count is read once through GetPointCount() and once
     * directly, as in the PS2 release, whose joint walk expands this function (0x2A4420: the call
     * at 0x2A4630, the direct read at 0x2A44AC). */
    u32 GetTravelSegmentIndex() {
        PathData *data = GetData();
        if (!data) {
            return 0;
        }
        if (m_reversed && m_pointIndex == data->GetPointCount() - 1) {
            m_pointIndex = m_pointIndex - 1;
            m_fraction = 1.0f;
        }
        if (m_reversed) {
            return data->pointList->count - 1 - m_pointIndex - 1;
        }
        return m_pointIndex;
    }
    /* The length of the current segment in the direction of travel; at the last point that of the
     * joined path's first segment, or 0 when there is none. */
    float GetSegmentLength();
    /* The path of GetNextPath, null when that pointer is empty. The path must still exist: the
     * shared pointer made from the weak one would take up the deleted data again, because the
     * game's boost::throw_exception returns. */
    PathData *GetNextPathData();
    /* Returns the path that follows the end of this one and sets reversed to that of the joint.
     * When this PathCtrl has changed its path, the joints at both ends are taken anew: a single
     * joint is known, several stay open. An open joint at the end, or one whose path is gone, is
     * chosen by the branch callback when there is one (null leaves it as it is); else it is the
     * first whose path has PATH_FLAG_PRIORITY, else the first of the list. As in the original the
     * choice by the flag copies only the path, so reversed then still belongs to the joint before.
     *
     * The path must exist and have a joint at its end, which the callers test. Without a callback
     * the paths of the joints there must exist, too. */
    boost::weak_ptr<PathData> GetEndJointPath(bool *reversed);
    /* The same for the path before the start of this one, which must have a joint there. */
    boost::weak_ptr<PathData> GetStartJointPath(bool *reversed);
    /* The paths that come before and after this one in the direction of travel. */
    boost::weak_ptr<PathData> GetPrevPath(bool *reversed);
    boost::weak_ptr<PathData> GetNextPath(bool *reversed);
    /* Goes back to the end of the previous segment, from the first one onto the previous path.
     * Returns true when there is none; it then goes to the first point. With m_reversed set the
     * original makes m_fraction 1 there too, which is beyond the last point of the list. */
    bool StepBackSegment();
    /* Goes on to the start of the next segment, from the last one onto the next path. Returns true
     * when there is none; it then goes to the last point. With m_reversed set the original makes
     * m_fraction 1 there too, which is the point before the last one. */
    bool StepForwardSegment();
    /* Walks distance along the path (against the direction of travel when it is negative, and the
     * other way round with PATH_DIRECTION_BACKWARD) and returns the joints of the first end that
     * has several; out, when not null, receives the place. A single joint leads the walk on to its
     * path. Null when there is no such end within distance, and when the walk stops before at an
     * end without a joint or at a joint whose path is gone. */
    JointPathList *FindJointsAhead(float distance, PathDirection direction, Vector3 *out);
    /* Returns a new list, which the caller deletes: the joints of FindJointsAhead, followed by the
     * joints of the first joined path that lead back to this one. Null without a path or joints.
     * When the first joined path is gone, the result is null too, and as in the original the new
     * list is lost. */
    JointPathList *CollectBranchJoints(float distance, PathDirection direction, Vector3 *out);
    /* Goes to a segment, counted in the direction of travel. Past the last one it changes to the
     * next path unless stayOnPath is set. As in the original only backward travel (m_reversed) does
     * so, and it looks for a joint at the end of the path although the next path then comes from
     * the joints at the start. */
    void SetTravelSegmentIndex(u32 index, bool stayOnPath) {
        PathData *data = GetData();
        if (!data) {
            return;
        }
        if (m_reversed && index == data->GetPointCount() - 1) {
            if (data->endJoints.size() > 0 && !stayOnPath) {
                bool reversed;
                m_data = GetNextPath(&reversed);
                m_reversed ^= reversed;
                SetTravelSegmentIndex(0, false);
                return;
            }
            m_fraction = 0.0f;
            index = index - 1;
        }
        m_pointIndex = m_reversed ? (data->GetPointCount() - 2 - index) : index;
    }

    u32 GetFlags() const {
        return m_data.expired() ? 0 : m_data.lock()->flags;
    }

    /* Whether the path still exists. The one copy is in PlayerPath.cpp (USA (GUPE8P)
     * 0x800ABDCC); in the PS2 release (SLUS-21261) the callers negate expired() themselves, for
     * example the path follower's IsAttached (0x419020). */
    bool IsValid() const {
        return !m_data.expired();
    }

    /* 0x00 */ boost::weak_ptr<PathData> m_data;
    /* 0x08 */ u32 m_pointIndex;
    /* 0x0C */ float m_fraction;       /* 0 at the point m_pointIndex, 1 at the next one */
    /* 0x10 */ PathData *m_jointOwner; /* the path that the next two joints belong to */
    /* 0x14 */ JointPathData m_startJoint;
    /* 0x2C */ JointPathData m_endJoint;
    /* 0x44 */ CallbackHolder<JointPathData *, BranchCallBackParam &> m_branchCallback;
    /* 0x50 */ int m_branchCallbackArg; /* always 0 */
    /* 0x54 */ bool m_reversed;         /* travels from the last point towards the first */
};
CHECK_SIZEOF(PathCtrl, 0x58);

} // namespace System
} // namespace SonicteamUSA

/* What a path filter gets: the path's flags and the last argument of FindNearestPath or
 * LoadTransformedPaths (names inferred). Every caller passes 0 for arg. */
struct PathFilterRecord {
    /* 0x0 */ u32 flags; /* PathFlag bits */
    /* 0x4 */ int arg;
};
CHECK_SIZEOF(PathFilterRecord, 0x8);

/* The paths of the stage in their groups, and the functions that create, find and follow them (the
 * names are inferred; the addresses are USA (GUPE8P) ones). The list is a member and not a base:
 * the destructor (0x8001B520) calls the list's with -1. That the class derives from Singleton, as
 * Effect::PJS::EffectManagerPJS does, is inferred from the data. The first static instance pointer
 * (0x805EE008) belongs to PathCtrl.cpp, which only includes this header; the accessor
 * (0x8001B494), the creating function (0x8001B4C8) and the object (0x80570B90) belong to the file
 * after it. */
class PathManager
    : public Sonicteam::System::Singleton<PathManager,
                                          Sonicteam::System::CreateStatic<PathManager> > {
  public:
    typedef std::list<SonicteamUSA::System::PathGroup *> GroupList;

    /* Puts path on the path with the number id and returns whether there is one. Its place on the
     * path stays as it is. id is unsigned: the function compares it with cmplw, and FootingMovable
     * converts its float "path id" for it with __cvt_fp2unsigned. */
    bool SelectPathByNumber(SonicteamUSA::System::PathCtrl *path, u32 id);
    /* Moves path by distance in its direction of travel, or against it with
     * PATH_DIRECTION_BACKWARD; a negative distance turns that round. The new place is stored in
     * position and, when it is not null, in rotation, which is blended between the points when
     * blend is set. Returns true when the path ended before the distance was used up (reaching an
     * end exactly returns false), and when path has no path: position and rotation then become
     * zero, and neither may be null. */
    bool AdvanceAlongPath(SonicteamUSA::System::PathCtrl *path, float distance,
                          PathDirection direction, Vector3 *position, Angle3 *rotation, bool blend);
    /* Puts path on the point of all paths that is nearest to pos and returns whether there is one
     * within radius (at any distance when radius is 0). A path counts only when filter is null or
     * returns true for its flags and arg. outDir is set as by PathGroup::FindNearestPoint, and path
     * then travels from the first point towards the last (m_reversed is cleared). */
    bool FindNearestPath(SonicteamUSA::System::PathCtrl *path, const Vector3 *pos, float radius,
                         const Vector3 *dir, PathDirection *outDir,
                         bool (*filter)(const PathFilterRecord *record), int arg);
    /* Creates a path from points; the path's destructor frees them when ownsPoints is set. A path
     * with PATH_FLAG_JOINT is joined to the groups whose paths it meets. When it meets none it gets
     * a group of its own, and with PATH_FLAG_CIRCLE joints to itself. path, when not null, is put
     * on the start of the group's first path. Returns the group. */
    SonicteamUSA::System::PathGroup *RegisterPath(SonicteamUSA::System::PathPointList *points,
                                                  SonicteamUSA::System::PathCtrl *path,
                                                  bool ownsPoints);
    /* Calls LoadTransformedPath for each path of the null-terminated list resources that filter
     * accepts (all when filter is null), then updates the start distances of the groups without a
     * branch and the joint rotations of all groups. */
    void LoadTransformedPaths(const SonicteamUSA::System::PathPointList *const *resources,
                              const Vector3 *position, Angle3 rotation, RotateOrder rotateOrder,
                              SonicteamUSA::System::PathCtrl *path, const Plane &mirror,
                              bool (*filter)(const PathFilterRecord *record), int arg);
    /* Creates a path from a copy of resource whose points are mirrored in the plane mirror (unless
     * its normal is zero: g_zeroPlane) and then moved to position and rotation. path, when not
     * null, is put on its start (RegisterPath). */
    void LoadTransformedPath(const SonicteamUSA::System::PathPointList *resource,
                             const Vector3 *position, Angle3 rotation, RotateOrder rotateOrder,
                             SonicteamUSA::System::PathCtrl *path, const Plane &mirror);
    /* Creates the paths of the null-terminated list resources where they are, then updates the
     * groups as LoadTransformedPaths does. */
    void LoadPaths(SonicteamUSA::System::PathPointList **resources);
    /* Deletes the whole group of path, or the path alone when it has no group. */
    void RemovePath(SonicteamUSA::System::PathCtrl *path);
    /* Deletes all groups. */
    void Clear();

    /* 0x0 */ GroupList m_groups; /* a group takes itself out when it is deleted */
    /* 0xC */ u32 field_0xC;      /* only Clear writes it, and nothing reads it (type unknown) */
};
CHECK_SIZEOF(PathManager, 0x10);

/* A plane with a zero point and a zero normal (PathData.cpp; name inferred), for callers of
 * LoadTransformedPath whose path is not mirrored. */
extern Plane g_zeroPlane;

#endif
