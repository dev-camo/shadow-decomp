#ifndef GAME_GADGET_COMMON_BALLOON_H
#define GAME_GADGET_COMMON_BALLOON_H

#include "Game/Gadget/Gadget.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Common/VacuumObject.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Balloon {

/* The values of the "type" parameter, named after the descriptor's value labels "straight",
 * "roundtrip" and "circle". */
enum { TYPE_STRAIGHT = 0, TYPE_ROUNDTRIP = 1, TYPE_CIRCLE = 2 };

/* The gadget parameters in the order of the BALLOON descriptor's table, whose entry names give the
 * member names. Only ReadOwner (called by the constructor and by ResetFromOwner) writes them, and
 * only when the owner's parameter block is 0x1C bytes (SetAdapter::GetParams compares the size at
 * 0x800C9DD4). */
struct BalloonParams {
    /* The values of the "item" parameter, named after the descriptor's value labels "item : Ring5"
     * to "item : Blank": what the balloon gives. An enumeration in the original too:
     * VacuumBalloon::m_item is a word in the GameCube releases (USA (GUPE8P) 0x800E675C) and a
     * single byte in the PS2 release (SLUS-21261, 0x32C634), as the enumerations of the two
     * compilers are. */
    enum Item {
        ITEM_RING5 = 0,
        ITEM_RING10 = 1,
        ITEM_RING20 = 2,
        ITEM_BARRIER = 3,
        ITEM_HEAT_BARRIER = 4,
        ITEM_MAGNET_BARRIER = 5,
        ITEM_UNBEATEN = 6,
        ITEM_BLANK = 7
    };

    /* 0x00 */ s32 type;     /* TYPE_ values */
    /* 0x04 */ s32 item;     /* Item */
    /* 0x08 */ float sec;    /* the duration of "straight", the period of the other types */
    /* 0x0C */ float radius; /* the radius of "circle" */
    /* "X", "Y" and "Z": the offset from the owner's position that "straight" moves to and
     * "roundtrip" moves to and back. */
    /* 0x10 */ float x;
    /* 0x14 */ float y;
    /* 0x18 */ float z;
};
CHECK_SIZEOF(BalloonParams, 0x1C);

/* Balloon::Balloon (class name from RTTI; the gadget's descriptor is "BALLOON"): the model of
 * BALLOON.BIN on a character info, with a Target, that gives an item to the character that touches
 * it, attacks it or pulls it in (behaviour inferred). ReadOwner and the constructor set m_state to
 * STATE_START; the first update after that starts the movement that "type" selects and resets
 * m_timer to 0. In the three moving states each update adds dt to m_timer first. A "straight"
 * balloon (STATE_STRAIGHT) sits at the owner's position plus m_velocity times m_timer and goes to
 * STATE_DONE in the update in which m_timer becomes > "sec" (the position is not changed in that
 * update; a NaN never compares greater). A "roundtrip" balloon (STATE_ROUNDTRIP) goes from the
 * owner's position to the owner's position plus X, Y, Z and back, and a "circle" balloon
 * (STATE_CIRCLE, for every "type" other than TYPE_STRAIGHT and TYPE_ROUNDTRIP) circles the owner's
 * position at "radius" about the y axis; both reset m_timer to 0 when it becomes > "sec".
 * STATE_DONE calls SetAdapter::Deactivate on the owner when there is one (Gadget::Deactivate) and
 * finishes the task. OnCollision, OnDamage and OnCommand set STATE_DONE when the balloon is used
 * (see each). Method and member names are inferred from the code. */
class Balloon : public Gadget {
  public:
    /* m_state values (names inferred from what each state does). */
    enum State { STATE_START, STATE_STRAIGHT, STATE_ROUNDTRIP, STATE_CIRCLE, STATE_DONE };

