#ifndef GAME_UNKMANAGER_80009548_H
#define GAME_UNKMANAGER_80009548_H

#include "Game/CameraModeUser.h"
#include "Game/Singleton.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <list>
#include <vector>

template <class T> struct UnkPoint_80272EDC;

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraFactory;
class CameraManagerUnit;
class CameraTargetInfo;
class CameraShake;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

/* Camera manager (name unknown). The Singleton base is inferred from Instance (USA 0x80009548)
 * and the location of its cached pointer. CameraModeMtnViewer emits the pointer at 0x805EDF94
 * without calling Instance. CameraModeStop holds the first call and the guard at 0x805EDF98.
 * Instance constructs the manager at 0x8056EE14 and registers its destructor on first use. */
class UnkManager_80009548
    : public Sonicteam::System::Singleton<UnkManager_80009548,
                                          Sonicteam::System::CreateStatic<UnkManager_80009548> > {
  public:
    UnkManager_80009548();
    ~UnkManager_80009548();

    /* Each looks up the unit with the given index (fn_8000D0F0) and, when it has a camera mode,
     * calls the mode's function of the same name (names inferred). The camera motion functions
     * call SetPoints, SetRoll and SetViewAngle; the linker removed the other four. The E3 2005
     * prototype (G9SJ8P), where the functions have no index, still has SetStart at 0x8001CE60,
     * SetAngles at 0x8001CAC4 and SetViewAngles at 0x8001C858, among the others in the order given
     * here. SetEnd is inferred from the copies of the camera mode's functions, which each follow
     * the first function that calls them: those of SetEnd and SetStart stand behind SetPoints (USA
     * (GUPE8P) 0x8000DB50 and 0x8000DB78) and that of SetViewAngles in front of SetViewAngle
     * (0x8000D968), where the removed functions were. */
    void SetStart(const Vector3 &start, int index);
    void SetEnd(const Vector3 &end, int index);
    void SetPoints(const Vector3 &start, const Vector3 &end, int index);
    void SetRoll(float roll, int index);
    void SetAngles(const UnkRotation3 &angles, int index);
    void SetViewAngle(float angle, int index);
    void SetViewAngles(const Vector2 &angles, int index);

    /* The camera factory: fn_8000D1E0 stores the factory it is given here while the word is null,
     * and SonicteamUSA::System::Camera::CameraRequest's constructor and fn_8000EC44 create their
     * adjusters with it (USA (GUPE8P) 0x8000ED90, 0x8000ECAC). */
    /* 0x00 */ SonicteamUSA::System::Camera::CameraFactory *field_0x0;
    /* 0x04 */ std::vector<boost::shared_ptr<SonicteamUSA::System::Camera::CameraManagerUnit> >
        m_units;
};
CHECK_OFFSETOF(UnkManager_80009548, field_0x0, 0x0);
CHECK_OFFSETOF(UnkManager_80009548, m_units, 0x4);
CHECK_SIZEOF(UnkManager_80009548, 0x10);

namespace PJSCamera {
class PJSCameraFactory;
class PJSCameraTargetInfo;
} // namespace PJSCamera

/* The member at 0xF8 of the manager's entry, whose address fn_801CFA4C returns (placeholder name
 * after that function; the original class is unknown). PJSCamera::AdjustLinerLocal's UnkSlot1
 * subtracts its vector at 0x40 from the adjuster's start point. The size follows from the unit,
 * whose 0x144 bytes end with this member. */
struct UnkEntryPart_801CFA4C {
    /* Defined out of line in a later file that is not split yet (USA (GUPE8P) 0x80359164 and
     * 0x80359118); the destructor destroys the points record at 0x0. */
    UnkEntryPart_801CFA4C();
    ~UnkEntryPart_801CFA4C();

    /* The unit's points as of its last update (CameraManagerUnit::fn_80270618). */
    /* 0x00 */ UnkCameraModePoints_8000AA70 field_0x0;
    /* The start point's velocity at the last update (its change divided by dt; zero when dt is
     * near 0). */
    /* 0x34 */ Vector3 field_0x34;
    /* The first vector of the unit's target information at the last update. */
    /* 0x40 */ Vector3 field_0x40;
};
CHECK_OFFSETOF(UnkEntryPart_801CFA4C, field_0x34, 0x34);
CHECK_OFFSETOF(UnkEntryPart_801CFA4C, field_0x40, 0x40);
CHECK_SIZEOF(UnkEntryPart_801CFA4C, 0x4C);

