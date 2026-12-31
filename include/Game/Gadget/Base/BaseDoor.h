#ifndef GAME_GADGET_BASE_BASEDOOR_H
#define GAME_GADGET_BASE_BASEDOOR_H

#include "Game/Gadget/Common/Door.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

struct _stMtnPlayWork;

namespace Door {

/* Door::SetBaseDoor (class name from RTTI; the gadget's descriptor is "BASE DOOR"): a door made of
 * two models from BASEDOOR.BIN, the entry its "model" parameter selects (m_model; its name in the
 * file ends in "_negative" or "_close") and the entry 1000 above it (m_motionModel; "_active" or
 * "_open"), which plays the opening and closing motions. Only one of them is shown at a time
 * (ShowModels). Its parameters have the names, order and layout of the DOOR gadget's, so it uses
 * SetDoorParams and its Type. A key door waits until the switch of its com id is on (SwitchManager)
 * and then opens for good; a normal door (TYPE_NORMAL) starts opening in an update in which a
 * player is in its collision box (see OnCollision; FLAG_TOUCHED in m_flags), and once it is open,
 * it starts closing in the first update without one. Member names, method names and the method
 * signatures (argument and return types, const qualifiers) are inferred from the code, except
 * OnCollision's type, which the RTTI of its boost::bind callback gives. */
class SetBaseDoor : public Gadget {
  public:
    /* State values (names inferred from UpdateBody and ReadOwner). */
    enum State {
        STATE_START = 0,
        STATE_LOCKED = 1,
        STATE_CLOSED = 2,
        STATE_OPENING = 3,
        STATE_OPEN = 4,
        /* A key door whose switch is on: it plays the opening motion and stays open. */
        STATE_UNLOCKED = 5,
        STATE_CLOSING = 6
    };

    /* Bit indices in m_flags (names inferred from UpdateBody and OnCollision). */
    enum Flag {
        /* Set by OnCollision, cleared at the start of each UpdateBody. */
        FLAG_TOUCHED = 0,
        /* Set in STATE_OPENING and STATE_CLOSING, where the door plays SE_Z8073_MOVINGWALL_LP. A
         * key door opens without it. */
        FLAG_MOVING = 1
    };

    /* The numbers of the motions of m_motionModel's entries. Their names in the .MTP files end in
     * "_op" or "_o" and in "_cl" or "_c". */
    enum Motion { MOTION_OPEN = 1, MOTION_CLOSE = 2 };

    /* Which of the two door models ShowModels displays (enum and enumerator names inferred;
     * single-byte enumeration in the PS2 release (SLUS-21261) at 0x514934 (andi 0xff)). */
    enum ModelState { MODEL_CLOSED = 0, MODEL_OPEN = 1 };

