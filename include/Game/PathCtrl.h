#ifndef GAME_PATHCTRL_H
#define GAME_PATHCTRL_H

/* <list> comes before boost/function.hpp: GC/2.7 emits the members of class templates in the order
 * in which the templates are defined, and Game/PathCtrl.cpp has list's before function1's. */
#include <list>
#include <vector>
#include "Game/Plane.h"
#include "Game/Singleton.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/fn_8040_vector_types.h"
#include "rw/rwcore.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {

struct PathData;
class PathCtrl;
struct JointPathData;

/* The record PathData::field_0x4C points to (placeholder; only the two path links
 * are known: PathCtrl::fn_80018030 compares the one at 0x1C with the current path at its start,
 * PathCtrl::fn_80017E2C the one at 0x24 at its end). */
struct UnkPathLink_80017E2C {
    /* 0x00 */ float field_0x0; /* a length, returned by PathCtrl::fn_800183D8 */
    /* 0x04 */ Vector3 boxHigh; /* corners of the box around the linked paths */
    /* 0x10 */ Vector3 boxLow;
    /* 0x1C */ boost::weak_ptr<PathData> field_0x1C;
    /* 0x24 */ boost::weak_ptr<PathData> field_0x24;
    /* 0x2C */ std::list<boost::shared_ptr<PathData> > paths; /* searched by fn_8001A0EC */
    /* 0x38 */ u8 field_0x38;   /* set by fn_8001A830 when a path that already had joints at
                                 the joined end gets another */
    /* 0x39 */ char name[0x14]; /* the first path's name, cut to 19 characters (the
                                   constructor) */
    /* 0x4D */ u8 field_0x4D[0x54 - 0x4D]; /* unknown: fn_8001D514 allocates 0x54 bytes */

    /* Starts a record with path as its only path, its first and last (behaviour from its body,
     * USA 0x8001B748). */
    UnkPathLink_80017E2C(boost::shared_ptr<PathData> path);

    /* Takes the record out of the list of all link records (behaviour from its body). */
    ~UnkPathLink_80017E2C();
    /* Link records live in the game's allocator (kind 2, USA 0x80019AD8); fn_8001A830's
     * delete frees them with fn_80049B34. */
    static void *operator new(size_t size);
    static void operator delete(void *memory) {
        fn_80049B34(memory);
    }

    /* Puts path on the point of paths nearest to pos, within radius (any distance when radius is
     * 0), and returns whether one was found. With a non-zero dir and outDir not null, outDir
     * receives 0 when dir points along the chosen segment and 1 otherwise. The boxes are tested
     * against path's link record, which PathCtrl::fn_80018150 passes as this (behaviour from its
     * body; placeholder name). */
    bool fn_8001A0EC(PathCtrl *path, const Vector3 *pos, const Vector3 *dir, int *outDir,
                     float radius);
    /* Sets joint's rotation to the turn from data's direction at its start (atStart) or end to
     * the joined path's direction at the end the joint meets (behaviour from its body;
     * placeholder name). fn_80019E2C calls it for every start (PathData::field_0x34)
     * and end (field_0x40) joint. */
    void fn_80019AFC(boost::shared_ptr<PathData> data, JointPathData &joint, bool atStart);
    /* Sets each path's startDistance to the summed lengths of the paths before it in paths
     * (behaviour from its body; placeholder name). */
    void fn_8001A058();
    /* Passes every joint of every path in paths to fn_80019AFC (behaviour from its body;
     * placeholder name). */
    void fn_80019E2C();
    /* Joins the end of from (its start when fromStart) to the end of to (its start when
     * toStart): adds a joint record to each, then takes to into this link record. When to
     * already belonged to another link record, that record's paths are merged into this one
     * and it is deleted; otherwise to is appended and its length and box are added (behaviour
     * from its body; placeholder name). fn_8001AF0C calls it for each pair of ends that meet. */
    void fn_8001A830(boost::shared_ptr<PathData> from, boost::shared_ptr<PathData> to,
                     bool fromStart, bool toStart);
    /* Calls fn_8001A830 for every end of another path in paths that lies within 1 unit of one of
     * path's ends, and returns whether path then has joints at either end (behaviour from its
     * body; placeholder name). */
    bool fn_8001AF0C(boost::shared_ptr<PathData> path);
};
CHECK_SIZEOF(UnkPathLink_80017E2C, 0x54);

