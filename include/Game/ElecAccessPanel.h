#ifndef GAME_ELECACCESSPANEL_H
#define GAME_ELECACCESSPANEL_H

#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/SetAdapterState.h"
#include "Game/GadgetCharCollision.h"
#include "Game/GiMissionTarget.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* ElecAccessPanelData (class name from RTTI, derived from SetAdapterState): what the owner keeps
 * of an ElecAccessPanel between its creations. The panel's constructor creates it with 0 and then
 * stores the state the panel starts in (0 or 3), and Activate stores 3; when the next constructor
 * finds 3, it sets the state of the com id to 1 (behaviour inferred). */
class ElecAccessPanelData : public SetAdapterState {
  public:
    /* 0x04 */ s32 m_state;
};
CHECK_SIZEOF(ElecAccessPanelData, 0x8);

/* ElecAccessPanel (class name from RTTI; the gadget's descriptor is "ELEC_ACCESS"). Member names
 * and the names of the non-virtual methods are inferred from the code. */
class ElecAccessPanel : public Gadget {
  public:
    ElecAccessPanel(Task *parent, SetAdapter *owner);
    virtual ~ElecAccessPanel();
    virtual void UpdateBody(float dt);
    /* Calls UpdateModelMatrix, then the model's UpdateMotion and DrawDebug. */
    virtual void fn_800CBC1C(float);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests ACCESS.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under task root 11 (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the position, rotation and com id from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position and y rotation, and the object 34 units
     * above that position (name inferred). */
    void UpdateModelMatrix();
    /* The model's collision callback: passes the hits to fn_8015AA84 with the hit callback and
     * the address of a pointer to the panel (name inferred). */
    void OnCollision(ColliDetectArgs &args);
    /* Moves the panel to state 1 with m_timer 0: calls the part callback with 1 for the model's
     * parts, sets the colour of the material setting "mat" to 0, stores 3 in the owner's
     * ElecAccessPanelData and calls SetAdapter::KeepState on the owner (name and behaviour
     * inferred). */
    void Activate();

    static const char *s_name;

    /* 0x30 */ GadgetModelInfo *m_model;
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ u8 m_comId;         /* the owner's com id (SetAdapter::GetComId) */
    /* 0x3D */ u8 field_0x3D[0x4]; /* in the allocation size (0x58); no code here touches it */
    /* State 0 waits for a hit, state 1 calls the model's DisableAllCollisionSettings and moves to
     * state 2, state 2 fades the "mat" colour over half a second of m_timer and state 3 passes
     * sound 0x7249 to AudioManager::Play every frame (inferred). */
    /* 0x44 */ s32 m_state;
    /* 0x48 */ float m_timer;
    /* 0x4C */ boost::shared_ptr<GiMissionTarget> m_object;
};
CHECK_OFFSETOF(ElecAccessPanel, field_0x3D, 0x3D);
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(ElecAccessPanel, 0x58);

#endif
