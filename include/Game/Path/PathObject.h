#ifndef GAME_PATH_PATHOBJECT_H
#define GAME_PATH_PATHOBJECT_H

#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;
class CharInfo;

/* PathObject (class name from RTTI, with no bases): by the RTTI strings, the base class of
 * EggBalloon::SetEggBalloon, EscapePlane::SetEscapePlane and BKTank::SetBKTank, which have a copy
 * of its RTTI name each. Its vtable (0x80529B78) has six null (pure virtual) slots after the
 * destructor; its destructor and its three other virtual functions are inline, and the copies the
 * link keeps are those in EggBalloon.cpp (0x80147844, 0x80147900, 0x80147904, 0x80147908):
 * SetEscapePlane's vtable (0x80549B58) uses the last of them. All three controllers keep a
 * PathObject in a shared pointer and call Finalize from their destructors; EggBalloonController
 * and EscapePlaneController call Resume from their Resume methods (BKTankController has no Resume
 * and SetBKTank::Resume is empty), and EggBalloonController passes each
 * GadgetCommand::AttackStartCommand and AttackEndCommand that its command handler receives to
 * OnCommand when the object is present (0x80273D9C, 0x80273DBC). Method names and signatures are
 * inferred from the subclasses and controllers; the empty bodies say nothing about the parameters
 * of UnkSlot7. */
class PathObject {
  public:
    virtual ~PathObject() {}
    /* Advances the object by dt. */
    virtual void Update(float dt) = 0;
    /* Builds the character info and the model and resets the state. */
    virtual void Initialize() = 0;
    /* Cleans up before the controller releases the object (called by all three controllers'
     * destructors). */
    virtual void Finalize() = 0;
    /* Places the model. */
    virtual void UpdateModelMatrix() = 0;
    virtual bool IsFinished() = 0;
    virtual boost::weak_ptr<CharInfo> GetCharInfo() = 0;
    virtual void UnkSlot7() {}
    /* Replays stage-resume effects (called by EggBalloonController::Controller::Resume and
     * EscapePlaneController::Controller::Resume). */
    virtual void Resume() {}
    virtual void OnCommand(CharCommand &command) {}
};
CHECK_SIZEOF(PathObject, 0x4);

#endif
