#ifndef GAME_TESTEFFBELT_H
#define GAME_TESTEFFBELT_H

#include "Game/DebugDisp.h"
#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Player {
class PlayerBase;
}
struct UnkPlayerRecord_800A2FC8;

/* Passes object and value on to fn_803563D0, which queues the shadow that object describes
 * (behaviour from its body). BossCtrlUnit_Shadow::Update calls it. */
extern "C" void fn_802DE99C(UnkPlayerRecord_800A2FC8 *object, float value);

namespace Test {

/* The 0x24-byte object that holds an EffBelt's points and draws them (placeholder name; its class
 * is unknown). Defined in Game/TestEffBelt.cpp. */
class UnkEffBeltObject_802DE6E8;

/* Test::EffBelt (class name and base from RTTI; its task name is "Eff::Belt"): a task that draws a
 * tube through the last positions it was given, in the colour it was created with. A stopped belt
 * fades out and then marks itself finished. The parent is the task that UnkLayerManager_80046178
 * holds at m_levels[8]. The meanings of the constructor arguments are inferred from the object at
 * 0x28: pointCount is the capacity of the ring of points, which keeps at most pointCount - 1 of
 * them, and width is the tube's radius (the length of each cross section's offset, unless the
 * section collapses: see AddPoint in Game/TestEffBelt.cpp). Adding points needs a positive
 * pointCount and a successful allocation; neither is checked. The belt of Game/PlayerEffect.cpp
 * passes 0x3C, a colour from the player's character table and its own float. */
class EffBelt : public Task {
  public:
    /* A belt without a player (signature inferred: the code at USA (GUPE8P) 0x8029DA08 passes an
     * int, a colour and a float). */
    EffBelt(int pointCount, const UnkDebugColor_802E0E84 &color, float width);
    /* A belt that is hidden while player's fn_80073A20 returns true. */
    EffBelt(const boost::weak_ptr<Player::PlayerBase> &player, int pointCount,
            const UnkDebugColor_802E0E84 &color, float width);
    virtual ~EffBelt();
    /* Fades the belt out after Stop and marks the task finished once its colour's first byte
     * reaches 0 (unless the flag lbl_805EE1DC is set), then draws it. */
    virtual void Update(float dt);

    /* Starts the fade-out (name inferred). */
    void Stop();
    /* Adds position as the newest point (name and const reference inferred: the callers pass a
     * player's position and a temporary vector). */
    void AddPoint(const Fn8040Vector3 &position);

  private:
    /* Set by both constructors from a new expression whose result is not tested; every member
     * function uses it without a null test. */
    /* 0x28 */ boost::scoped_ptr<UnkEffBeltObject_802DE6E8> m_impl;
};
CHECK_SIZEOF(EffBelt, 0x30);

} // namespace Test

#endif
