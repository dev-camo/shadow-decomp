#ifndef GAME_GADGET_CYBER_ELECACCESSPANEL_H
#define GAME_GADGET_CYBER_ELECACCESSPANEL_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Set/SetAdapterState.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* ElecAccessPanelData (class name from RTTI, derived from SetAdapterState): what the owner keeps of
 * an ElecAccessPanel between its creations. The panel's constructor creates it with
 * ElecAccessPanel::STATE_WAITING and then stores the state the panel starts in
 * (ElecAccessPanel::STATE_WAITING or ElecAccessPanel::STATE_ACTIVE), and Activate stores
 * ElecAccessPanel::STATE_ACTIVE; when the next constructor finds ElecAccessPanel::STATE_ACTIVE, it
 * sets the state of the com id to 1 (behaviour inferred). */
class ElecAccessPanelData : public SetAdapterState {
  public:
    /* Saved ElecAccessPanel::State value (4-byte word in GameCube and PS2). */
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
    virtual void UpdateDebug(float);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests ACCESS.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the position, rotation and com id from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position and y rotation, and the mission target 34
     * units above that position (name inferred). */
    void UpdateModelMatrix();
    /* The model's collision callback: the touch of a player activates the panel (OnHitChar; name
     * inferred). */
    void OnCollision(ColliDetectArgs &args);
    /* Moves the panel to STATE_ACTIVATING with m_timer 0: calls the part callback with 1 for the
     * model's parts, sets the colour of the material setting "mat" to 0, stores STATE_ACTIVE in the
     * owner's ElecAccessPanelData and calls SetAdapter::KeepState on the owner (name and behaviour
     * inferred). */
    void Activate();

    /* The values of m_state (names inferred). */
    enum State { STATE_WAITING = 0, STATE_ACTIVATING = 1, STATE_FADING = 2, STATE_ACTIVE = 3 };

    static const char *s_name;

    /* 0x30 */ GadgetModelInfo *m_model;
    /* 0x34 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x3C */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
    /* Unread 4-byte aligned member: keeps m_state at 0x44 (sb at 0x5136C4), m_timer at 0x48, and
     * sizeof at 0x58 in the PS2 release (SLUS-21261). */
    /* 0x40 */ u32 field_0x40;
    /* STATE_WAITING waits for a hit, STATE_ACTIVATING calls the model's DisableAllCollisionSettings
     * and moves to STATE_FADING, STATE_FADING fades the "mat" colour over half a second of m_timer
     * and STATE_ACTIVE passes SE_Z2073_ACCESSPANEL_LP to AudioManager::Play every frame
     * (inferred). */
    /* 0x44 */ State m_state;
    /* 0x48 */ float m_timer;
    /* 0x4C */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
};
CHECK_OFFSETOF(ElecAccessPanel, field_0x40, 0x40);
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(ElecAccessPanel, 0x58);

#endif
