#ifndef GAME_HINTCOLLISION_H
#define GAME_HINTCOLLISION_H

#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/BitSet.h"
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
     * labelled "Brunch Id -> Auto" and stands for the type of the selected mission */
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
 * "X", "Y" and "Z", that requests a message (MessageManager::EntryMessage) once its hit test
 * reports true, and optionally a Target with the bits that "flag" selects. Behaviour inferred;
 * method names are inferred.
 *
 * Each update first updates m_charCollision, when it is not null, which can call OnCollision and so
 * set STATE_FINISHED before the same update's switch runs; then: STATE_START becomes STATE_ACTIVE
 * for "appear" 0 and STATE_WAIT_APPEAR for any other value; in STATE_WAIT_APPEAR, once the switch
 * of m_comId is on (SwitchManager), it becomes STATE_ACTIVE, calls the probe's UnkSlot1(-1) when
 * m_charCollision is not null and sets bit 0 of the Target's flags when there is a Target; in
 * STATE_ACTIVE with "appear" 0 it becomes STATE_FINISHED once that switch is on; in STATE_FINISHED
 * it calls Gadget::Deactivate and finishes the task. Only with "appear" exactly 1 does the
 * constructor call the probe's UnkSlot2(-1) when m_charCollision is not null and clear bit 0 of the
 * Target's flags when there is a Target. */
class SetHintCollision : public Gadget {
  public:
    /* Gadget states (names inferred from UpdateBody, CopyFromOwner, and OnCollision; four-byte
     * enumeration in the GameCube builds, single-byte enumeration in the PS2 release SLUS-21261 at
     * 0x4C1FA8, 0x4C1FC0, and 0x4C1FCC). */
    enum State { STATE_START = 0, STATE_WAIT_APPEAR = 1, STATE_ACTIVE = 2, STATE_FINISHED = 3 };

    /* Bit indices in m_hintFlags (names inferred from CreateTarget and OnCollision). */
    enum Flag {
        FLAG_ALLOW_NPC = 0, /* an NPC's touch counts as well as a player's */
        FLAG_PLAYED = 1     /* message already requested; suppresses repeat triggers */
    };

    SetHintCollision(Task *parent, SetAdapter *owner);
    /* Releases the Target from the target manager (fn_801E7108) before the members go. */
    virtual ~SetHintCollision();
    virtual void UpdateBody(float dt);
    /* Calls m_charCollision's DrawDebug when m_charCollision is not null. */
    virtual void UpdateDebug(float);
    /* Copies the owner's settings (CopyFromOwner) and moves the existing Target to the character
     * info's position; then creates the probe again when "form" changed and the Target when "flag"
     * changed (a Target created here is not moved again on this path); then passes "X", -2, "Y" and
     * "Z" to the probe's SetSize when m_charCollision is not null. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root. */
    static void Create(SetAdapter *owner);

    /* The collision callback of m_charCollision, a one-shot message request: unless FLAG_PLAYED is
     * set in m_hintFlags, when a player touches the probe, or an NPC while FLAG_ALLOW_NPC is set,
     * it requests "Message Id" with "Brunch" through MessageManager::EntryMessage, or with a
     * negative "Brunch" with the type of the selected mission as the branch
     * (MissionManager::m_selected, 0-2; for other values it requests nothing).
     * MessageManager::EntryMessage's result is ignored, so a request that fails (-1) still counts.
     * Either way it then sets FLAG_PLAYED and STATE_FINISHED, which consumes the activation;
     * CopyFromOwner clears m_hintFlags again. */
    void OnCollision(ColliDetectArgs &args);
    /* Releases the Target and sets FLAG_ALLOW_NPC in m_hintFlags; then creates a Target
     * (fn_801E72DC) whose flags have "H" as 0x200000 and "D" as 0x400000: 0x200000 for "flag" 0 and
     * 4, 0x400000 for 1 and 5, 0x600000 for 3 and 6, none for 2; for 7 and values outside 0-7 it
     * creates none and clears FLAG_ALLOW_NPC ("E" changes nothing here). When there is a Target,
     * its m_range is set to "range", converted from metres. */
    void CreateTarget();
    /* Moves the Target, when there is one, to the character info's position (the character info
     * must exist). */
    void UpdateTargetPosition();
    /* Copies the owner's position and rotation into the character info, when there is one, its byte
     * 0x22 into m_comId and the parameters when the owner's parameter block has their size
     * (SetAdapter::GetParams); then sets STATE_START and clears m_hintFlags, which re-arms
     * OnCollision. */
    void CopyFromOwner(SetAdapter *owner);
    /* Creates the probe of the parameter "form" (flags 0x40100, 10 after them), sets the id of the
     * character info to ID_NONE when there is one, wraps the probe in a new GadgetCharCollision,
     * binds OnCollision to it and passes "X", -2, "Y" and "Z" to the probe's SetSize. Requires
     * "form" in 0-2 (the descriptor's range; other values leave the probe empty) and that both
     * objects could be created, because they are used without checks. The callback holds this
     * gadget as a raw pointer: m_charCollision, which the gadget owns, must not call it after the
     * gadget is destroyed. */
    void CreateCollision();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetCharCollision> m_charCollision; /* of the probe */
    /* 0x40 */ boost::shared_ptr<Target> m_target;
    /* 0x48 */ SetHintCollisionParams m_params;
    /* 0x70 */ State m_state;
    /* The owner's com id (SetAdapter::GetComId). */
    /* 0x74 */ s32 m_comId;
    /* Flag bits (FLAG_ALLOW_NPC, FLAG_PLAYED). */
    /* 0x78 */ BitSet32 m_hintFlags;
    /* 0x7C */ u8 field_0x7C[0x80 - 0x7C]; /* allocated by Create; not read by this file */
};
CHECK_SIZEOF(SetHintCollision, 0x80);

} // namespace HintCollision

#endif
