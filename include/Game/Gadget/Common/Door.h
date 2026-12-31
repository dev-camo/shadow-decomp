#ifndef GAME_GADGET_COMMON_DOOR_H
#define GAME_GADGET_COMMON_DOOR_H

#include "Game/Common/CharCommand.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/Render.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

struct RpClump;

namespace Door {

/* The gadget parameters in the order of the descriptor's table (names from the table's strings),
 * shared by the DOOR, MORPHDOOR and BASE DOOR descriptors. The constructor stores the table's
 * default values. */
struct SetDoorParams {
    /* The values of type, named after the tables' labels "type : normal" and "type : key". */
    enum Type { TYPE_NORMAL = 0, TYPE_KEY = 1, TYPE_COUNT = 2 };

    SetDoorParams()
        : type(TYPE_NORMAL), model(0), width(100.0f), height(100.0f), depth(100.0f), x(0.0f),
          y(0.0f), z(0.0f) {}

    /* 0x00 */ s32 type; /* Type */
    /* 0x04 */ s32 model;
    /* The collision box's sizes and its offset from the gadget's position: the box is centred
     * height above (x, y, z). */
    /* 0x08 */ float width;
    /* 0x0C */ float height;
    /* 0x10 */ float depth;
    /* 0x14 */ float x;
    /* 0x18 */ float y;
    /* 0x1C */ float z;
};
CHECK_SIZEOF(SetDoorParams, 0x20);

/* Door::SetDoor (class name from RTTI; the gadget's descriptor is "DOOR"): a door that shows the
 * model of DOOR.BIN that its "model" parameter selects and keeps a collision box. A key door
 * (TYPE_KEY) waits until the switch of its com id is on (SwitchManager) and then opens for good; a
 * normal door opens while the collision object has hits and closes again once they are gone.
 * Opening and closing play the model's motions and the sounds with the name of the model and
 * "_open", "_openend", "_close" and "_closestart" behind it (behaviour inferred). Member names and
 * the names of the methods are inferred from the code. */
class SetDoor : public Gadget {
  public:
    /* The values of m_state (names inferred, the words as in SetBaseDoor). */
    enum State {
        STATE_START = 0, /* after ReadOwner, until the next update */
        STATE_LOCKED = 1,
        STATE_CLOSED = 2,
        STATE_OPEN = 3,
        /* A key door whose switch is on: it plays the opening motion and stays open. */
        STATE_UNLOCKED = 4,
        STATE_OPENING = 5,
        STATE_CLOSING = 6
    };

    /* The numbers of the motions of a model entry. Their names in the doors' .MTP files end in
     * "_open" or "_op" and in "_close" or "_cl". */
    enum Motion { MOTION_OPEN = 1, MOTION_CLOSE = 2 };

    /* What PlayStateSound plays, named after the suffixes in its code: "_open", "_close",
     * "_openend" and "_closestart". */
    enum Sound { SOUND_OPEN = 1, SOUND_CLOSE = 2, SOUND_OPEN_END = 3, SOUND_CLOSE_START = 4 };

    SetDoor(Task *parent, SetAdapter *owner);
    virtual ~SetDoor();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);
    /* Enters state (name inferred). */
    virtual void SetState(State state);
    /* Plays the motion on the selected model entry (name inferred). */
    virtual void PlayMotion(Motion motion);
    /* True once the motion that PlayMotion started has ended (name inferred). */
    virtual bool IsMotionFinished();
    /* Switches the model to the entry index and attaches the character info to it (name
     * inferred). */
    virtual void ChangeModel(int index);
    /* Plays the sound with the name of the model and the suffix that sound selects, when the
     * model's file has one, at the door's position plus the sound's offset (name inferred). */
    virtual void PlayStateSound(Sound sound);

    /* Creates the gadget under the Gadget root and initialises it (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests DOOR.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Binds OnCommand to the character info's command unit, loads the model and creates the
     * collision box (name inferred). */
    void Init();
    /* Copies the owner's position, rotation, parameters and com id into the gadget and returns to
     * STATE_START (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info, turned about the y axis by the character info's
     * rotation (name inferred). */
    void UpdateModelMatrix();
    /* True while a player is in the collision box (name inferred). */
    bool IsTouched();
    /* The character info's command handler: a SetTransparentCommand passes its alpha to the model's
     * SetOpacity when it is below 1 and calls the model's ResetOpacity otherwise, and sets or
     * clears bit 0x100 of the word of the selected model entry's collision object that
     * GetRangeFlags returns (name inferred). */
    void OnCommand(CharCommand &command);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x48 */ SetDoorParams m_params;
    /* The "model" parameter, stored as read; a reset with another value clamps it to the entry
     * count and passes it to the model lookup. */
    /* 0x68 */ s32 m_modelIndex;
    /* 0x6C */ State m_state;
    /* 0x70 */ GadgetBuilder::GadgetData *m_gadgetData; /* the data of the model's file */
    /* 0x74 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x7C */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF(SetDoor, 0x80);

/* Door::SetMorphDoor (class name from RTTI; the gadget's descriptor is "MORPHDOOR"): a SetDoor
 * with the MORPHDOOR.BIN model that also draws the clump of a .DFF file through a draw layer.
 * Opening and closing morph that clump over m_morphTime instead of playing model motions, and it
 * plays no sounds and keeps its model entry. Member names and the names of the methods are
 * inferred from the code. */
class SetMorphDoor : public SetDoor {
  public:
    /* The values of m_morphState (names inferred). */
    enum MorphState { MORPH_RUNNING = 0, MORPH_FINISHED = 1 };

    SetMorphDoor(Task *parent, SetAdapter *owner, const char *clumpFile, const char *dmaFile,
                 float morphTime, float drawRadius);
    virtual ~SetMorphDoor();
    virtual void UpdateBody(float dt);
    virtual void SetState(State state);
    virtual void PlayMotion(Motion motion);
    virtual bool IsMotionFinished();
    virtual void ChangeModel(int index) {}
    virtual void PlayStateSound(Sound sound) {}

    /* Creates the gadget under the Gadget root with the drape clump and initialises it (name
     * inferred). */
    static void Create(SetAdapter *owner);
    /* Requests MORPHDOOR.BIN and PR0302DRAPE.DMA (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Loads the clump, the draw layer, the model and the collision box (name inferred). */
    void Init();
    /* The draw layer's callback: draws the clump at the character info, turned by its rotation,
     * when a sphere of m_drawRadius around it is in view (name inferred). */
    void OnDraw(RednerDrawArgs &args);

    /* 0x80 */ const char *m_clumpFile;
    /* 0x84 */ const char *m_dmaFile;
    /* 0x88 */ float m_morphTime;
    /* 0x8C */ float m_drawRadius;
    /* 0x90 */ RpClump *m_clump;
    /* 0x94 */ boost::shared_ptr<Render> m_layer;
    /* 0x9C */ Motion m_motion; /* the motion that PlayMotion started */
    /* 0xA0 */ MorphState m_morphState;
    /* 0xA4 */ float m_morphTimer;
};
CHECK_SIZEOF(SetMorphDoor, 0xA8);

} // namespace Door

#endif
