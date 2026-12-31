#ifndef GAME_GADGET_GADGETCOMMAND_H
#define GAME_GADGET_GADGETCOMMAND_H

#include "Game/Common/CharCommand.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The commands of the gadgets (class names from RTTI, with GadgetCommand::GadgetCommand as their
 * base), in the order of their numbers. The gadgets E_P_COLI, E_B_COLI and BK_TANK_COLI
 * (EscapePlaneColi.cpp, EggBalloonColi.cpp and BKTankColi.cpp) send them when a player or the ride
 * touches their collision. The controller of the ride receives them (EscapePlaneController,
 * EggBalloonController or BKTankController).
 *
 * The constructors are defined in their classes here (inferred), and the destructors are implicit,
 * except GadgetCommand's: the original has one copy of each, after the first function in the link
 * that needs it, where an inline function's out-of-line copy goes. MoveStartCommand's and
 * MoveEndCommand's copies and vtables are in the file of E_P_COLI, AttackStartCommand's and
 * AttackEndCommand's in that of E_B_COLI. No constructor is expanded at its uses, because each
 * calls the inline constructor of the base class. The comment at a function gives its address in
 * USA (GUPE8P), for a constructor the address of the copy.
 *
 * The names of the parameters and the members are inferred. The place of the floats among the
 * parameters is from the North American Xbox release (0x1D1740, 0x1D1780, 0x1DF580 and
 * 0x1DF5D0). */
namespace GadgetCommand {

/* GadgetCommand::GadgetCommand (class name from RTTI, with CharCommand as its only base). The
 * destructor and GetName are in GadgetCommand.cpp, with the vtable. */
class GadgetCommand : public CharCommand {
  public:
    /* The types of these commands, with the names of the table that GetName searches. An
     * enumeration in the original too: the number in a row of that table is a word in the GameCube
     * releases (0x8015D720) and a half-word in the PS2 release (SLUS-21261, 0x3FEBE8), as the
     * enumerations of the two compilers are, and the constructor narrows its argument for
     * CharCommand's (0x8025E760). */
    enum Type { TYPE_MOVE_START = 0x301, TYPE_MOVE_END, TYPE_ATTACK_START, TYPE_ATTACK_END };

    GadgetCommand(Type type, int priority) : CharCommand(type, priority) {} /* 0x8025E758 */
    virtual ~GadgetCommand();                                               /* 0x8015D6AC */
    virtual const char *GetName() const;                                    /* 0x8015D708 */
};
CHECK_SIZEOF(GadgetCommand, 0x14);

/* The ride goes on after a MoveEndCommand. The gadgets give both commands the same parameter, but
 * no receiver reads this one's time. */
class MoveStartCommand : public GadgetCommand {
  public:
    MoveStartCommand(float time, int priority)
        : GadgetCommand(TYPE_MOVE_START, priority), m_time(time) {} /* 0x8025E798 */

    /* 0x14 */ float m_time;
};
CHECK_SIZEOF(MoveStartCommand, 0x18);

/* The ride stops for a time in seconds or, when the time is not above 0, until a command lets it go
 * on. The gadgets label their parameter "sec" in the first case and "no timer" in the second. */
class MoveEndCommand : public GadgetCommand {
  public:
    MoveEndCommand(float waitTime, int priority)
        : GadgetCommand(TYPE_MOVE_END, priority), m_waitTime(waitTime) {} /* 0x8025E704 */

    /* 0x14 */ float m_waitTime;
};
CHECK_SIZEOF(MoveEndCommand, 0x18);

/* The balloon attacks for m_time seconds, with a shot or a bomb every m_interval seconds (nothing
 * leaves it with KIND_FAN). When it attacks in the same way already, the time is added to what is
 * left. Only E_B_COLI sends this command and AttackEndCommand; EggBalloonController passes both on
 * to the EGG_BALLOON gadget. */
class AttackStartCommand : public GadgetCommand {
  public:
    /* The attacks, named after E_B_COLI's labels ("RightGun Attack", "LeftGun Attack", "BombAttack"
     * and "FanAttack"). */
    enum Kind { KIND_RIGHT_GUN = 0, KIND_LEFT_GUN = 1, KIND_BOMB = 2, KIND_FAN = 3 };

    /* 0x8027399C */
    AttackStartCommand(int kind, float time, float interval, int priority)
        : GadgetCommand(TYPE_ATTACK_START, priority), m_kind(kind), m_time(time),
          m_interval(interval) {}

    /* 0x14 */ int m_kind; /* Kind */
    /* 0x18 */ float m_time;
    /* 0x1C */ float m_interval;
};
CHECK_SIZEOF(AttackStartCommand, 0x20);

/* The balloon ends its attack. The meaning of the float is not known: E_B_COLI passes 0, and no
 * receiver reads it. */
class AttackEndCommand : public GadgetCommand {
  public:
    AttackEndCommand(float value, int priority)
        : GadgetCommand(TYPE_ATTACK_END, priority), field_0x14(value) {} /* 0x80273948 */

    /* 0x14 */ float field_0x14;
};
CHECK_SIZEOF(AttackEndCommand, 0x18);

} // namespace GadgetCommand

/* PlayCommonEffect (name inferred) creates effect id of the common effects and returns it. The
 * pointer is empty when no effect was created (behaviour from the bodies). */

/* At position, turned by the angles of the opposite of direction (LaunchEffectAtDirection). */
boost::weak_ptr<Effect::System::EffectElement> PlayCommonEffect(const Vector3 *position,
                                                                const Vector3 *direction, int id);
/* The same with the direction (0, 1, 0). */
boost::weak_ptr<Effect::System::EffectElement> PlayCommonEffect(const Vector3 *position, int id);
/* At a copy of matrix (LaunchEffectAtMatrix); the SECRETDOOR gadget passes a frame's world
 * matrix. */
boost::weak_ptr<Effect::System::EffectElement> PlayCommonEffect(const Matrix34 *matrix, int id);

#endif
