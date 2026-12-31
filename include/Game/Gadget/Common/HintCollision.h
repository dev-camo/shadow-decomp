#ifndef GAME_GADGET_COMMON_HINTCOLLISION_H
#define GAME_GADGET_COMMON_HINTCOLLISION_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class Target;

namespace HintCollision {

/* Parameter "form" values (names from s_formLabels: "Sphere", "Box", "Cylinder"). */
enum Form { FORM_SPHERE = 0, FORM_BOX = 1, FORM_CYLINDER = 2, FORM_COUNT = 3 };

/* Parameter "flag" values (names from s_flagLabels: "H" through "None"). */
enum TargetFlag {
    TARGET_FLAG_H = 0,
    TARGET_FLAG_D = 1,
    TARGET_FLAG_E = 2,
    TARGET_FLAG_HD = 3,
    TARGET_FLAG_HE = 4,
    TARGET_FLAG_DE = 5,
    TARGET_FLAG_HDE = 6,
    TARGET_FLAG_NONE = 7,
    TARGET_FLAG_COUNT = 8
};

/* Parameter "appear" values (names from s_appearLabels: "Disappear", "Appear"). DISAPPEAR_ON_SWITCH
 * starts active and finishes when the switch turns on; APPEAR_ON_SWITCH disables the collision
 * object and target bit 0 in the constructor and activates when the switch turns on. Any other
 * nonzero value leaves the collision object enabled in the constructor while still entering
 * STATE_WAIT_APPEAR in UpdateBody. */
enum Appear { DISAPPEAR_ON_SWITCH = 0, APPEAR_ON_SWITCH = 1, APPEAR_COUNT = 2 };

/* The gadget parameters in the order of the descriptor's table (names from the table's strings
 * and value labels). The constructor stores the defaults the gadget starts with; on a parameter
 * size mismatch (not 0x28 bytes), SetAdapter::GetParams sets FLAG_ERROR and leaves them
 * unchanged. */
struct SetHintCollisionParams {
    SetHintCollisionParams()
        : form(FORM_SPHERE), x(1.0f), y(1.0f), z(1.0f), messageId(0), brunch(-1), range(10.0f),
          sec(0.0f), flag(TARGET_FLAG_NONE), appear(DISAPPEAR_ON_SWITCH) {}

    /* 0x00 */ s32 form;      /* Form values: FORM_SPHERE, FORM_BOX, FORM_CYLINDER */
    /* 0x04 */ float x;       /* labelled "Radius" for a sphere or cylinder, "Width" for a box */
    /* 0x08 */ float y;       /* labelled "Height" for a box, "Not in Used" otherwise */
    /* 0x0C */ float z;       /* "Depth" for a box, "Height" for a cylinder, else "Not in Used" */
    /* 0x10 */ s32 messageId; /* "Message Id": the message the collision callback plays */
    /* "Brunch": the branch passed with the message, labelled "Brunch Id"; a negative value is
     * labelled "Brunch Id -> Auto" and stands for the type of the selected mission */
    /* 0x14 */ s32 brunch;
    /* 0x18 */ float range; /* "range", in metres: converted for the Target's m_range */
    /* 0x1C */ float sec;   /* "sec": not read by this file */
    /* "flag": TargetFlag values (TARGET_FLAG_H through TARGET_FLAG_NONE; see CreateTarget) */
    /* 0x20 */ s32 flag;
    /* 0x24 */ s32 appear; /* Appear values: DISAPPEAR_ON_SWITCH, APPEAR_ON_SWITCH */
};
CHECK_SIZEOF(SetHintCollisionParams, 0x28);

/* HintCollision::SetHintCollision (class name from RTTI; the gadget's descriptor is "HINT
 * COLLISION"): a collision object without a model, a sphere, box or cylinder by the parameter
 * "form", sized by "X", "Y" and "Z", that requests a message (MessageManager::EntryMessage) once
 * its hit test reports true, and optionally a Target with the bits that "flag" selects. Behaviour
 * inferred; method names are inferred.
 *
 * Each update first updates m_charCollision, when it is not null, which can call OnCollision and so
 * set STATE_FINISHED before the same update's switch runs; then: STATE_START becomes STATE_ACTIVE
 * for DISAPPEAR_ON_SWITCH and STATE_WAIT_APPEAR for any other value; in STATE_WAIT_APPEAR, once the
 * switch of m_comId is on (SwitchManager), it becomes STATE_ACTIVE, calls the collision object's
 * Enable(-1) when m_charCollision is not null and sets bit 0 of the Target's flags when there is a
 * Target; in STATE_ACTIVE with DISAPPEAR_ON_SWITCH it becomes STATE_FINISHED once that switch is
 * on; in STATE_FINISHED it calls Gadget::Deactivate and finishes the task. Only with
 * APPEAR_ON_SWITCH does the constructor call the collision object's Disable(-1) when
 * m_charCollision is not null and clear bit 0 of the Target's flags when there is a Target. */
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
    /* Releases the Target from the target manager (Target::Release) before the members go. */
    virtual ~SetHintCollision();
    virtual void UpdateBody(float dt);
    /* Calls m_charCollision's DrawDebug when m_charCollision is not null. */
    virtual void UpdateDebug(float);
    /* Copies the owner's settings (CopyFromOwner) and moves the existing Target to the character
     * info's position; then creates the collision object again when "form" changed and the Target
     * when "flag" changed (a Target created here is not moved again on this path); then passes "X",
     * "Y", "Z" and -2 to the collision object's SetSize when m_charCollision is not null. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root. */
    static void Create(SetAdapter *owner);

