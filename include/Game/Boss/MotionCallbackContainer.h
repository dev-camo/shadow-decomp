#ifndef GAME_BOSS_MOTIONCALLBACKCONTAINER_H
#define GAME_BOSS_MOTIONCALLBACKCONTAINER_H

#include "boost/function.hpp"
#include "layout_check.h"

struct _stMtnCallbackParam;

/* MotionCallbackContainer (class name from RTTI, with no bases): a base class whose only member is
 * its vtable pointer. The two virtual functions are declared in the order of its vtable
 * (0x8055D38C); the class has no virtual destructor, and the member names are inferred. The first
 * implementation is empty and inline: its copy (0x803365D4) lies among the weak functions of
 * BossVarParam.cpp, between sp_counted_base_impl's destructor and dispose. The second (0x8033637C)
 * binds the first to this (the pointer to member at 0x8055D318 selects vtable offset 8) and returns
 * the binding as a 0xC-byte object, whose constructor (0x80336418) clears three words and then
 * stores the binding; the function1 return type is inferred from that. The RTTI name of the
 * binding's type in the DOL contains boost::_mfi::mf1<void, MotionCallbackContainer,
 * _stMtnCallbackParam &>, which gives the first function's signature. */
class MotionCallbackContainer {
  public:
    virtual void OnMotionCallback(_stMtnCallbackParam &param) {}
    virtual boost::function1<void, _stMtnCallbackParam &> GetMotionCallback();
};
CHECK_SIZEOF(MotionCallbackContainer, 0x4);

/* The motion node callback that calls the CallbackSlot<void, _stMtnCallbackParam &> passed as its
 * registered argument (defined in BossVarParam.cpp; name inferred). */
void DispatchMotionCallback(_stMtnCallbackParam *param);

#endif
