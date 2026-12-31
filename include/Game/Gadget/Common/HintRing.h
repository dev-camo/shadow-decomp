#ifndef GAME_GADGET_COMMON_HINTRING_H
#define GAME_GADGET_COMMON_HINTRING_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/System/Render.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

struct RpClump;

namespace HintRing {

/* The gadget parameters in the order of the descriptor's table (names from the table's strings;
 * "Brunch" is the original spelling). SetAdapter::GetParams copies them from the owner only when
 * the owner's parameter size is 0x14 (compare at 0x800C9DD4, USA (GUPE8P)); otherwise they keep
 * their values, which start as the defaults this constructor stores. Those equal the first value of
 * each table entry (word 0x8 of the integer entries, float 0x14 of the float ones; inferred to be
 * the defaults). */
struct SetHintRingParams {
    /* The values of navi, named after the table's labels "navi H", "navi D", "navi E", "navi H+D",
     * "navi H+E", "navi D+E", "navi H+D+E" and "navi None". SetHintRing::CreateTarget takes H for
     * the hero and D for the dark mission; what E stands for is unknown. */
    enum Navi {
        NAVI_H = 0,
        NAVI_D = 1,
        NAVI_E = 2,
        NAVI_H_D = 3,
        NAVI_H_E = 4,
        NAVI_D_E = 5,
        NAVI_H_D_E = 6,
        NAVI_NONE = 7
    };

    SetHintRingParams() : messageId(0), branchId(-1), range(10.0f), sec(0.0f), navi(NAVI_NONE) {}

    /* 0x00 */ s32 messageId; /* "Message Id" */
    /* 0x04 */ s32 branchId;  /* "Brunch"; negative: the type of the selected mission */
    /* 0x08 */ float range;   /* "range", in metres: converted for the Target's m_range */
    /* 0x0C */ float sec;     /* "sec": not read in this file */
    /* 0x10 */ s32 navi;      /* Navi: selects the kind of the Target */
};
CHECK_SIZEOF(SetHintRingParams, 0x14);

/* HintRing::SetHintRing (class name from RTTI; the gadget's descriptor is "HINTRING"): a ring of
 * the HINTRING.BIN model whose collision node "col" requests a message. Through the callback it
 * hands to a draw layer it also renders the clump of HINTRING01.DFF at its position, turned by the
 * angles of the camera's view, while FLAG_HIDDEN is clear and its sphere of radius 10 is in view
 * (behaviour inferred). The constructor adds a reference to the clump under the name "HintRing" in
 * TextureUVAnimManager; the destructor releases one reference to that name. Member names, the names
 * of the non-virtual methods and the parameters' pointer and reference spellings are inferred. */
class SetHintRing : public Gadget {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0, /* after ReadOwner, until the next update */
        STATE_WAITING = 1,
        /* From a touch until MessageManager::IsFinished returns true for m_messageId. Entered also
         * when no message was requested. */
        STATE_MESSAGE = 2,
        STATE_UNUSED_3 = 3 /* nothing stores it */
    };

    /* Flag bits (names inferred). ReadOwner leaves only FLAG_ENABLED set. */
    enum Flag {
        /* A touch works. STATE_WAITING clears it while the switch of the com id is on
         * (SwitchManager); the end of a message sets it. */
        FLAG_ENABLED = 0,
        FLAG_FOR_NPCS = 1,    /* the touch of an NPC works too: from NAVI_H to NAVI_H_D_E */
        FLAG_HIDDEN = 2,      /* STATE_WAITING has hidden the ring because it is not enabled */
        FLAG_TOUCHED = 3,     /* touched since the last update */
        FLAG_WAS_TOUCHED = 4, /* FLAG_TOUCHED before the last update */
        FLAG_MESSAGE = 5      /* set and cleared together with STATE_MESSAGE */
    };

    SetHintRing(Task *parent, SetAdapter *owner);
    virtual ~SetHintRing();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests HINTRING.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation and com id into the gadget, and its parameters into
     * m_params only when the owner's parameter size is 0x14 (SetAdapter::GetParams); then returns
     * to STATE_START, clears the message id and sets FLAG_ENABLED alone (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* When the model pointer is non-null, places the model at the character info's position,
     * turned by its y, x and z rotations; then, when the Target pointer is non-null, moves the
     * Target to that position (name inferred). */
    void UpdateModelMatrix();
    /* Releases the Target and sets FLAG_FOR_NPCS; then, by the "navi" value, creates a Target with
     * HeroMission (NAVI_H and NAVI_H_E), DarkMission (NAVI_D and NAVI_D_E) or both (NAVI_H_D and
     * NAVI_H_D_E). NAVI_E creates none and keeps the flag; any other value creates none and clears
     * it. When a Target exists afterwards, its m_range is set to "range", converted from metres
     * (name inferred). */
    void CreateTarget();
    /* The model's collision callback (name inferred). Only while FLAG_ENABLED is set: the touch of
     * a player, or of an NPC while FLAG_FOR_NPCS is set, sets FLAG_TOUCHED; when FLAG_MESSAGE and
     * FLAG_WAS_TOUCHED are both clear it also sets the message id to 0 and requests the message
     * "Message Id" through MessageManager::EntryMessage with the branch "Brunch", or, when that is
     * negative, with the type of the selected mission as the branch (MissionManager::m_selected,
     * 0-2; for any other value no request is made and the message id stays 0). Then, unless the
     * message id is -1, it calls AudioManager::Play for SE_SY27_HINTRING (which returns 0 and does
     * nothing more when its lookup returns null), sets FLAG_MESSAGE and enters STATE_MESSAGE; this
     * also happens when no request was made. */
    void OnCollision(ColliDetectArgs &args);
    /* The draw layer's callback (name inferred): see the class comment. */
    void OnDraw(RednerDrawArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<Target> m_target;
    /* 0x48 */ boost::shared_ptr<Render> m_layer;
    /* 0x50 */ SetHintRingParams m_params;
    /* 0x64 */ State m_state;
    /* 0 from ReadOwner and before each request, then MessageManager::EntryMessage's result when one
     * is made. */
    /* 0x68 */ s32 m_messageId;
    /* 0x6C */ BitSet32 m_flags; /* Flag bits */
    /* 0x70 */ RpClump *m_clump; /* the clump of HINTRING01.DFF */
    /* 0x74 */ s32 m_comId;      /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF(SetHintRing, 0x78);

} // namespace HintRing

#endif