/* SonicteamUSA::System::JointPathData (class name from RTTI in PlayerPath.cpp): element of the
 * branch list passed to the branch callback. Layout from the code in USA (GUPE8P), Japan (GUPJ8P)
 * and PAL (GUPP8P), whose addresses agree: the constructor at 0x800192D0 clears the three floats,
 * constructs the weak pointer at 0xC and clears the bytes at 0x14 and 0x15; the assignment at
 * 0x800179BC copies the floats, assigns the weak pointer and copies the two bytes. fn_80018F1C
 * assigns the weak pointer to a temporary PathCtrl's m_data (0x80018F48), and the flags query at
 * 0x80019320 locks it and reads the first word, as PathCtrl::GetFlags does.
 * UnkJointPathList_80019910::fn_8001AE40 stores its two flags in the two bytes; fn_80018F1C reads
 * the first to choose the endpoint and direction, and fn_8001C5D8 compares the second with its
 * flag. Their meanings are not established, so they stay u8. The element destructor (0x800187E8)
 * releases the weak pointer through its destructor at 0x80017404. */
struct JointPathData {
    /* 0x00 */ UnkRotation3 rot;
    /* 0x0C */ boost::weak_ptr<PathData> m_data;
    /* 0x14 */ u8 field_0x14;
    /* 0x15 */ u8 field_0x15;

    JointPathData() : field_0x14(0), field_0x15(0) {}

    /* The flags word of the joint's path, 0 when it has expired (placeholder name). */
    u32 fn_80019320() const;
};

CHECK_SIZEOF(JointPathData, 0x18);
CHECK_OFFSETOF(JointPathData, m_data, 0xC);
CHECK_OFFSETOF(JointPathData, field_0x14, 0x14);

/* One 0x20-byte path point (placeholder name). */
struct UnkPathPoint_8001974C {
    /* The bits of field_0x1C: the next point is lower on x, y or z. The original has named
     * constants for them: fn_8001DB08 loads the three values from .sdata2 (0x805F18F4-0x805F1900 in
     * the USA release), as this compiler does for a static const integer on the right of |=, while
     * the value of an enumerator or a literal becomes part of the instruction. The names are
     * inferred, and so is the class: constants of the file give the same code. */
    static const u32 kLowerX = 1;
    static const u32 kLowerY = 2;
    static const u32 kLowerZ = 4;

    /* 0x00 */ RwV3d position;        /* converted with fn_800169F8 (inferred) */
    /* 0x0C */ UnkRotation3 rotation; /* angles, copied member by member in PathCtrl::fn_80018434 */
    /* 0x18 */ float segmentLength;   /* from this point to the next (inferred from fn_80016FB8) */
    /* 0x1C */ u32 field_0x1C;        /* the kLower bits (set by fn_8001DB08) */
};
CHECK_SIZEOF(UnkPathPoint_8001974C, 0x20);

/* What the path data's pointer at 0x24 points to (placeholder name): PathCtrl::fn_80016AAC reads
 * its first word as a count of the points that PathCtrl::field_0x8 indexes. */
struct UnkPathPoints_80016AAC {
    /* 0x0 */ s32 count;
    /* 0x4 */ float length; /* added once per joint the joint search passes (inferred: the path's
                               length) */
    /* 0x8 */ UnkPathPoint_8001974C *points;
    /* 0xC */ u32 field_0xC;     /* copied to PathData::field_0x0 */
    /* 0x10 */ RwV3d field_0x10; /* converted into PathData::boxHigh */
    /* 0x1C */ u32 field_0x1C;   /* copied to PathData::field_0x4 */
    /* 0x20 */ RwV3d field_0x20; /* converted into PathData::boxLow */
    /* 0x2C */ const char *name; /* copied into UnkPathLink_80017E2C::name when not null */
};

/* Inferred list type, name unknown. In USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P),
 * fn_80016BB4 allocates 0xC bytes and calls 0x80016E50. The two lists at +0x34 and
 * +0x40 in fn_8001995C use that constructor too. Their destructor calls in
 * fn_8001977C and the delete in Player::PathImpl::fn_800ACB90 all reach 0x80019910.
 * It passes 0 for the base destruction at 0x80016E80, followed by 0x80016ECC and
 * 0x80016F18. This is one layer above the three destructors of the recovered list. The class is
 * the game's: fn_8001AE40 and fn_8001C5D8 are members of it. */