    /* Reads the owner's parameters (SetAdapter::GetParams copies them only when the owner's block
     * is 0x20 bytes), creates the character info, loads the models and shows m_model, creates the
     * collision box and wraps it in m_charCollision, whose collision callback is OnCollision, and
     * then reads the owner and places the models. */
    SetBaseDoor(Task *parent, SetAdapter *owner);
    virtual ~SetBaseDoor();
    /* Clears FLAG_TOUCHED and passes dt to the updates of m_charCollision (which runs OnCollision
     * for the collision object's hits and so may set the bit again), of the two models and of
     * m_particleCtrl, whichever are not null. While FLAG_MOVING is set it plays
     * SE_Z8073_MOVINGWALL_LP at the character info. Then, by m_state (each step only when its
     * condition holds):
     * - STATE_START: enters STATE_LOCKED for a key door and STATE_CLOSED otherwise; when m_model is
     *   not null, creates m_particleCtrl (CreateGadgetParticleCtrl, which returns an empty pointer
     *   when its allocation fails) and walks the model's parts with GadgetModelInfo::ForAllParts,
     *   passing GadgetUtility::AddPartToParticleCtrl a weak pointer to m_particleCtrl (empty when
     *   m_particleCtrl is): GadgetUtility::AddPartToParticleCtrl adds each part's clump to it when
     *   it exists. Then passes -1 to m_particleCtrl's PlayRefExternal when it exists; when
     *   m_motionModel is not null, does the same with m_motionParticleCtrl (without the
     *   PlayRefExternal call).
     * - STATE_LOCKED: when the switch of m_comId is on, enters STATE_UNLOCKED and shows
     *   m_motionModel, requests MOTION_OPEN, passes -1 to m_motionParticleCtrl's Play and calls
     *   m_particleCtrl's Hide (each only when that object exists) and plays SE_Z8060_DOORUNLOCKED.
     *   STATE_UNLOCKED has no step.
     * - STATE_CLOSED: when FLAG_TOUCHED is set, shows m_motionModel, requests MOTION_OPEN, makes
     *   the same two particle control calls as STATE_LOCKED, enters STATE_OPENING and sets
     *   FLAG_MOVING.
     * - STATE_OPENING: when m_motionModel's motion has ended (GadgetModelInfo::IsMotionEnd), enters
     *   STATE_OPEN, clears FLAG_MOVING and plays SE_Z8071_METALDOOR2.
     * - STATE_OPEN: when FLAG_TOUCHED is clear, requests MOTION_CLOSE of m_motionModel (when it
     *   exists), enters STATE_CLOSING and sets FLAG_MOVING.
     * - STATE_CLOSING: when m_motionModel's motion has ended, enters STATE_CLOSED, shows m_model,
     *   sets the start frame of m_model's motion to -1 when that motion is alive and locks, calls
     *   m_particleCtrl's Show (when it exists), clears FLAG_MOVING and plays SE_Z8071_METALDOOR2.
     * Last it places the models (UpdateModelMatrix). STATE_OPENING calls m_motionModel, and
     * STATE_CLOSING calls m_motionModel and m_model, without checking them. */
    virtual void UpdateBody(float dt);
    /* Reads the owner and places the models. When the "model" parameter then differs from
     * m_modelIndex, takes it as m_modelIndex, releases m_particleCtrl and the models, loads the new
     * models, shows m_model and places the models again. Then, when m_model is not null, calls its
     * UpdateMotion and DrawDebug, and when m_charCollision is not null, moves its collision object
     * to the box given by the parameters (as the constructor does) and calls its DrawDebug. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests BASEDOOR.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root. */
    static void Create(SetAdapter *owner);

    /* With MODEL_CLOSED shows m_model and hides m_motionModel, with MODEL_OPEN the other way
     * round. The collision of the shown model is switched on and that of the hidden one off
     * (EnableCollision and DisableCollision with the model's entry and -1). Each model is used
     * only when it is not null; other values do nothing. */
    void ShowModels(ModelState state);
    /* Releases both models and m_motion. */
    void ReleaseModels();
    /* Loads both models from BASEDOOR.BIN (entries index and index + 1000), tries to attach the
     * character info to each of them and keeps in m_motion the weak pointer to m_motionModel's
     * motion control that GetMotionPlayWork returns. The attachments can fail without effect:
     * EnableCollisionSetting returns false when the character info has expired or no entry has the
     * id, and with a motion id also when it finds no motion for that; m_motion is empty when
     * GetMotionPlayWork finds no motion for the entry. When m_model's SetupMotion is true for its
     * entry, calls m_model's EnableMotionYMove and requests its motion 1; m_model's
     * EnableMotionYMove is called again after m_motionModel is loaded. The models are used without
     * null checks. */
    void LoadModels(int index);
    /* The collision callback of the collision box: sets FLAG_TOUCHED when a player is in the
     * box. */
    void OnCollision(ColliDetectArgs &args);
    /* When both models exist, places them at the character info, turned about the y axis by the
     * character info's rotation. The name, and the method not being const, are inferred: the
     * bytes do not show whether the original was const. */
    void UpdateModelMatrix();
    /* Copies the owner's position, rotation, parameters (only when the owner's block is 0x20
     * bytes) and com id into the gadget, returns to STATE_START and clears m_flags. */
    void ReadOwner(SetAdapter *owner);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetModelInfo> m_motionModel;
    /* 0x48 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x50 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl>
        m_particleCtrl; /* m_model's effects */
    /* 0x58 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl>
        m_motionParticleCtrl; /* m_motionModel's effects */
    /* 0x60 */ SetDoorParams m_params;
    /* 0x80 */ State m_state;
    /* 0x84 */ s32 m_modelIndex; /* the entry of m_model; m_motionModel uses m_modelIndex + 1000 */
    /* 0x88 */ s32 m_comId;      /* the owner's com id (SetAdapter::GetComId) */
    /* 0x8C */ boost::weak_ptr<_stMtnPlayWork> m_motion; /* m_motionModel's motion control */
    /* 0x94 */ BitSet32 m_flags;                         /* Flag bits */
};
CHECK_SIZEOF(SetBaseDoor, 0x98);

} // namespace Door

#endif
