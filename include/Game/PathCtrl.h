#ifndef GAME_PATHCTRL_H
#define GAME_PATHCTRL_H

#include "Game/fn_8040_vector_types.h"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include <list>
#include "layout_check.h"

/* Two vectors copied by the original constructor at 0x8001C4B8; type name unknown. */
class UnkBss_80570B50 {
  public:
    UnkBss_80570B50(const Fn8040Vector3 &first, const Fn8040Vector3 &second);

    /* 0x00 */ Fn8040Vector3 field_0x0;
    /* 0x0C */ Fn8040Vector3 field_0xC;
};
CHECK_SIZEOF(UnkBss_80570B50, 0x18);
/* Path-file payload consumed by fn_8001DB08; original type name and layout are unknown. */
struct UnkPathData_8001DB08;

namespace SonicteamUSA {
namespace System {

/* Path data record pointed to by PathCtrl::m_data (placeholder name; only field_0x0 flags word is
 * read in PlayerPath.cpp). */
struct UnkPathData_80016718 {
    /* 0x0 */ u32 field_0x0;
};

/* SonicteamUSA::System::JointPathData (class name from RTTI in PlayerPath.cpp): element of the
 * branch list passed to the branch callback. Layout from the code in USA (GUPE8P), Japan (GUPJ8P)
 * and PAL (GUPP8P), whose addresses agree: the constructor at 0x800192D0 clears the three floats,
 * constructs the weak pointer at 0xC and clears the bytes at 0x14 and 0x15; the assignment at
 * 0x800179BC copies the floats, assigns the weak pointer and copies the two bytes. fn_80018F1C
 * assigns the weak pointer to a temporary PathCtrl's m_data (0x80018F48), and the flags query at
 * 0x80019320 locks it and reads the first word, as PathCtrl::GetFlags does. The list insertion
 * helper at 0x8001AE40 stores the low bytes of its third and fourth arguments (r5, r6);
 * fn_80018F1C reads the first to choose the endpoint and direction, and fn_8001C5D8 compares the
 * second with its flag. Their meanings are not established, so they stay u8. The element
 * destructor (0x800187E8) releases the weak pointer through its destructor at 0x80017404. */
struct JointPathData {
    /* 0x00 */ UnkRotation3 rot;
    /* 0x0C */ boost::weak_ptr<UnkPathData_80016718> m_data;
    /* 0x14 */ u8 field_0x14;
    /* 0x15 */ u8 field_0x15;
};
CHECK_SIZEOF(JointPathData, 0x18);
CHECK_OFFSETOF(JointPathData, m_data, 0xC);
CHECK_OFFSETOF(JointPathData, field_0x14, 0x14);

/* Inferred list type, name unknown. In USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P),
 * fn_80016BB4 allocates 0xC bytes and calls 0x80016E50. The two lists at +0x34 and
 * +0x40 in fn_8001995C use that constructor too. Their destructor calls in
 * fn_8001977C and the delete in Player::PathImpl::fn_800ACB90 all reach 0x80019910.
 * It passes 0 for the base destruction at 0x80016E80, followed by 0x80016ECC and
 * 0x80016F18. This is one layer above the three destructors of the recovered list.
 * Whether the outer class belongs to the game or the library is unknown. */
class UnkJointPathList_80019910 : public std::list<JointPathData> {
  public:
    ~UnkJointPathList_80019910();
};
CHECK_SIZEOF(UnkJointPathList_80019910, 0xC);

/* SonicteamUSA::System::BranchCallBackParam (class name from RTTI in PlayerPath.cpp). */
struct BranchCallBackParam {
    /* 0x0 */ std::list<JointPathData> *joints;
};
CHECK_SIZEOF(BranchCallBackParam, 0x4);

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

    PathCtrl();
    ~PathCtrl();

    void SetBranchCallback(const BranchCallback &cb) {
        m_branchCallback = cb;
    }

    u32 GetFlags() const {
        return m_data.expired() ? 0 : m_data.lock()->field_0x0;
    }

    /* 0x00 */ boost::weak_ptr<UnkPathData_80016718> m_data;
    /* 0x08 */ u8 field_0x8[0x44 - 0x8];
    /* 0x44 */ UnkBranchCallback_80018838 m_branchCallback;
    /* 0x50 */ u8 field_0x50[0x58 - 0x50];
};
CHECK_SIZEOF(PathCtrl, 0x58);

} // namespace System
} // namespace SonicteamUSA

/* The collision manager that fn_8001B494 returns (placeholder name; the original class is
 * unknown). */
class UnkCollision_8001B494;

/* The record that fn_8001CDA0 passes to its filter (placeholder name): the first word of a path
 * candidate and fn_8001CDA0's last argument. */
struct UnkPathFilterRecord_8001CDA0 {
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ int field_0x4;
};
CHECK_SIZEOF(UnkPathFilterRecord_8001CDA0, 0x8);