    Balloon(Task *parent, SetAdapter *owner);
    virtual ~Balloon();
    /* Advances the model by dt when there is one, acts on m_state (see the class comment) and then
     * calls UpdateModels. The model update comes first and runs the model's collision callbacks,
     * so when OnCollision sets STATE_DONE there, the state switch of the same update acts on it. */
    virtual void UpdateBody(float dt);
    /* Calls ReadOwner and UpdateModels; then, when there is a model, calls its DrawDebug and queues
     * a debug shape: for TYPE_CIRCLE a cylinder at the character info's position, turned 90 degrees
     * about x, with half length 5 and the "radius" parameter, and for any other "type" a line from
     * the character info's position to that position plus X, Y, Z. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root; nothing is constructed when the allocation
     * fails. */
    static void Create(SetAdapter *owner);
    /* Requests BALLOON.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position and rotation into the character info, copies the owner's
     * parameter block into m_params when its size is 0x1C (see BalloonParams) and sets m_state to
     * STATE_START. */
    void ReadOwner(SetAdapter *owner);
    /* When there is a model, gives it the identity matrix moved to the character info's position
     * and turned about y by the character info's y rotation; then, when there is a Target, moves it
     * to the character info's position. */
    void UpdateModels();
    /* The model's collision callback: gives the "item" to the first player that touches the balloon
     * (ForEachPlayerHit, GiveItem), whatever m_state is, and sets STATE_DONE. */
    void OnCollision(ColliDetectArgs &args);
    /* The damage callback of the model's part "col". In the three moving states a bullet or an
     * explosion bursts the balloon, and so does an attack whose attack object no longer exists: the
     * attacker, when there is one, is given the "item" (GiveItem), m_state becomes STATE_DONE and
     * the result is ATTACK_RESULT_DESTROYED. Every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The character info's command handler. Only a VacuumCommand is handled: when there is a model,
     * it calls the model's DisableAllCollisionSettings, creates a VacuumBalloon with the command, a
     * copy of the model pointer and the "item" parameter at the character info's position and
     * rotation (CreateVacuumBalloon) and resets m_model; then, with or without a model, m_state
     * becomes STATE_DONE. */
    void OnCommand(CharCommand &command);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<Target> m_target;
    /* 0x48 */ BalloonParams m_params;
    /* 0x64 */ State m_state;
    /* For "straight", set by the first update in STATE_START: the unit vector of X, Y, Z (the zero
     * vector when its length is below 1e-6) times the length of X, Y, Z divided by "sec", or times
     * that length itself when "sec" is 0. */
    /* 0x68 */ Vector3 m_velocity;
    /* 0x74 */ float m_timer;
    /* For "roundtrip" and "circle", set by the first update in STATE_START: 360 divided by "sec" (0
     * when "sec" is 0), in degrees per second. */
    /* 0x78 */ float m_angularSpeed;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(Balloon, 0x80);
CHECK_SIZEOF_PS2(Balloon, 0x90);

/* Balloon::VacuumBalloon (class name from RTTI, with VacuumObject as its only base): the balloon's
 * model while a character pulls it in (inferred from the names). Update places the model, when
 * there is one, at the object's position and rotation, shrunk as the pull progresses, and
 * OnArrived gives the item to the character info that pulls it in (behaviour inferred). */
class VacuumBalloon : public VacuumObject {
  public:
    VacuumBalloon(VacuumCommand *command, boost::shared_ptr<GadgetModelInfo> model,
                  BalloonParams::Item item);
    virtual ~VacuumBalloon();
    /* Advances the base object; then, when the model is not null, places the model at the
     * object's position (GetPosition) turned by its rotation (GetRotation: y, then x, then z) and
     * scaled on all three axes by 1 - (1 - e) * t, where e is g_vacuumTargetSize / 15 (computed at
     * startup) and t is GetProgress clamped to [0, 1], and advances the model by
     * dt. */
    virtual void Update(float dt);
    /* Gives m_item to the character info of GetOwner while that exists (GiveItem, with the object's
     * position). */
    virtual void OnArrived();

    /* 0x08 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x10 */ BalloonParams::Item m_item;
};
CHECK_SIZEOF(VacuumBalloon, 0x14);

} // namespace Balloon

#endif
