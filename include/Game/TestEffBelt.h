#ifndef GAME_TESTEFFBELT_H
#define GAME_TESTEFFBELT_H

#include "Game/ColorARGB.h"
#include "Game/Task.h"
#include "Game/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Player {
class PlayerBase;
}
struct GroundRecord;

/* Passes object and value on to fn_803563D0, which queues the shadow that object describes
 * (behaviour from its body). BossCtrlUnit_Shadow::Update calls it. */
extern "C" void fn_802DE99C(GroundRecord *object, float value);

namespace Test {

/* The 0x24-byte implementation object that holds an EffBelt's points and draws them (class name
 * inferred). Defined in Game/TestEffBelt.cpp. */
class EffBeltImpl;

/* Test::EffBelt (class name and base from RTTI; its task name is "Eff::Belt"): a task that draws a
 * tube through the last positions it was given, in the colour it was created with. A stopped belt
 * fades out and then marks itself finished. It draws in RenderLevel_Add. The meanings of the
 * constructor arguments are inferred from the object at 0x28: pointCount is the capacity of the
 * ring of points, which keeps at most pointCount - 1 of them, and width is the tube's radius (the
 * length of each cross section's offset, unless the section collapses: see AddPoint in
 * Game/TestEffBelt.cpp). Adding points needs a positive pointCount and a successful allocation;
 * neither is checked. The belt of Game/PlayerEffect.cpp passes 0x3C, its own float and a colour
 * from the player's character table. */
class EffBelt : public Task {
  public:
    /* A belt without a player (signature inferred: the code at USA (GUPE8P) 0x8029DA08 passes an
     * int, a float and a colour; their order, here and in the other constructor, is from the North
     * American Xbox release, 0x260980 and 0x2608D0). */
    EffBelt(int pointCount, float width, const ColorARGB &color);
    /* A belt that is hidden while player's IsHidden returns true. */
    EffBelt(const boost::weak_ptr<Player::PlayerBase> &player, int pointCount, float width,
            const ColorARGB &color);
    virtual ~EffBelt();
    /* Fades the belt out after Stop and marks the task finished once its colour's alpha reaches 0
     * (unless the tasks are paused), then draws it. */
    virtual void Update(float dt);

    /* Starts the fade-out (name inferred). */
    void Stop();
    /* Adds position as the newest point (name and const reference inferred: the callers pass a
     * player's position and a temporary vector). */
    void AddPoint(const Vector3 &position);

  private:
    /* Set by both constructors from a new expression whose result is not tested; every member
     * function uses it without a null test. */
    /* 0x28 */ boost::scoped_ptr<EffBeltImpl> m_impl;
};
CHECK_SIZEOF(EffBelt, 0x30);

} // namespace Test

#endif