/* The entry of the manager that fn_8000D0F0 looks up by index (placeholder name; the original class
 * is unknown). Only the points record at 0x8 (whose start and end points fn_80010244 and
 * fn_800101F8 return), the matrices at 0x3C and 0x6C, the pointer at 0xF4 and the member at 0xF8
 * are mapped here. The mapped members end at 0x144 (0xF8 + 0x4C), the size that fn_8000D1E0
 * allocates for each entry (USA (GUPE8P) 0x8000D208). */
namespace SonicteamUSA {
namespace System {
namespace Camera {

/* SonicteamUSA::System::Camera::CameraManagerUnit (class name from RTTI). Its constructor
 * (USA (GUPE8P) 0x8026FCFC) and destructor (USA (GUPE8P) 0x8026F94C) live in the unsplit camera
 * unit file. */
class CameraManagerUnit {
  public:
    CameraManagerUnit(int index);
    ~CameraManagerUnit();
    void fn_80270618(float dt);
    /* Returns the mode of the first (current) request; empty when there is no request
     * (behaviour from its body). The current request must be live. */
    boost::shared_ptr<CameraMode> fn_802709D8();
    /* Returns whether the unit has any request (behaviour from its body). */
    bool fn_80270920();
    /* Returns the first (current) request; empty when there is none (behaviour from its body). */
    boost::shared_ptr<CameraRequest> fn_80270950();
    /* Removes request from the unit's requests (behaviour inferred; called when the last shared
     * pointer to the request is released). */
    void fn_8026FEC8(CameraRequest *request);
    /* Adds request to the unit's requests (behaviour inferred from fn_8026F464). */
    void fn_802701A4(boost::shared_ptr<CameraRequest> request);
    /* Registers mode with the unit (behaviour from its body). */
    void fn_802704F4(boost::shared_ptr<CameraMode> mode);
    /* Called before a mode of the unit is deleted (behaviour inferred from the modes' deleter). */
    void fn_8027041C();

