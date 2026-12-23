#ifndef GAME_PJSCAMERATARGETINFO_H
#define GAME_PJSCAMERATARGETINFO_H

#include "Game/CameraTargetInfo.h"
#include "Game/PlayerBase.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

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

    /* The stage camera manager tests bits 2 (0x801CA04C) and 0x3C (0x801CB468). */
    /* 0x40 */ UnkPlayerFlags_8007A4D4 field_0x40;
    /* A two-component vector: the stage camera manager compares its squared length with 0.0001
     * (0x801CB4D0-0x801CB4E8), and the class's assignment (0x801C4198, implicit) copies it as one
     * member, word by word, as the implicit copy of a member of this type does (meaning not
     * known). */
    /* 0x4C */ Vector2 field_0x4C;
};
CHECK_OFFSETOF(PJSCameraTargetInfo, field_0x40, 0x40);
CHECK_OFFSETOF(PJSCameraTargetInfo, field_0x4C, 0x4C);
CHECK_SIZEOF(PJSCameraTargetInfo, 0x54);

} // namespace PJSCamera

#endif