class UnkJointPathList_80019910 : public std::list<JointPathData> {
  public:
    /* Appends a joint record for path with the two flags (behaviour from its body; placeholder
     * name). In the North American Xbox release it is a member function, which takes the weak
     * pointer by value (0x46580, ret 0x10). */
    void fn_8001AE40(boost::weak_ptr<PathData> path, bool field_0x14, bool field_0x15) {
        JointPathData joint;
        joint.m_data = path;
        joint.field_0x14 = field_0x14;
        joint.field_0x15 = field_0x15;
        push_back(joint);
    }
    /* Returns the first joint on the side flag (field_0x15) whose path has a flag of mask; without
     * one, the last such joint whose path has flag 4, else the side's first joint; null when the
     * side has none (behaviour from its body; placeholder name). In the North American Xbox release
     * it is a member function (0x47280, ret 8). */
    JointPathData *fn_8001C5D8(u32 mask, bool flag);
};
CHECK_SIZEOF(UnkJointPathList_80019910, 0xC);

/* SonicteamUSA::System::PathData (class name from the RTTI strings of its shared pointer's counter,
 * USA (GUPE8P) 0x804AA72C): the path that PathCtrl::m_data points to. */
struct PathData {
    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ u32 field_0x4;       /* the path number fn_8001C7B4 looks up */
    /* 0x08 */ float startDistance; /* the summed lengths of the paths before it in its link
                                       record's list (fn_8001A058) */
    /* 0x0C */ Vector3 boxHigh;     /* corners of the box around the path's points (fn_8001A0EC) */
    /* 0x18 */ Vector3 boxLow;
    /* 0x24 */ const UnkPathPoints_80016AAC *field_0x24; /* the points PathCtrl::field_0x8
                                                            indexes */
    /* 0x28 */ std::vector<float> field_0x28;            /* each point's distance from the first
                                                            one (fn_80019684) */
    /* 0x34 */ UnkJointPathList_80019910 field_0x34;     /* the joints at the start (inferred) */
    /* 0x40 */ UnkJointPathList_80019910 field_0x40;     /* the joints at the end (inferred) */
    /* 0x4C */ UnkPathLink_80017E2C *field_0x4C;         /* returned by PathCtrl::fn_80017DBC */
    /* 0x50 */ u8 field_0x50;
    /* 0x51 */ u8 field_0x51; /* when set, fn_8001AF0C joins nothing at the path's start */
    /* 0x52 */ u8 field_0x52; /* when set, fn_8001AF0C joins nothing at the path's end */

    /* Takes its ids and box from points (behaviour from its body, USA 0x8001995C). When
     * ownsPoints is set, the destructor frees points with fn_80049B34. startDistance is left
     * for UnkPathLink_80017E2C::fn_8001A058 to set. */
    PathData(const UnkPathPoints_80016AAC *points, u8 ownsPoints);
    ~PathData();
    /* Path data live in the game's allocator (kind 2, USA 0x80019394); the deleting
     * destructor (USA 0x8001977C) frees them with fn_80049B34. */
    static void *operator new(size_t size);
    static void operator delete(void *memory) {
        fn_80049B34(memory);
    }

    /* The number of points (name inferred). The PS2 release (SLUS-21261) keeps a copy of it
     * (0x2A4750), which its versions of fn_80018F1C and fn_80019AFC call. */
    int GetPointCount() const {
        return field_0x24->count;
    }
    /* The point with this index, or null when it is out of range (behaviour from its body; the
     * name is a placeholder). */
    UnkPathPoint_8001974C *fn_8001974C(int index);
    /* The segment index counted from the start of the travel direction: index, or the index from
     * the last segment when reversed (behaviour from its body; the name is a placeholder). */
    int fn_80017094(int index, u8 reversed);
    /* Fills field_0x28 with each point's distance from the path start, summing the segment
     * lengths (behaviour from its body; placeholder name). */
    void fn_80019684();
    /* Point index in travel order and back: count - 1 - index when reversed. The two bodies are
     * identical; which one converts which way is inferred from their use in fn_800174C4. */
    int fn_800176B4(int index, u8 reversed);
    int fn_800176D8(int index, u8 reversed);
};
CHECK_SIZEOF(PathData, 0x54);

