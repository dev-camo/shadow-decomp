#ifndef GAME_PJSCAMERATARGETINFO_H
#define GAME_PJSCAMERATARGETINFO_H

#include "Game/PlayerBase.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* SonicteamUSA::System::Camera::CameraTargetInfo (class name from RTTI, no bases). Its
 * constructor (0x80286F1C) only stores the vtable (0x8054E678) at 0x3C, after five vectors that
 * PJSCameraTargetInfo's UnkSlot0 assigns. The vtable leaves the first two slots null (pure); the
 * third is the destructor (0x80286ED4). The UnkSlot names are placeholders. */
class CameraTargetInfo {
  public:
    /* 0x80286F1C. */
    CameraTargetInfo();

    /* 0x00 */ Fn8040Vector3 field_0x0;
    /* 0x0C */ Fn8040Vector3 field_0xC;
    /* 0x18 */ Fn8040Vector3 field_0x18;
    /* 0x24 */ Fn8040Vector3 field_0x24;
    /* 0x30 */ Fn8040Vector3 field_0x30;
    /* 0x3C: vtable */

    virtual void UnkSlot0() = 0;
    /* PJSCameraTargetInfo's implementation passes this object and its argument to 0x801C4198,
     * which copies the second object's members into the first, including the members that only
     * PJSCameraTargetInfo has (0x40-0x50). The base-class pointer parameter is inferred. */
    virtual void UnkSlot1(const CameraTargetInfo *other) = 0;
    /* 0x80286ED4. */
    virtual ~CameraTargetInfo();
};
CHECK_SIZEOF(CameraTargetInfo, 0x40);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

namespace PJSCamera {

/* PJSCamera::PJSCameraTargetInfo (class name from RTTI, with CameraTargetInfo as its only base):
 * the target information that PJSCameraFactory's UnkSlot0 creates (0x54 bytes). Its constructor
 * (0x8029031C) constructs the base, stores this class's vtable (0x8055241C) at 0x3C, constructs
 * the flags at 0x40 and then calls UnkSlot0 through the vtable. The virtual functions are declared
 * in the order of that vtable. */
class PJSCameraTargetInfo : public SonicteamUSA::System::Camera::CameraTargetInfo {
  public:
    /* 0x8029031C. */
    PJSCameraTargetInfo();

    /* 0x802901E4: assigns the five vectors of the base and sets the members at 0x40-0x50. */
    virtual void UnkSlot0();
    /* 0x802902A4. */
    virtual void UnkSlot1(const SonicteamUSA::System::Camera::CameraTargetInfo *other);
    /* 0x802902C4. */
    virtual ~PJSCameraTargetInfo();

    /* The stage camera manager passes the address of its words to fn_8006CD78 to test bits 2
     * (0x801CA04C) and 0x3C (0x801CB468). */
    /* 0x40 */ UnkPlayerFlags_8007A4D4 field_0x40;
    /* A two-component vector: the stage camera manager compares its squared length with 0.0001
     * (0x801CB4D0-0x801CB4E8), and the class's assignment (0x801C4198, implicit) copies it as one
     * member, word by word, as the implicit copy of a member of this type does (meaning not
     * known). */
    /* 0x4C */ Fn8040Vector2 field_0x4C;
};
CHECK_OFFSETOF(PJSCameraTargetInfo, field_0x40, 0x40);
CHECK_OFFSETOF(PJSCameraTargetInfo, field_0x4C, 0x4C);
CHECK_SIZEOF(PJSCameraTargetInfo, 0x54);

} // namespace PJSCamera

#endif
