#ifndef GAME_BOMBSERVER_H
#define GAME_BOMBSERVER_H

#include "Game/CharCommand.h"
#include "Game/CharaColliBase.h"
#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The gadget parameter in the descriptor's table (the field name follows its label). */
struct BombServerParams {
    /* 0x0 */ u32 type; /* "Type 0:Bomb 1:HealUnit" (BombServer::Type values) */
};
CHECK_SIZEOF(BombServerParams, 0x4);

/* BombServer (class name from RTTI; the gadget's descriptor is "BombServer"): a dispenser that
 * hands out a Bomb (TYPE_BOMB) or a HealingUnit (TYPE_HEAL_UNIT), the classes that the two spawn
 * functions it calls construct (names from RTTI). A command with the id 0xD starts a round while
 * it is in STATE_IDLE or STATE_COOLDOWN: in STATE_WAIT_CLEAR its timer runs down only while no
 * Bomb, HealingUnit, player or NPC (CharInfo::IsPlayerOrNpc) is in its probe sphere, after which
 * STATE_WAIT_SPAWN subtracts dt unconditionally for a 1.0f delay before spawning the item, and
 * STATE_COOLDOWN counts down 0.5f before returning to STATE_IDLE (behaviour inferred). Member
 * names and the names of the non-virtual methods are inferred from the code. */
class BombServer : public Gadget {
  public:
    /* Dispenser item types (names from parameter label "Type 0:Bomb 1:HealUnit"). */
    enum Type { TYPE_BOMB = 0, TYPE_HEAL_UNIT = 1 };

    /* Dispenser states stored in m_state (names inferred from UpdateBody, SetupModel, and
     * OnCommand; m_state stays s32 because the PS2 release SLUS-21261 stores words at 0x61ED8C,
     * 0x61EDD8, and 0x61EEF0). */
    enum State { STATE_IDLE = 0, STATE_WAIT_CLEAR = 1, STATE_WAIT_SPAWN = 2, STATE_COOLDOWN = 3 };

    BombServer(Task *parent, SetAdapter *owner);
    virtual ~BombServer();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests BOMBSERVER.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and parameter, and clears the timer (name
     * inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Calls CreateModel with the type (the entry of the model's second table whose id is the type),
     * places the model, creates the particle control that it hands to the model's parts and the
     * probe sphere, and calls the probe's UnkSlot2 unless m_state is STATE_WAIT_CLEAR (the method
     * name and the reading of UnkSlot2 as switching the probe off are inferred). */
    void SetupModel();
    /* Places the model at the character info's position, turned about the y axis by its rotation
     * (name inferred). */
    void UpdateModelMatrix();
    /* The character info's command handler (name inferred). */
    void OnCommand(CharCommand &command);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x48 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
    /* 0x50 */ BombServerParams m_params;
    /* State values: STATE_IDLE is idle, STATE_WAIT_CLEAR waits for the probe sphere to be clear,
     * STATE_WAIT_SPAWN waits to spawn the item, STATE_COOLDOWN waits before going idle (inferred
     * from UpdateBody and OnCommand). */
    /* 0x54 */ s32 m_state;
    /* 0x58 */ float m_timer; /* counts down to the next state change */
};
CHECK_SIZEOF(BombServer, 0x60);

#endif
