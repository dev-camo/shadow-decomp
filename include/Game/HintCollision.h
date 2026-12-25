#ifndef GAME_HINTCOLLISION_H
#define GAME_HINTCOLLISION_H

#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/GadgetCharCollision.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class Target;

namespace HintCollision {

/* The gadget parameters in the order of the descriptor's table (names from the table's strings
 * and value labels). The constructor stores the defaults the gadget starts with. */
struct SetHintCollisionParams {
    SetHintCollisionParams()
        : form(0), x(1.0f), y(1.0f), z(1.0f), messageId(0), brunch(-1), range(10.0f), sec(0.0f),
          flag(7), appear(0) {}

    /* 0x00 */ s32 form;      /* 0 "Sphere", 1 "Box", 2 "Cylinder" */
    /* 0x04 */ float x;       /* labelled "Radius" for a sphere or cylinder, "Width" for a box */
    /* 0x08 */ float y;       /* labelled "Height" for a box, "Not in Used" otherwise */
    /* 0x0C */ float z;       /* "Depth" for a box, "Height" for a cylinder, else "Not in Used" */
    /* 0x10 */ s32 messageId; /* "Message Id": the message the collision callback plays */
    /* "Brunch": the branch passed with the message, labelled "Brunch Id"; a negative value is
     * labelled "Brunch Id -> Auto" and takes the branch from the mission manager */
    /* 0x14 */ s32 brunch;
    /* 0x18 */ float range; /* "range", in metres: converted for the Target's m_range */
    /* 0x1C */ float sec;   /* "sec": not read by this file */
    /* "flag": 0 "H", 1 "D", 2 "E", 3 "H+D", 4 "H+E", 5 "D+E", 6 "H+D+E", 7 "None" (see
     * CreateTarget) */
    /* 0x20 */ s32 flag;
    /* 0x24 */ s32 appear; /* 0 "Disappear", 1 "Appear" */
};
CHECK_SIZEOF(SetHintCollisionParams, 0x28);

/* HintCollision::SetHintCollision (class name from RTTI; the gadget's descriptor is "HINT
 * COLLISION"): a probe without a model, a sphere, box or cylinder by the parameter "form", sized by
 * "X", "Y" and "Z", that requests a message (UnkManager_80109D64::EntryMessage) once its hit test
 * reports true, and optionally a Target with the bits that "flag" selects. Behaviour inferred;
 * method names are inferred.
 *
 * Each update first runs the handle target (fn_8015BE9C), when there is one, which can call
 * OnCollision and so set state 3 before the same update's switch runs; then: state 0 becomes state
 * 2 for "appear" 0 and state 1 for any other value; in state 1, once fn_8016904C reports 1 for
 * m_comId, it becomes state 2, calls the probe's UnkSlot1(-1) when there is a handle target and
 * sets bit 0 of the Target's flags when there is a Target; in state 2 with "appear" 0 it becomes
 * state 3 once fn_8016904C reports 1 for m_comId; in state 3 it calls Gadget::Deactivate and
 * sets Task flag 0x01. Only with "appear" exactly 1 does the constructor call the probe's
 * UnkSlot2(-1) when there is a handle target and clear bit 0 of the Target's flags when there is a
 * Target. */
class SetHintCollision : public Gadget {
  public:
    SetHintCollision(Task *parent, SetAdapter *owner);
    /* Releases the Target from the target manager (fn_801E7108) before the members go. */
    virtual ~SetHintCollision();
    virtual void UpdateBody(float dt);
    /* Calls fn_8015BE64 on the handle target when there is one (purpose unknown). */
    virtual void fn_800CBC1C(float);
    /* Copies the owner's settings (CopyFromOwner) and moves the existing Target to the character
     * info's position; then creates the probe again when "form" changed and the Target when
     * "flag" changed (a Target created here is not moved again on this path); then passes "X",
     * -2, "Y" and "Z" to the probe's SetSize when there is a handle target. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under task root 11. */
    static void Create(SetAdapter *owner);

    /* The handle target's callback, a one-shot message request: unless bit 1 of m_hintFlags is set,
     * when fn_8015B1C4 (bit 0 of m_hintFlags set) or fn_8015AC84 (bit 0 clear) reports true for the
     * hits, it requests "Message Id" with "Brunch" through UnkManager_80109D64::EntryMessage, or
     * with a negative "Brunch" with the branch that the mission manager's field_0x20 holds (0-2;
     * for other values it requests nothing). UnkManager_80109D64::EntryMessage's result is ignored,
     * so a request that fails (-1) still counts. Either way it then sets bit 1 of m_hintFlags and
     * the state 3, which consumes the activation; CopyFromOwner clears bit 1 again. */
    void OnCollision(ColliDetectArgs &args);
    /* Releases the Target and sets bit 0 of m_hintFlags; then creates a Target (fn_801E72DC) whose
     * flags have "H" as 0x200000 and "D" as 0x400000: 0x200000 for "flag" 0 and 4, 0x400000 for
     * 1 and 5, 0x600000 for 3 and 6, none for 2; for 7 and values outside 0-7 it creates none
     * and clears bit 0 of m_hintFlags ("E" changes nothing here). When there is a Target, its
     * m_range is set to "range", converted from metres. */
    void CreateTarget();
    /* Moves the Target, when there is one, to the character info's position (the character info
     * must exist). */
    void UpdateTargetPosition();
    /* Copies the owner's position and rotation into the character info, when there is one, its byte
     * 0x22 into m_comId and the parameters when the owner's parameter block has their size
     * (SetAdapter::GetParams); then sets the state 0 and clears m_hintFlags, which re-arms
     * OnCollision. */
    void CopyFromOwner(SetAdapter *owner);
    /* Creates the probe of the parameter "form" (flags 0x40100, 10 after them), stores 0 at 0x50
     * of the character info when there is one, wraps the probe in a new handle target, binds
     * OnCollision to it and passes "X", -2, "Y" and "Z" to the probe's SetSize. Requires "form"
     * in 0-2 (the descriptor's range; other values leave the probe empty) and a live handle and
     * probe from fn_8015B8C4, which are used without checks. The callback holds this gadget as a
     * raw pointer: the handle target must not call it after the gadget is destroyed (the gadget
     * owns the handle through m_handle). */
    void CreateCollision();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetCharCollision> m_handle; /* of the probe */
    /* 0x40 */ boost::shared_ptr<Target> m_target;
    /* 0x48 */ SetHintCollisionParams m_params;
    /* 0 after construction, 1 waiting for m_comId, 2 active, 3 finishing (inferred). */
    /* 0x70 */ s32 m_state;
    /* 0x74 */ s32 m_comId; /* byte 0x22 of the owner's record (SetAdapter::GetComId) */
    /* Bit 0: the hit test is fn_8015B1C4 instead of fn_8015AC84; bit 1: the message played. */
    /* 0x78 */ UnkBitFlags_80014E04 m_hintFlags;
    /* 0x7C */ u8 field_0x7C[0x80 - 0x7C]; /* allocated by Create; not read by this file */
};
CHECK_SIZEOF(SetHintCollision, 0x80);

} // namespace HintCollision

#endif