/* SonicteamUSA::System::BranchCallBackParam (class name from RTTI in PlayerPath.cpp). */
struct BranchCallBackParam {
    /* 0x0 */ UnkJointPathList_80019910 *joints;
    /* 0x4 */ int field_0x4; /* PathCtrl::field_0x50 (PathCtrl::fn_800176FC) */
};
CHECK_SIZEOF(BranchCallBackParam, 0x8);

/* A 12-byte holder of one boost::function1 (placeholder name; original type unknown). The wrapper
 * is evidenced by its separate implicit destructor (USA (GUPE8P) 0x80018838) and copy-assignment
 * (0x8001907C) alongside PathCtrl::SetBranchCallback's assignment from boost::function1
 * (0x800AC16C), all forwarding to boost::function1 (0x80018884 / 0x800190AC). */
struct UnkBranchCallback_80018838 {
    typedef boost::function1<JointPathData *, BranchCallBackParam &> FunctionType;

    UnkBranchCallback_80018838 &operator=(const FunctionType &f) {
        function = f;
        return *this;
    }
    /* fn_80017954 calls the function, or returns null when none is set; the other two tell whether
     * one is set (behaviour from their bodies; placeholder names, USA (GUPE8P) 0x80017954,
     * 0x80017988 and 0x800179A8). */
    JointPathData *fn_80017954(BranchCallBackParam &param) {
        if (function.empty()) {
            return 0;
        }
        return function(param);
    }
    bool fn_80017988() const {
        return fn_800179A8();
    }
    bool fn_800179A8() const {
        return !function.empty();
    }

    /* 0x0 */ FunctionType function;
};
CHECK_SIZEOF(UnkBranchCallback_80018838, 0xC);

/* SonicteamUSA::System::PathCtrl (class name from the RTTI strings of its shared pointer's counter
 * in the Coaster unit's .rodata, whose deleter calls the destructor at 0x80018770). Its
 * constructor initialises the words at 0x8 to 0x54, and ElecCircuitEntrance's callback reserves
 * 0x58 bytes for one on its stack. The mapped members are m_data at 0x00 and m_branchCallback at
 * 0x44. */
class PathCtrl {
  public:
    typedef UnkBranchCallback_80018838::FunctionType BranchCallback;

    PathCtrl() : field_0x8(0), field_0xC(0.0f), field_0x10(0), field_0x50(0), field_0x54(0) {}
    ~PathCtrl();

    void SetBranchCallback(const BranchCallback &cb) {
        m_branchCallback = cb;
    }