    /* The collision callback of m_charCollision, a one-shot message request: unless FLAG_PLAYED is
     * set in m_hintFlags, when a player touches the collision object, or an NPC while
     * FLAG_ALLOW_NPC is set, it requests "Message Id" with "Brunch" through
     * MessageManager::EntryMessage, or with a negative "Brunch" with the type of the selected
     * mission as the branch (MissionManager::m_selected, 0-2; for other values it requests
     * nothing). MessageManager::EntryMessage's result is ignored, so a request that fails (-1)
     * still counts. Either way it then sets FLAG_PLAYED and STATE_FINISHED, which consumes the
     * activation; CopyFromOwner clears m_hintFlags again. */
    void OnCollision(ColliDetectArgs &args);
    /* Releases the Target and sets FLAG_ALLOW_NPC in m_hintFlags; then creates a Target with
     * HeroMission for TARGET_FLAG_H and TARGET_FLAG_HE, DarkMission for TARGET_FLAG_D and
     * TARGET_FLAG_DE, and both for TARGET_FLAG_HD and TARGET_FLAG_HDE ("E" adds nothing).
     * TARGET_FLAG_E creates no Target while leaving FLAG_ALLOW_NPC set; TARGET_FLAG_NONE and values
     * outside TARGET_FLAG_H..TARGET_FLAG_NONE create no Target and clear FLAG_ALLOW_NPC. When there
     * is a Target, its m_range is set to "range", converted from metres. */
    void CreateTarget();
    /* Moves the Target, when there is one, to the character info's position (the character info
     * must exist). */
    void UpdateTargetPosition();
    /* Copies the owner's position and rotation into the character info, when there is one, its byte
     * 0x22 into m_comId and the parameters when the owner's parameter block has their size
     * (SetAdapter::GetParams); then sets STATE_START and clears m_hintFlags, which re-arms
     * OnCollision. */
    void CopyFromOwner(SetAdapter *owner);
    /* Creates the collision object of the parameter "form" (flags 0x40100, 10 after them), sets the
     * id of the character info to ID_NONE when there is one, wraps the collision object in a new
     * GadgetCharCollision, binds OnCollision to it and passes "X", "Y", "Z" and -2 to the collision
     * object's SetSize. Requires "form" in FORM_SPHERE..FORM_CYLINDER (the descriptor's range;
     * other values leave the collision object empty) and that both objects could be created,
     * because they are used without checks. The callback holds this gadget as a raw pointer:
     * m_charCollision, which the gadget owns, must not call it after the gadget is destroyed. */
    void CreateCollision();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetCharCollision> m_charCollision; /* of the collision object */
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
