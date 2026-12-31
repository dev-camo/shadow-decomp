#ifndef GAME_GADGET_COMMON_CATCHSTICK_H
#define GAME_GADGET_COMMON_CATCHSTICK_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

/* CatchStick (class name from RTTI; the gadget's descriptor is "CATCHSTICK"): a character info
 * whose command handler does nothing, a collision object made by CreateCapsule with half of the
 * "length" parameter and 2 as its two floats, and a line of length "length" through the character
 * info's position along its own z axis. The collision callback sends each player that touches the
 * collision object a Player::TouchLineCommand with the gadget's character info and line, unless the
 * player's last movement was more than 12 away from the line (see SendTouchLine in CatchStick.cpp;
 * behaviour inferred). Method and member names are inferred. */
class CatchStick : public Gadget {
  public:
    CatchStick(Task *parent, SetAdapter *owner);
    virtual ~CatchStick();
    /* Updates m_charCollision with dt; there is no null test. */
    virtual void UpdateBody(float dt);
    /* Re-reads the owner and places the line; when m_charCollision is not null, also passes the
     * collision object's SetSize 2, 0, half of m_length and -2, calls m_charCollision's DrawDebug
     * and draws the line as a debug line. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* The descriptor's load hook; does nothing (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position and its rotation, converted from degrees to radians
     * (SetAdapter::GetRotation), into the character info, and the owner's parameters into m_length
     * when the owner's parameter size is 4 (SetAdapter::GetParams; otherwise m_length keeps its
     * value). */
    void ReadOwner(SetAdapter *owner);
    /* Sets the line's ends to the points (0, 0, 1) and (0, 0, -1) transformed by the matrix of
     * the character info's position, its y, x and z rotations and the scales 0, 0 and half of
     * m_length, so the line runs half of m_length to either side of the position. */
    void UpdateLine();
    /* The character info's command handler; it does nothing. */
    void OnCommand(CharCommand &command);
    /* The collision callback: sends the players that touch the stick a Player::TouchLineCommand
     * (ForEachPlayerCharacterHit, SendTouchLine). */
    void OnCollision(GadgetColliDetectArgs &args);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ float m_length; /* the "length" parameter */
    /* 0x3C */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x44 */ boost::shared_ptr<Sonicteam::System::Geometry::Line> m_line;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(CatchStick, 0x50);

#endif