    /* Cleared to 0 by the constructor, set to 1 by fn_8000D270, and tested by fn_8000D170. */
    /* 0x00 */ u8 field_0x0;
    /* 0x01 */ u8 field_0x1[0x4 - 0x1];
    /* Index stored by the constructor (USA (GUPE8P) 0x8026FCFC). */
    /* 0x04 */ s32 field_0x4;
    /* The view that fn_80009370 returns and whose angles fn_80109B80 returns. */
    /* 0x08 */ UnkCameraModePoints_8000AA70 field_0x8;
    /* The matrix that fn_8000F654 transforms positions with before projecting them (fn_8000F808
     * returns its address). */
    /* 0x3C */ Matrix34 field_0x3C;
    /* 0x6C */ Matrix34 field_0x6C;
    /* fn_80093F74 returns its direction. */
    /* 0x9C */ UnkCameraModePoints_8000AA70 field_0x9C;
    /* Cleared by the constructor; while it is 0, fn_80270618 also copies the new points to
     * field_0x9C (compared unsigned). */
    /* 0xD0 */ u32 field_0xD0;
    /* The modes registered with the unit (fn_802704F4 appends a weak pointer to each). */
    /* 0xD4 */ std::list<boost::weak_ptr<CameraMode> > m_modes;
    /* The unit's requests, kept in order of fn_8000EC28 (fn_802701A4 inserts, the requests' deleter
     * removes through fn_8026FEC8). */
    /* 0xE0 */ std::list<boost::weak_ptr<CameraRequest> > m_requests;
    /* 0xEC */ boost::shared_ptr<CameraShake> m_shake;
    /* The target information that the manager's factory creates for the unit (constructor;
     * deleted by the destructor). Read by fn_801C0B98. With the PJS factory it is a
     * PJSCamera::PJSCameraTargetInfo: PJSCamera::CameraModeGeneral copies it into a
     * PJSCameraTargetInfo member with that class's assignment (USA (GUPE8P) 0x801C4198, called at
     * 0x801C4364). */
    /* 0xF4 */ CameraTargetInfo *field_0xF4;
    /* fn_801CFA4C returns its address. */
    /* 0xF8 */ UnkEntryPart_801CFA4C field_0xF8;
};
CHECK_OFFSETOF(CameraManagerUnit, field_0x8, 0x8);
CHECK_OFFSETOF(CameraManagerUnit, field_0x3C, 0x3C);
CHECK_OFFSETOF(CameraManagerUnit, field_0x6C, 0x6C);
CHECK_OFFSETOF(CameraManagerUnit, field_0x9C, 0x9C);
CHECK_OFFSETOF(CameraManagerUnit, m_modes, 0xD4);
CHECK_OFFSETOF(CameraManagerUnit, m_requests, 0xE0);
CHECK_OFFSETOF(CameraManagerUnit, m_shake, 0xEC);
CHECK_OFFSETOF(CameraManagerUnit, field_0xF4, 0xF4);
CHECK_OFFSETOF(CameraManagerUnit, field_0xF8, 0xF8);
CHECK_SIZEOF(CameraManagerUnit, 0x144);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

extern "C" {
/* Looks up the entry with the given index (fn_8000D0F0) and passes value and arg2 to fn_8000EDD0,
 * whose result it hands to the entry's member at 0xEC (behaviour inferred from its body). BkWorm
 * passes 0.5, 0 and 0; the position of the float among the integer parameters is inferred. */
void fn_8000D8EC(UnkManager_80009548 *manager, float value, int arg2, int index);
/* Replace the shake on the live entry at index with one created by CameraShake::fn_8000D728. */
void fn_8000D664(UnkManager_80009548 *manager, int index, float duration, float amplitude,
                 float frequency);
/* Looks up the entry with the given index (behaviour inferred from its callers: fn_80010244 and
 * fn_800101F8 return the addresses of the record's points, 0x8 and 0x14 bytes into the entry). */
boost::shared_ptr<SonicteamUSA::System::Camera::CameraManagerUnit>
fn_8000D0F0(UnkManager_80009548 *manager, int index);
/* Returns the address of the points record 0x8 bytes into the entry with the given index
 * (behaviour inferred from its body, which looks the entry up with fn_8000D0F0). The record type
 * is inferred from PJSCamera::CameraModeGeneral's fn_801C4344, which passes the result's points to
 * SetPoints and compares its roll and its up direction with those of its own record (USA (GUPE8P)
 * 0x801C43F0-0x801C4508).
 * Matching workaround: inline is inferred from the order in CameraModeStop. An out-of-line
 * definition puts Instance before this lookup instead of after its shared pointer helpers.
 * Revisit if the original manager interface is recovered. */
inline UnkCameraModePoints_8000AA70 *fn_80009370(UnkManager_80009548 *manager, int index) {
    /* The slot must be populated. The manager keeps the entry alive after the temporary
     * shared_ptr releases its reference. */
    SonicteamUSA::System::Camera::CameraManagerUnit *entry = fn_8000D0F0(manager, index).get();
    return &entry->field_0x8;
}
/* Returns position as projected for view, a points record such as the one that fn_80009370
 * returns (behaviour inferred: it builds a matrix from view and transforms position with it, then
 * divides x and y by z times the tangents of half of each view angle (the record's two floats at
 * 0x1C), x negated, and by the two floats that fn_80272DB0 gives for arg2). arg2 is a screen
 * index from 0 to 4, or -1 for a scale of 1. The divisions are not checked: z, the tangents and
 * the scale must be nonzero. EnemyBaseAI's slot 0x1C tests whether a result lies within -1 to 1
 * in x and y and not above 0 in z. */
Vector3 fn_8000F57C(const UnkCameraModePoints_8000AA70 *view, const Vector3 *position, int arg2);
/* Returns the angles of the view of the entry with the given index (behaviour inferred). The BDTrue
 * and HINTRING gadgets use them as rotation angles. */
UnkRotation3 fn_80109B80(UnkManager_80009548 *manager, int index);
/* Returns the address of the start point of the entry's points record, 0x8 bytes into the entry
 * with the given index (behaviour inferred from its body). BDHologram and RainEffect pass 0 for
 * index. */
Vector3 *fn_80010244(UnkManager_80009548 *manager, int index);
/* Returns the address of the end point of the entry's points record, 0x14 bytes into the entry
 * with the given index (behaviour inferred from its body). RainEffect passes 0 for index and subtracts the translation of the
 * entry's matrix at 0x6C from the vector. */
Vector3 *fn_800101F8(UnkManager_80009548 *manager, int index);
/* Returns the pointer at 0xF4 of the entry with the given index (behaviour from its body). It lies
 * among PJSCamera::CameraModeFixEye's functions. The UnkSlot1 of CameraModeFixEye2,
 * CameraModeFixLook and CameraModeFixLook2 (0x801C0D18, 0x801C116C, 0x801C1434), fn_801C4594
 * (0x801C4738, called from CameraModeGeneral's constructor), fn_801C97A8 (0x801C9854) and virtual
 * functions of PJSCamera::AdjustLinerLocal (0x801CF838) and PJSCamera::AdjustCosRot (0x80358CE8)
 * call it too. */
PJSCamera::PJSCameraTargetInfo *fn_801C0B98(UnkManager_80009548 *manager, int index);
/* Returns the address of the member at 0xF8 of the entry with the given index (behaviour from its
 * body). It lies among PJSCamera::AdjustLinerLocal's functions; the UnkSlot1 of that class and of
 * PJSCamera::AdjustCosRot (0x80358E24, call at 0x80358E44) call it. */
UnkEntryPart_801CFA4C *fn_801CFA4C(UnkManager_80009548 *manager, int index);
/* Passes the address of the member at 0xEC of the entry with the given index to fn_8000D578
 * (behaviour inferred from its body; purpose unknown). The Tornado gadget's towing task calls it
 * with 0 when it is destroyed, after fn_8000D664 with 0 when it was created. */
void fn_8000D534(UnkManager_80009548 *manager, int index);
/* Resets shake (behaviour from its body). */
void fn_8000D578(boost::shared_ptr<SonicteamUSA::System::Camera::CameraShake> *shake);
/* For each entry of the vector at 0x4 whose object has a non-zero first byte, passes the object and
 * dt to fn_80270618 (behaviour from its body; purpose unknown). Every visited entry must hold a live
 * object: the object pointer is read and its first byte tested without a null check, so an entry
 * left null by a failed allocation in fn_8000D1E0 is not skipped. PJSCamera::PJSCameraPostTask
 * calls it from its Update. */
void fn_8000D170(UnkManager_80009548 *manager, float dt);
/* When the word at 0x0 is null: stores factory there, adds two entries to the vector at 0x4
 * (through fn_8000D2B4, inferred to append), each a 0x144-byte object
 * constructed by fn_8026FCFC with index 0 or 1 when its allocation succeeds (null otherwise), and
 * passes 0 to fn_8000D270. Otherwise does nothing (behaviour from its body). The factory parameter
 * type comes from the task group's constructor, its only caller here. */
void fn_8000D1E0(UnkManager_80009548 *manager, PJSCamera::PJSCameraFactory *factory);
/* Returns where position appears on the screen from the entry with the given index (behaviour
 * inferred from its body): it transforms position by the matrix at 0x3C of the entry
 * (fn_8000F808), divides the result's x and y by its z times the tangents of half the two angles of
 * the record that fn_8000F7BC returns (x by the negated product) and by the two floats that
 * fn_80272DB0 gives, converts them to screen coordinates with fn_8000F4A0 and returns those as x
 * and y with the result's negated z as z. It takes no manager. index is a slot (0 or 1): it must
 * name a live entry and map to an active screen through fn_80271D8C (0 to 4; slot 1 in split mode
 * 0 gives -1, which cannot index the rectangle table). The divisions are not checked, and
 * coordinates are not clipped and can fall outside the rectangle. */
Vector3 fn_8000F654(const Vector3 &position, int index);
/* Return the addresses of the view angles of the points record (0x24 into the entry with the
 * given index) and of the matrix at 0x3C (behaviour from their bodies). Like GetEntryMatrix they
 * return the address after the looked-up entry's temporary is destroyed, so the entry must stay
 * alive through another reference while the caller uses it. */
Vector2 *fn_8000F7BC(UnkManager_80009548 *manager, int index);
Matrix34 *fn_8000F808(UnkManager_80009548 *manager, int index);
/* Converts position, in coordinates from -1 to 1, to a point in the rectangle of the given
 * screen (behaviour from its body). screen must be from 0 to 4. Coordinates are not clipped and
 * can fall outside the rectangle (truncation can bring a point just outside back to the edge);
 * the scaled offsets are converted to int, so they and their sums with the rectangle's origin
 * must fit in an int. */
UnkPoint_80272EDC<int> fn_8000F4A0(const Vector2 &position, int screen);
}

/* The matrix of the entry with the given index (name inferred; an inline function: other code
 * calls its out-of-line copy at 0x800D4E3C). */
inline Matrix34 *GetEntryMatrix(UnkManager_80009548 *manager, int index) {
    /* The original returns the address after the temporary is destroyed, so it relies on the
     * manager holding another reference to the entry. */
    SonicteamUSA::System::Camera::CameraManagerUnit *entry = fn_8000D0F0(manager, index).get();

    return &entry->field_0x6C;
}

#endif
