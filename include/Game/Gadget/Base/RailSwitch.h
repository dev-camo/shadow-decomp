#ifndef GAME_GADGET_BASE_RAILSWITCH_H
#define GAME_GADGET_BASE_RAILSWITCH_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/BitSet.h"
#include "Game/System/MaterialState.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace RailSwitch {

/* The gadget parameters in the order of the descriptor's table (the member name from the table's
 * string; the struct name is inferred). */
struct SetRailSwitchParams {
    SetRailSwitchParams() : route(0) {}

    /* The index into g_escapePlaneRoutes (RailRoute.h). The constructor does not range-check
     * it; the command handler accepts 0 to 10. */
    /* 0x0 */ s32 route;
};
CHECK_SIZEOF(SetRailSwitchParams, 0x4);

/* RailSwitch::SetRailSwitch (class name from RTTI; the gadget's descriptor is "RAIL SWITCH"): a
 * switch with the model RAILSWITCH.BIN, in the game's texts the junction switch that changes the
 * rail of the escape pod. At construction, when its route's record in g_escapePlaneRoutes has
 * PATH_SWITCHED selected, it shows itself on (0 and 2 passed to the model's RequestMotion, the
 * second of the file's two colours on the material "mat"), sets FLAG_ON_SOUND in m_flags and enters
 * STATE_ON; otherwise it gives the material the first colour without requesting a motion, clears
 * FLAG_ON_SOUND and enters STATE_OFF. An attack that OnDamage accepts toggles m_state. When m_state
 * becomes STATE_ON, it passes 0 and 2 to RequestMotion, gives the material the second colour and
 * sets FLAG_ON_SOUND; when m_state becomes STATE_OFF, it passes 0 and 1, gives the material the
 * first colour and clears FLAG_ON_SOUND. Either way it then attempts to start the vibration preset
 * 9 at its character info's position (GadgetUtility::StartVibrationWithPos, result discarded) and
 * to play SE_Z8053_JUNCTIONSW there. Last, when CharInfoTable::Find finds an entry for
 * ID_ESCAPE_PLANE_CONTROLLER whose character info still exists, it allocates a SwitchCommand with
 * the route and passes it to that character info's ReceiveCommand; when the allocation fails, the
 * constructor is skipped and ReceiveCommand receives a null pointer (behaviour inferred). Method
 * and member names are inferred. */
class SetRailSwitch : public Gadget {
  public:
    /* m_state values (names inferred from the constructor and OnDamage). */
    enum State { STATE_OFF = 0, STATE_ON = 1 };

    /* The numbers of the motions of BS0501PLANESWITCH.MTP (names inferred from the states that play
     * them; in the file they end in "_anim" and "_anim2"). */
    enum Motion { MOTION_OFF = 1, MOTION_ON = 2 };

    /* m_flags bits (names inferred from the constructor, UpdateBody and OnDamage). */
    enum Flag {
        /* Set by OnDamage; m_soundTime then counts down, and UpdateBody plays SE_Z8054_JUNCTION at
         * its end. */
        FLAG_SOUND_DELAY = 0,
        /* Set or cleared together with m_state at construction and on accepted attacks; while set,
         * UpdateBody plays SE_Z8055_WARNING_LP with the gadget as owner. ResetFromOwner resets
         * m_state to STATE_OFF without clearing this bit. */
        FLAG_ON_SOUND = 1
    };

    SetRailSwitch(Task *parent, SetAdapter *owner);
    virtual ~SetRailSwitch();
    virtual void UpdateBody(float dt);
    /* Calls ReadOwner (which sets m_state to STATE_OFF and keeps m_flags), updates the model
     * matrix, and calls the model's UpdateMotion when there is a model. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests RAILSWITCH.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the character info, copies the parameters when
     * the owner's parameter block is 4 bytes (SetAdapter::GetParams), reads the com id, and resets
     * m_state to STATE_OFF and the hit delay to 0; it leaves m_flags alone (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* When there is a model, passes it the character info's matrix (name inferred). */
    void UpdateModelMatrix();
    /* The damage callback of the model (name inferred). While the hit delay is not above 0, a body
     * blow, a Chaos Blast, a bullet, a stick, a laser or an explosion sets the hit delay to 1. With
     * a damage of 0.9 or more (or NaN) it also toggles the switch (see the class), gets
     * ATTACK_RESULT_DAMAGED and sets m_soundTime to 0.2 and FLAG_SOUND_DELAY in m_flags. Every
     * other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* Counts down by dt while FLAG_SOUND_DELAY is set; when it falls to 0 or below, the update
     * attempts to play SE_Z8054_JUNCTION and clears FLAG_SOUND_DELAY (name inferred). */
    /* 0x40 */ float m_soundTime;
    /* Counts down by dt to 0; OnDamage ignores attacks while it is above 0 (name inferred). */
    /* 0x44 */ float m_hitDelay;
    /* 0x48 */ s32 m_comId; /* the owner's com id (SetAdapter::GetComId); not used here */
    /* Set to STATE_ON or STATE_OFF at construction from the route's record and toggled by accepted
     * attacks; ReadOwner, which ResetFromOwner also calls, resets it to STATE_OFF (name
     * inferred). */
    /* 0x4C */ State m_state;
    /* 0x50 */ SetRailSwitchParams m_params;
    /* 0x54 */ MaterialState *m_material; /* of the model's material setting "mat" */
    /* Flag bits (hides Task::m_flags). ResetFromOwner resets m_state without clearing either bit,
     * so after a reset of a switch that was on, FLAG_ON_SOUND stays set (and the sound keeps being
     * passed) while m_state is STATE_OFF, and the next accepted attack sets m_state to STATE_ON
     * again (inferred). */
    /* 0x58 */ BitSet32 m_flags;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(SetRailSwitch, 0x60);

} // namespace RailSwitch

#endif
