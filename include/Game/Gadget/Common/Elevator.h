#ifndef GAME_GADGET_COMMON_ELEVATOR_H
#define GAME_GADGET_COMMON_ELEVATOR_H

#include "Game/Common/CharCommand.h"
#include "Game/Gadget/GadgetBuilderCrashInfoCtrl.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class ColliDetectArgs;

namespace Elevator {

/* The gadget's parameters, in the order of the descriptor's table (names from its strings). The
 * constructor stores 0 in all of them; the table gives "distance" 10, "speed" 0.5 and "range" 100
 * as their first floats (their defaults, inferred). */
struct ElevatorParams {
    ElevatorParams() : model(0), distance(0.0f), speed(0.0f), range(0.0f) {}

    /* 0x0 */ s32 model;      /* the id of the crash info in the model's file */
    /* 0x4 */ float distance; /* the signed y offset of the destination from the start */
    /* 0x8 */ float speed;    /* 30 * speed is the movement per second */
    /* 0xC */ float range;    /* the distance at which the nearest character counts as away */
};
CHECK_SIZEOF(ElevatorParams, 0x10);

/* Elevator::Elevator (class name from RTTI; the gadget's descriptor is "ELEVATOR"): a platform of
 * ELEVATOR.BIN that moves along y between its start and a destination "distance" from it
 * (behaviour inferred):
 * - In STATE_START (set by ReadOwner, which the constructor and ResetFromOwner call) the next
 *   update enters STATE_WAITING, to wait for the switch of its com id, when the id is > 0,
 *   otherwise STATE_AT_START.
 * - In STATE_AT_START or STATE_TO_START, a RideCommand enters STATE_TO_DESTINATION.
 * - In STATE_TO_DESTINATION and STATE_AT_DESTINATION, an update in which the nearest character is
 *   "range" or more away horizontally (IsNearestAway) enters STATE_TO_START and ends there without
 *   moving; the movement back to the start begins on a later update.
 * Method, member and constant names are inferred, and so are the parameters' pointer, reference
 * and const spellings. */
class Elevator : public Gadget {
  public:
    /* The values of m_state (names inferred from what each state does). */
    enum State {
        STATE_START = 0,
        STATE_WAITING = 1,        /* until the com id's switch reports 1 */
        STATE_AT_START = 2,       /* at the start */
        STATE_AT_DESTINATION = 3, /* at the destination */
        STATE_TO_START = 4,       /* moving back to the start */
        STATE_TO_DESTINATION = 5  /* moving to the destination */
    };

    /* The bits of m_hitFlags (name inferred). */
    enum Flag {
        /* Set by OnCollision when a player touches the elevator; cleared at the start of every
         * update, before the model and the particle control are advanced and the state runs.
         * STATE_WAITING enters STATE_TO_DESTINATION instead of STATE_AT_START when it is set as the
         * switch reports 1. */
        FLAG_TOUCHED = 0
    };

    /* Builds the character info with its command unit and handler (OnCommand), reads the owner
     * (ReadOwner) and loads the model's file. Without a crash info for the "model" parameter it
     * calls Gadget::Deactivate and finishes the task, otherwise it sets up the model (SetupModel)
     * and calls UpdateModelMatrix. */
    Elevator(Task *parent, SetAdapter *owner);
    virtual ~Elevator();
    /* Clears FLAG_TOUCHED, advances the model and the particle control by dt (each when there is
     * one) and runs the state (see the class comment). When there is a model and no particle
     * control yet, STATE_START also tries to create one (CreateGadgetParticleCtrl gives a null
     * pointer when its allocation fails) and passes GadgetUtility::AddPartToParticleCtrl and a weak
     * pointer to it to the model's ForAllParts; then it calls its PlayRefExternal(-1) when there is
     * one. STATE_TO_DESTINATION changes the character info's y by dt * 30 * "speed", subtracting it
     * when "distance" < 0 and adding it otherwise; STATE_TO_START changes it the other way. When y
     * goes past the target y (strictly: < it while subtracting, > it while adding; the target is
     * start y + "distance" or the start y; NaN never passes), it is set to it, the state becomes
     * STATE_AT_DESTINATION or STATE_AT_START and m_endSound is passed to AudioManager::Play;
     * otherwise m_loopSound is passed to AudioManager::Play. Both then call UpdateModelMatrix. */
    virtual void UpdateBody(float dt);
    /* Rereads the owner (ReadOwner) and places the model; without a model it returns there. When
     * the "model" parameter has changed, it releases the particle control and the model
     * (ReleaseModel) and sets the model up again, or returns when there is no crash info for the
     * new value. Then it draws a debug line from the character info's position to that position
     * with "distance" added to y, and a debug cylinder at the position with half length 10, radius
     * "range" and the character info's rotation with 90 degrees added to its x component, and calls
     * the model's DrawDebug. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root when its allocation succeeds. */
    static void Create(SetAdapter *owner);
    /* Requests ELEVATOR.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position and rotation (converted to radians) into the character info, the
     * owner's parameters into m_params only when their size is sizeof(ElevatorParams), 0x10
     * (SetAdapter::GetParams), and its com id into m_comId (SetAdapter::GetComId); enters
     * STATE_START and keeps the position in m_start. */
    void ReadOwner(SetAdapter *owner);
    /* When there is a model, places it at the character info's position, turned about y by its
     * rotation. */
    void UpdateModelMatrix();
    /* Whether the nearest character info (PlayerManager::GetNearestPlayer) still exists and is
     * "range" or more away from the character info, measured without the y components (the
     * comparison of the squared distance with the square of "range" is true for equality). False
     * when there is none. */
    bool IsNearestAway();
    /* The character info's command handler: a RideCommand enters STATE_TO_DESTINATION from
     * STATE_AT_START or STATE_TO_START. Other commands and states are ignored. */
    void OnCommand(CharCommand &command);
    /* Creates the crash info for the "model" parameter and the model that it names. When it names a
     * collision too, sets that up and installs OnCollision as the model's collision callback. The
     * results of CreateModel and EnableCollisionSetting are not tested. m_endSound and m_loopSound
     * become the sounds with the name of the crash sound and "_end" or "_loop" behind it, or
     * 0xFFFF, which AudioManager does not play, when there is none. */
    void SetupModel();
    /* Calls the model's DisableAllCollisionSettings and DeleteAllModels without testing the model
     * pointer and releases the crash info. */
    void ReleaseModel();
    /* The model's collision callback: sets FLAG_TOUCHED when a player touches the elevator. */
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetBuilder::CrashInfoCtrl> m_crashInfo;
    /* 0x48 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x50 */ GadgetBuilder::GadgetData *m_gadgetData; /* the data of the model's file */
    /* The "model" parameter at construction or at the last accepted reload (never read here). */
    /* 0x54 */ s32 m_loadedModelIndex;
    /* 0x58 */ ElevatorParams m_params;
    /* 0x68 */ State m_state;
    /* 0x6C */ Vector3 m_start;     /* the position ReadOwner read */
    /* 0x78 */ s32 m_comId;         /* the owner's com id (SetAdapter::GetComId) */
    /* 0x7C */ u16 m_endSound;      /* passed to AudioManager::Play on arrival */
    /* 0x7E */ u16 m_loopSound;     /* passed to AudioManager::Play while moving */
    /* 0x80 */ BitSet32 m_hitFlags; /* Flag bits */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(Elevator, 0x88);
CHECK_SIZEOF_PS2(Elevator, 0x90);

} // namespace Elevator

#endif
