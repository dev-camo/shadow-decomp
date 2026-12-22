#ifndef GAME_COMMANDCOLLISION_H
#define GAME_COMMANDCOLLISION_H

#include "Game/Gadget.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/GadgetCharCollision.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class GadgetCharInfo;

namespace CommandCollision {

/* The parameter block of a CommandCollision gadget (name inferred): the 0x18 bytes that the
 * constructor and ResetFromOwner copy from the owner (fn_800C9DBC). The E_P_COLI, E_B_COLI and
 * BK_TANK_COLI gadgets, which create CommandCollision objects, describe six parameters: "X", "Y",
 * "Z", "type" and two floats whose labels depend on the type. CommandCollision passes the first
 * three to its box probe as the size; the gadgets' callbacks read the others (member names
 * inferred from the labels, placeholders for the two floats). */
struct Params {
    /* Matching workaround: declared here and defined inline only in src/Game/CommandCollision.cpp
     * so other translation units that include this header (such as BKTankColi.cpp) keep their
     * original anonymous @NNN numbering. Other translation units must not call this constructor
     * directly unless it is moved back to the header. Revisit if another caller needs it. */
    Params();

    /* 0x00 */ float m_x;
    /* 0x04 */ float m_y;
    /* 0x08 */ float m_z;
    /* 0x0C */ s32 m_type;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
};
CHECK_SIZEOF(Params, 0x18);

/* What CommandCollision passes to its callback (class name from the RTTI name of the bound
 * callback, "void (*)(CommandCollision::Args &)"): the arguments of its own collision callback,
 * its parameter block and its flags (0x80260078-0x80260090). The three members are addresses;
 * the bytes do not show whether they are pointers or references, and the member names are
 * inferred. */
struct Args {
    /* 0x0 */ ColliDetectArgs *m_detectArgs;
    /* 0x4 */ Params *m_params;
    /* 0x8 */ UnkBitFlags_80014E04 *m_flags;
};
CHECK_SIZEOF(Args, 0xC);

/* The callback that the gadget file installs. */
typedef boost::function1<void, Args &> Callback;
CHECK_SIZEOF(Callback, 0xC);

/* The class of CommandCollision's callback member (placeholder name: the binary does not name it).
 * Like UnkCallbackSlot_800F5980, it has a function1 as its one member, at offset 0: its
 * constructor (0x80260A5C) only runs function1's default constructor (0x80260A8C) and its
 * destructor (0x80260338) only destroys the function1 (0x8025E344), passing -1 as for a member. */
class UnkCallbackSlot_8025E1BC {
  public:
    /* Matching workaround: the constructor, destructor, IsEmpty and Invoke are declared here and
     * defined inline only in src/Game/CommandCollision.cpp so other translation units including
     * this header (such as BKTankColi.cpp) keep their original anonymous @NNN numbering; only
     * CommandCollision.cpp calls them, and other translation units must not call them directly
     * unless their definitions are moved into this header. Revisit if another caller needs them. */
    UnkCallbackSlot_8025E1BC();
    ~UnkCallbackSlot_8025E1BC();

    /* Assigns callback to the member and returns the slot (behaviour inferred: it calls function1's
     * assignment with the slot as this). */
    UnkCallbackSlot_8025E1BC &fn_8025E1BC(const Callback &callback) {
        m_callback = callback;
        return *this;
    }

    /* Returns true when no callback is installed (name inferred). */
    bool IsEmpty() const;

    /* Invokes m_callback with args when non-empty (name inferred). */
    void Invoke(Args &args);

    /* 0x00 */ Callback m_callback;
};
CHECK_SIZEOF(UnkCallbackSlot_8025E1BC, 0xC);

/* CommandCollision::CommandCollision (class name from RTTI, with Gadget as its base): a gadget
 * with a box probe sized from its parameters. OnColliDetect (0x8026003C) forwards collision hits
 * to m_callback with an Args struct pointing to the detect args, m_params and m_flags while
 * m_callback is non-empty and bit 0 of m_flags is clear. UpdateBody advances m_state:
 * - 0: advances to state 1.
 * - 1: when m_comId > 0 and fn_8016904C(UnkManager_800CB69C::Instance(), m_comId) == 1, sets bit 0
 *   of m_flags; when bit 0 of m_flags is set, advances to state 2.
 * - 2: calls fn_8015A794(this) and sets bit 0 of Task::m_flags.
 * Member and helper names are inferred. */
class CommandCollision : public Gadget {
  public:
    /* Requires owner != 0 (passed directly to fn_800C9DBC and ReadOwner) and that
     * WorldSingleton::Instance() returns a live probe world. The creation calls fn_8015CB88
     * (m_charInfo), fn_800C7C34 (box probe) and fn_8015B8C4 (m_handle, with non-null
     * m_handle->m_probe) must all succeed because the constructor and ReadOwner dereference them
     * without null checks. The collision callback installed on m_handle binds raw this, so it must
     * only run while this CommandCollision instance is alive. arg2 is forwarded to fn_800C7C34 when
     * creating the box probe (the E_P_COLI gadget passes 8, E_B_COLI and BK_TANK_COLI pass 7;
     * meaning unknown). */
    CommandCollision(Task *parent, UnkGadgetOwner_800C9CD0 *owner, int arg2);
    virtual ~CommandCollision();
    virtual void UpdateBody(float dt);  /* 0x802601EC */
    virtual void fn_800CBC1C(float dt); /* 0x802601C0 */
    /* Requires owner != 0 (forwarded to ReadOwner). If m_handle is non-null, requires
     * m_handle->m_probe != 0 before resizing the box probe and refreshing the handle target. */
    virtual void ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner); /* 0x8026015C */

    /* Copies position, rotation, m_params and m_comId from owner, resets m_state to 0 and clears
     * m_flags (name inferred). Requires owner != 0 and m_charInfo != 0. */
    void ReadOwner(UnkGadgetOwner_800C9CD0 *owner);
    /* Probe collision callback installed on m_handle (name inferred). Constructs a stack-local
     * Args pointing to args, m_params and m_flags and passes it to m_callback while m_callback is
     * non-empty and bit 0 of m_flags is clear. Borrowed pointers in Args remain valid only for
     * the duration of the callback call. */
    void OnColliDetect(ColliDetectArgs &args);

    /* 0x30 */ UnkCallbackSlot_8025E1BC m_callback;
    /* 0x3C */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x44 */ boost::shared_ptr<GadgetCharCollision> m_handle; /* of the box probe */
    /* 0x4C */ Params m_params;
    /* 0x64 */ s32 m_state;
    /* The callback receives its address; the gadget files' callbacks set bit 0. */
    /* 0x68 */ UnkBitFlags_80014E04 m_flags;
    /* 0x6C */ s32 m_comId; /* the owner's com id (fn_800C9E50) */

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