    /* The path data's word at 0x4C, or 0 when the data has expired (behaviour from its body; the
     * name is a placeholder). */
    UnkPathLink_80017E2C *fn_80017DBC() const;
    /* True when the position is exactly at the first or last point of this path in travel order
     * (field_0xC 0 or 1) and, when the path has a link record, its path is this one (behaviour
     * from its body; placeholder name). */
    bool fn_80017E2C();
    /* True when the position is exactly at the first point of this path in travel order and,
     * when the path has a link record, its start link is this path (behaviour from its body;
     * placeholder name). */
    bool fn_80018030();
    /* Locks the path data (placeholder name). */
    boost::shared_ptr<PathData> fn_800182D8() const {
        return m_data.lock();
    }
    /* When the path has a link record whose end link is alive, sets the segment index to the
     * last point index of that linked path and the position within it to 0 (behaviour from its
     * body; placeholder name). */
    void fn_800181BC();
    /* The same for the start link: sets the segment index and the position within it to 0
     * (behaviour from its body; placeholder name). */
    void fn_80018304();
    /* The length of the path: the link record's length when there is one, else the path data's
     * (0 without path data; behaviour from its body; placeholder name). */
    float fn_800183D8();
    /* The position at the current state: the current point, the next one, or a blend of the two
     * by the position within the segment; the zero vector without path data (behaviour from its
     * body; placeholder name). */
    Vector3 fn_80018634();
    /* The rotation angles at the current state, from the current point and the position within
     * the segment; between points they are blended only when blend is set. Travelling backwards
     * turns the y angle by pi, wrapped back into range (behaviour from its body; placeholder
     * name). unused is passed by fn_8001C91C (its reversed argument) and not read. */
    UnkRotation3 fn_80018434(u8 blend, int unused);
    /* Searches for a path near pos along dir within radius, writing the direction to outDir
     * when not null; false when the path has no link record (behaviour from fn_8001A0EC and the
     * callers; placeholder name). */
    bool fn_80018150(const Vector3 *pos, const Vector3 *dir, int *outDir, float radius);
    /* The path data, or null when it has expired. The pointer stays valid only while another
     * owner keeps the data (behaviour from its body; the name is a placeholder). */
    PathData *fn_80016B48() const {
        return m_data.expired() ? 0 : m_data.lock().get();
    }
    /* The current point index counted from the start of the travel direction: field_0x8 when
     * field_0x54 is clear, otherwise the index from the last point. Moving backwards from the
     * last point first steps field_0x8 back one point and resets field_0xC (behaviour from its
     * body; the name is a placeholder). The count is read once through GetPointCount() and once
     * directly, as in the PS2 release, whose joint walk expands this function (0x2A4420: the call
     * at 0x2A4630, the direct read at 0x2A44AC). */
    u32 fn_80016AAC() {
        PathData *data = fn_80016B48();
        if (data == 0) {
            return 0;
        }
        if (field_0x54 && field_0x8 == data->GetPointCount() - 1) {
            field_0x8 = field_0x8 - 1;
            field_0xC = 1.0f;
        }
        if (field_0x54) {
            return data->field_0x24->count - 1 - field_0x8 - 1;
        }
        return field_0x8;
    }
    /* The length of the current segment in the travel direction; at the last point, that of the
     * first segment of the joined path when there is one, else 0 (behaviour from its body; the
     * name is a placeholder). */
    float fn_80016FB8();
    /* The path data of fn_80017B48, or null when that pointer is empty. It must not have expired:
     * the shared pointer made from it would take up the deleted data again, because the game's
     * boost::throw_exception returns (behaviour from its body; placeholder name). */
    PathData *fn_80017A9C();
    /* Returns the path that follows the end of this one and stores in flag whether it is joined
     * reversed (field_0x15 of the chosen joint). When the path data has changed, the joint at each
     * end is taken again: it is known when the list has just one, and open otherwise. An open joint
     * at the end, or one whose path has expired, is chosen by the branch callback when one is set
     * (null leaves it as it is); else it is the first whose path has flag bit 2 set, else the first
     * of the list. As in the original, the choice by the flag bit copies only the path, so flag
     * then still belongs to the joint before.
     * The path data must be alive and have a joint at the end: that list is not tested for being
     * empty, its callers do that. Without a callback, the paths of the joints to choose from must
     * be alive (behaviour from its body; the name is a placeholder). */
    boost::weak_ptr<PathData> fn_800176FC(u8 *flag);
    /* The same for the path before the start of this one, with the two joint lists swapped: here
     * the path data must have a joint at the start (behaviour from its body; the name is a
     * placeholder). */
    boost::weak_ptr<PathData> fn_80017B88(u8 *flag);
    /* The path behind and ahead of the travel direction (fn_800176FC or fn_80017B88 by
     * field_0x54; behaviour from their bodies, the names are placeholders). */
    boost::weak_ptr<PathData> fn_80017D7C(u8 *flag);
    boost::weak_ptr<PathData> fn_80017B48(u8 *flag);
    /* Steps back one segment, crossing onto the previous path at the first one; returns true
     * when it stopped at the path start instead (behaviour from its body; placeholder name). */
    bool fn_800170B8();
    /* Steps forward one segment, crossing onto the next path at the last one; returns true when
     * it stopped at the path end instead (behaviour from its body; placeholder name). */
    bool fn_800174C4();
    /* Walks distance along the path from the current position (backwards when distance is negative,
     * and with direction 1 the other way) and returns the joint list at the path end it reaches, or
     * null when the end is not reached or a joint has no further path. A list with several joints
     * stops the walk; out, when not null, then receives that end point's position. A single joint
     * continues the walk on its path (behaviour from its body; the name is a placeholder). */
    UnkJointPathList_80019910 *fn_80016478(int direction, Vector3 *out, float distance);
    /* Runs the joint search (fn_80016478) and returns a new list, owned by the caller, of the
     * joints it found followed by the joints at the far end of the first one's path that lead back
     * to this path; null when there is no path data or no joint list. When the first joint's path
     * has expired, the new list is leaked and null is returned, as in the original (behaviour from
     * its body; the name is a placeholder). */
    UnkJointPathList_80019910 *fn_80016BB4(float distance, int direction, Vector3 *out);
    /* Moves to segment index in travel order, crossing onto the next path past the last segment
     * unless stayOnPath is set. As in the original, only backward travel (field_0x54) crosses, and
     * it tests for joints at the end of the path (field_0x40) although the next path then comes
     * from the list at the start (behaviour from its body; placeholder name). */
    void fn_8001725C(u32 index, bool stayOnPath) {
        PathData *data = fn_80016B48();
        if (data == 0) {
            return;
        }
        if (field_0x54 && index == data->GetPointCount() - 1) {
            if (data->field_0x40.size() > 0 && !stayOnPath) {
                u8 reversed;
                m_data = fn_80017B48(&reversed);
                field_0x54 = field_0x54 ^ reversed;
                fn_8001725C(0, false);
                return;
            }
            field_0xC = 0.0f;
            index = index - 1;
        }
        field_0x8 = field_0x54 ? (data->GetPointCount() - 2 - index) : index;
    }

