#ifndef GAME_GADGET_COMMON_COMMANDCOLLISION_H
#define GAME_GADGET_COMMON_COMMANDCOLLISION_H

#include "Game/System/Callback.h"
#include "Game/Common/CullingGroup.h"
#include "Game/Gadget/Gadget.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class GadgetCharInfo;

namespace CommandCollision {

/* The parameter block of a CommandCollision gadget (name inferred): the 0x18 bytes that the
 * constructor and ResetFromOwner copy from the owner (SetAdapter::GetParams). The E_P_COLI,
 * E_B_COLI and BK_TANK_COLI gadgets, which create CommandCollision objects, describe six
 * parameters: "X", "Y", "Z", "type" and two floats whose labels depend on the type.
 * CommandCollision passes the first three to its collision box as the size; the gadgets' callbacks
 * read the others (member names inferred from the labels). */
struct Params {
    Params() : m_x(1.0f), m_y(1.0f), m_z(1.0f), m_type(0), m_time(1.0f), m_value(0.0f) {}

    /* 0x00 */ float m_x;
    /* 0x04 */ float m_y;
    /* 0x08 */ float m_z;
    /* 0x0C */ s32 m_type;
    /* The label is "sec" or, up to 0, "no timer"; for the type "SetPos" it is "route". */
    /* 0x10 */ float m_time;
    /* The label is "speed" for the type "Accelerate" ("Speed" in BK_TANK_COLI), "rate(0.0 - 1.0)"
     * for "SetPos" and otherwise "attack timer" (E_B_COLI) or "Not in Use". */
    /* 0x14 */ float m_value;
};
CHECK_SIZEOF(Params, 0x18);

/* Bit indices in CommandCollision::m_flags (name inferred from UpdateBody, OnColliDetect and the
 * gadget callbacks). */
enum Flag {
    /* Set by a gadget callback on a hit, or by UpdateBody when m_comId's switch is on; stops
     * further callback forwarding and advances STATE_ACTIVE to STATE_FINISHED. */
    FLAG_TRIGGERED = 0
};

/* What CommandCollision passes to its callback (class name from the RTTI name of the bound
 * callback, "void (*)(CommandCollision::Args &)"): the arguments of its own collision callback, its
 * parameter block and its flags (0x80260078-0x80260090). The three members are addresses; the bytes
 * do not show whether they are pointers or references, and the member names are inferred. */
struct Args {
    /* 0x0 */ ColliDetectArgs *m_detectArgs;
    /* 0x4 */ Params *m_params;
    /* 0x8 */ BitSet32 *m_flags;
};
CHECK_SIZEOF(Args, 0xC);

/* The callback that the gadget file installs. */
typedef boost::function1<void, Args &> Callback;
CHECK_SIZEOF(Callback, 0xC);

/* CommandCollision::CommandCollision (class name from RTTI, with Gadget as its base): a gadget with
 * a collision box sized from its parameters. OnColliDetect (0x8026003C) forwards collision hits to
 * m_callback with an Args struct pointing to the detect args, m_params and m_flags while m_callback
 * is non-empty and FLAG_TRIGGERED is clear. UpdateBody advances m_state:
 * - STATE_START: advances to STATE_ACTIVE.
 * - STATE_ACTIVE: when m_comId > 0 and its switch is on (SwitchManager), sets FLAG_TRIGGERED; when
 *   FLAG_TRIGGERED is set, advances to STATE_FINISHED.
 * - STATE_FINISHED: calls Deactivate() and finishes the task.
 * Member and helper names are inferred. */
class CommandCollision : public Gadget {
  public:
    /* m_state values (names inferred from UpdateBody and ReadOwner). */
    enum State { STATE_START = 0, STATE_ACTIVE = 1, STATE_FINISHED = 2 };

    /* Requires owner != 0 (passed directly to SetAdapter::GetParams and ReadOwner). The creation
     * calls CreateGadgetCharInfo (m_charInfo), CreateBox (collision box) and
     * CreateGadgetCharCollision (m_charCollision, with non-null m_charCollision->m_colli) must all
     * succeed because the constructor and ReadOwner dereference them without null checks. The
     * collision callback installed on m_charCollision binds raw this, so it must only run while
     * this CommandCollision instance is alive. group is the culling group of the collision box: the
     * E_P_COLI gadget passes CULLING_GROUP_8, E_B_COLI and BK_TANK_COLI pass
     * CULLING_GROUP_GADGET. */
    CommandCollision(Task *parent, SetAdapter *owner, int group);
    virtual ~CommandCollision();
    virtual void UpdateBody(float dt);  /* 0x802601EC */
    virtual void UpdateDebug(float dt); /* 0x802601C0 */
    /* Requires owner != 0 (forwarded to ReadOwner). If m_charCollision is non-null, requires
     * m_charCollision->m_colli != 0 before resizing the collision box and calling m_charCollision's
     * DrawDebug. */
    virtual void ResetFromOwner(SetAdapter *owner); /* 0x8026015C */

    /* Copies position, rotation, m_params and m_comId from owner, resets m_state to STATE_START and
     * clears m_flags (name inferred). Requires owner != 0 and m_charInfo != 0. */
    void ReadOwner(SetAdapter *owner);
    /* Collision callback installed on m_charCollision (name inferred). Constructs a stack-local
     * Args pointing to args, m_params and m_flags and passes it to m_callback while m_callback is
     * non-empty and FLAG_TRIGGERED is clear. Borrowed pointers in Args remain valid only for the
     * duration of the callback call. */
    void OnColliDetect(ColliDetectArgs &args);

    /* 0x30 */ CallbackSlot<void, Args &> m_callback;
    /* 0x3C */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x44 */ boost::shared_ptr<GadgetCharCollision> m_charCollision; /* of the collision box */
    /* 0x4C */ Params m_params;
    /* 0x64 */ State m_state;
    /* The callback receives its address; the gadget files' callbacks set FLAG_TRIGGERED. */
    /* 0x68 */ BitSet32 m_flags; /* Flag bits */
    /* 0x6C */ s32 m_comId;      /* the owner's com id (SetAdapter::GetComId) */

  private:
    /* Copying is unrecovered: an implicit copy would duplicate the task links (declared only, as
     * in C++03). */
    CommandCollision(const CommandCollision &);
    CommandCollision &operator=(const CommandCollision &);

    static const char *s_name;
};
CHECK_OFFSETOF(CommandCollision, m_callback, 0x30);
CHECK_OFFSETOF(CommandCollision, m_params, 0x4C);
CHECK_SIZEOF(CommandCollision, 0x70);

} // namespace CommandCollision

#endif