extern "C" {
UnkCollision_8001B494 *fn_8001B494(void);
/* Called on the collision manager when StageManager releases a stage (behaviour not decoded). */
void fn_8001E358(UnkCollision_8001B494 *collision);
/* Passes each path of paths, a null-terminated array from the stage's PATH.PTP data, to the
 * collision manager (fn_8001D514), then walks its path list (behaviour partly decoded). */
void fn_8001E20C(UnkCollision_8001B494 *collision, void **paths);
/* Places the paths of paths for the collision manager at position and rotation within bounds,
 * skipping the candidates that filter rejects (behaviour partly decoded; the names and the types
 * of arg4, arg5 and arg8 are inferred from StageManager's call). */
void fn_8001D9C0(UnkCollision_8001B494 *collision, void **paths, const Fn8040Vector3 &position,
                 UnkRotation3 rotation, int arg4, int arg5, const UnkBss_80570B50 &bounds,
                 bool (*filter)(const UnkPathFilterRecord_8001CDA0 *record), int arg8);

/* Collision manager functions that set up or use a PathCtrl (behaviour inferred). */
/* Sets up path for the path number pathNo and returns whether that path exists. pathNo is
 * unsigned: the function compares it with cmplw, and FootingMovable converts its float "path id"
 * for it with __cvt_fp2unsigned. */
bool fn_8001C7B4(UnkCollision_8001B494 *collision, SonicteamUSA::System::PathCtrl *path,
                 u32 pathNo);
/* Moves position along the path by distance and returns whether the end was reached. The byte
 * type of flag is inferred: it is passed unchanged as arg1 of fn_80018434 (after the path), which
 * tests only its low byte (clrlwi.), and the callers pass 0, 1 or a loaded byte. */
bool fn_8001C91C(UnkCollision_8001B494 *collision, SonicteamUSA::System::PathCtrl *path,
                 int reversed, Fn8040Vector3 *position, float distance, UnkRotation3 *rotation,
                 u8 flag);
/* Sets up path from resource at position and rotation (behaviour inferred). Argument 4 is passed
 * to fn_8001E070 as its third argument, like CharInfo::field_0x30 (rotation order, inferred),
 * which is what the GrindGadget passes; argument 6 is read as two groups of three floats (at
 * 0x0-0x8 and 0xC-0x14) and also passed on (the GrindGadget passes lbl_80570B50). */
void fn_8001DB08(UnkCollision_8001B494 *collision, UnkPathData_8001DB08 *resource,
                 const Fn8040Vector3 *position, UnkRotation3 rotation, int arg4,
                 SonicteamUSA::System::PathCtrl *path, const UnkBss_80570B50 &arg6);
/* Releases path (behaviour inferred from its body: it passes objects derived from the path to
 * release functions). The collision argument is unused. */
void fn_8001E2DC(UnkCollision_8001B494 *collision, SonicteamUSA::System::PathCtrl *path);
/* Reads the three floats of position as a point. When arg2 * arg2 is not zero, a group of
 * candidates is searched only when position lies within the group's bounds widened by arg2; when it
 * is zero, the bounds tests are skipped. When filter is not null, it is called for each candidate
 * of a searched group with a record of the candidate's first word and arg7, and a candidate for
 * which it returns false is skipped. */
bool fn_8001CDA0(UnkCollision_8001B494 *collision, SonicteamUSA::System::PathCtrl *path, float arg2,
                 const Fn8040Vector3 *position, const Fn8040Vector3 *direction, int *result,
                 bool (*filter)(const UnkPathFilterRecord_8001CDA0 *record), int arg7);

/* True when the weak counter at 0x4 of path still counts a reference (behaviour inferred: it is
 * the negation of weak_ptr::expired at USA (GUPE8P) 0x80016980). */
bool fn_800ABDCC(SonicteamUSA::System::PathCtrl *path);

/* These callers establish the PathCtrl argument but do not use either procedure's result. */
void fn_800181BC(SonicteamUSA::System::PathCtrl *path);
void fn_80018304(SonicteamUSA::System::PathCtrl *path);
float fn_800183D8(SonicteamUSA::System::PathCtrl *path);
/* The position at the path's current state: blends the positions of the current point and the
 * next one by the current fraction (behaviour inferred). */
Fn8040Vector3 fn_80018634(SonicteamUSA::System::PathCtrl *path);
/* The rotation angles of the path at its current state, from the current point and fraction
 * (behaviour inferred). arg1 is the byte flag that fn_8001C91C passes on; the body tests only its
 * low byte (clrlwi.), and its meaning is not known. fn_8001C91C passes its reversed argument
 * (inverted for a negative distance) as arg2, which the body does not read. */
UnkRotation3 fn_80018434(SonicteamUSA::System::PathCtrl *path, u8 arg1, int arg2);

/* External two-vector record read by fn_8001DB08. */
extern UnkBss_80570B50 lbl_80570B50;

/* Additional PathCtrl / branch helpers used by Game/PlayerPath.cpp. */
bool fn_80017E2C(SonicteamUSA::System::PathCtrl *path);
bool fn_80018030(SonicteamUSA::System::PathCtrl *path);
/* Searches for a path near pos along dir within radius, writing direction to outDir when non-null
 * (behaviour inferred from fn_8001A0EC and callers). */
bool fn_80018150(SonicteamUSA::System::PathCtrl *path, const Fn8040Vector3 *pos,
                 const Fn8040Vector3 *dir, int *outDir, float radius);
void fn_80018FFC(SonicteamUSA::System::PathCtrl *dst, const SonicteamUSA::System::PathCtrl *src);
SonicteamUSA::System::UnkJointPathList_80019910 *fn_80016BB4(SonicteamUSA::System::PathCtrl *path,
                                                             float dist, int arg2, int arg3);
SonicteamUSA::System::JointPathData *
fn_8001C5D8(std::list<SonicteamUSA::System::JointPathData> *joints, u32 mask, bool flag);
void fn_80018F1C(SonicteamUSA::System::JointPathData *joint, SonicteamUSA::System::PathCtrl *path,
                 int *outDir);
}

#endif