    u32 GetFlags() const {
        return m_data.expired() ? 0 : m_data.lock()->field_0x0;
    }

    /* Whether the path data still exist (inline, name inferred). The one copy is in
     * Game/PlayerPath.cpp (USA (GUPE8P) 0x800ABDCC); in the PS2 release (SLUS-21261) the callers
     * negate expired() themselves, for example the path follower's IsAttached (0x419020). */
    bool IsValid() const {
        return !m_data.expired();
    }

    /* 0x00 */ boost::weak_ptr<PathData> m_data;
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ PathData *field_0x10; /* the data the two joints were taken from */
    /* 0x14 */ JointPathData field_0x14;
    /* 0x2C */ JointPathData field_0x2C;
    /* 0x44 */ UnkBranchCallback_80018838 m_branchCallback;
    /* 0x50 */ int field_0x50;
    /* 0x54 */ u8 field_0x54; /* travelling from the last point towards the first (inferred) */
};
CHECK_SIZEOF(PathCtrl, 0x58);

} // namespace System
} // namespace SonicteamUSA

/* The record that UnkPathManager_8001B494::fn_8001CDA0 passes to its filter (placeholder name): the
 * first word of a path candidate and fn_8001CDA0's last argument. */
struct UnkPathFilterRecord_8001CDA0 {
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ int field_0x4;
};
CHECK_SIZEOF(UnkPathFilterRecord_8001CDA0, 0x8);

/* The game's paths: the list of every path link record and the functions that create, find and
 * follow them (placeholder name; the addresses are USA (GUPE8P) ones). The class owns one list, a
 * member and not a base: its destructor (0x8001B520) calls the list's with -1. That it derives
 * from Singleton, as Effect::PJS::EffectManagerPJS does, is inferred from the data. The first
 * static instance pointer (0x805EE008) belongs to Game/PathCtrl.cpp, which only includes this
 * header; the accessor (0x8001B494), the creating function (0x8001B4C8) and the object
 * (0x80570B90) belong to the file after it. The functions are in Game/UnkPathManager_8001B494.cpp,
 * and their callers pass the instance as the first argument. */
class UnkPathManager_8001B494
    : public Sonicteam::System::Singleton<
          UnkPathManager_8001B494, Sonicteam::System::CreateStatic<UnkPathManager_8001B494> > {
  public:
    typedef std::list<SonicteamUSA::System::UnkPathLink_80017E2C *> LinkList;

    /* Sets up path for the path number pathNo and returns whether that path exists. pathNo is
     * unsigned: the function compares it with cmplw, and FootingMovable converts its float "path
     * id" for it with __cvt_fp2unsigned. */
    bool fn_8001C7B4(SonicteamUSA::System::PathCtrl *path, u32 pathNo);
    /* Moves position along the path by distance and returns whether the end was reached. The byte
     * type of flag is inferred: it is passed unchanged as arg1 of fn_80018434 (after the path),
     * which tests only its low byte (clrlwi.), and the callers pass 0, 1 or a loaded byte. */
    bool fn_8001C91C(SonicteamUSA::System::PathCtrl *path, int reversed, Vector3 *position,
                     float distance, UnkRotation3 *rotation, u8 flag);
    /* Puts path on the point nearest to pos of any path of any link record, within radius (any
     * distance when radius is 0, which also skips the box tests), and returns whether one was
     * found. When filter is not null, it is called for each path with a record of the path's first
     * word and arg7, and a path for which it returns false is skipped. With a non-zero dir and
     * outDir not null, outDir receives 0 when dir points along the chosen segment and 1 otherwise.
     * It is UnkPathLink_80017E2C::fn_8001A0EC over every link record, with the filter. */
    bool fn_8001CDA0(SonicteamUSA::System::PathCtrl *path, float radius, const Vector3 *pos,
                     const Vector3 *dir, int *outDir,
                     bool (*filter)(const UnkPathFilterRecord_8001CDA0 *record), int arg7);
    /* Makes path data for points (freed with them when ownsPoints is set) and adds it to every link
     * record it joins; when it joins none, starts a new link record for it, joined to itself at
     * both ends when bit 1 of its first word is set. Joining is tried only when bit 0 is set. When
     * path is not null, it is put on the start of the record's first path. Returns the record it
     * joined last or the new one (behaviour from its body; placeholder name). */
    SonicteamUSA::System::UnkPathLink_80017E2C *
    fn_8001D514(SonicteamUSA::System::UnkPathPoints_80016AAC *points,
                SonicteamUSA::System::PathCtrl *path, u8 ownsPoints);
    /* Sets up a path with fn_8001DB08 from each record of the null-terminated list resources that
     * filter accepts (all of them when filter is null; it gets the record's field_0xC and arg8),
     * then calls fn_8001A058 on every link record whose field_0x38 is clear and fn_80019E2C on
     * every link record (behaviour from its body). */
    void fn_8001D9C0(const SonicteamUSA::System::UnkPathPoints_80016AAC *const *resources,
                     const Vector3 *position, UnkRotation3 rotation, int rotationOrder,
                     SonicteamUSA::System::PathCtrl *path, const Plane &mirror,
                     bool (*filter)(const UnkPathFilterRecord_8001CDA0 *record), int arg8);
    /* Copies the point record resource (a path file's payload: the record followed by its points)
     * into a new record owned by its path data, moves the points to position and rotation (in the
     * axis order rotationOrder, as fn_8001E070 takes it), mirrors them in the plane when its normal
     * is not zero, recomputes the segment flags and the box, and creates the path with fn_8001D514,
     * putting path on its start (behaviour from its body). The GrindGadget passes lbl_80570B50. */
    void fn_8001DB08(const SonicteamUSA::System::UnkPathPoints_80016AAC *resource,
                     const Vector3 *position, UnkRotation3 rotation, int rotationOrder,
                     SonicteamUSA::System::PathCtrl *path, const Plane &mirror);
    /* Creates a path with fn_8001D514 for each point record of the null-terminated list pointsList,
     * then calls fn_8001A058 on every link record whose field_0x38 is clear and fn_80019E2C on
     * every link record (behaviour from its body). */
    void fn_8001E20C(SonicteamUSA::System::UnkPathPoints_80016AAC **pointsList);
    /* Deletes path's link record if present; otherwise evaluates both joint lists' sizes
     * (discarding the result) and unconditionally deletes path's PathData (behaviour from its
     * body). */
    void fn_8001E2DC(SonicteamUSA::System::PathCtrl *path);
    /* Deletes every link record, empties the list and clears field_0xC (behaviour from its
     * body). */
    void fn_8001E358();

    /* Each record removes itself when it is destroyed. */
    /* 0x0 */ LinkList m_links;
    /* 0xC */ u32 field_0xC; /* only fn_8001E358 writes it, and nothing reads it (type unknown) */
};
CHECK_SIZEOF(UnkPathManager_8001B494, 0x10);

extern "C" {
/* A plane with a zero point and a zero normal (Game/fn_80018F1C.cpp), for callers of fn_8001DB08
 * whose path is not mirrored. */
extern Plane lbl_80570B50;

/* Additional PathCtrl / branch helpers used by Game/PlayerPath.cpp. */
/* Puts path on the joint's path, at its first point when the joint's field_0x14 is set (outDir 0)
 * and at its last point otherwise (outDir 1); path is left unchanged when the joint's path has
 * expired (behaviour from its body; placeholder name). */
void fn_80018F1C(SonicteamUSA::System::JointPathData *joint, SonicteamUSA::System::PathCtrl *path,
                 int *outDir);
}

#endif
