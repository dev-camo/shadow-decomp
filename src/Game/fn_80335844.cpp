#include "Game/AttackCallbackContainer.h"
#include "Game/BossCtrlUnit.h"
#include "Game/BossVarParam.h"
#include "Game/Callback.h"
#include "Game/MotionCallbackContainer.h"
#include "Game/UnkPtrList_80028B30.h"
#include "Game/MotionControl.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"

/* The file's name is a placeholder (its first function's address). The definitions are in reverse
 * address order: the compiler emits a file's non-inline functions from last to first. The weak
 * copies it keeps (boost::function and shared_ptr helpers, and the empty
 * MotionCallbackContainer slot) follow the code. */

boost::function1<void, _stMtnCallbackParam &> MotionCallbackContainer::GetMotionCallback() {
    return boost::bind(&MotionCallbackContainer::OnMotionCallback, this, _1);
}

AttackCallback AttackCallbackContainer::GetHitBeforeCallback() {
    return boost::bind(&AttackCallbackContainer::OnHitBefore, this, _1);
}

AttackCallback AttackCallbackContainer::GetHitAfterCallback() {
    return boost::bind(&AttackCallbackContainer::OnHitAfter, this, _1);
}

AttackCallback AttackCallbackContainer::GetDamageCallback() {
    return boost::bind(&AttackCallbackContainer::OnDamage, this, _1);
}

/* unit must come from new: the shared pointer the list keeps deletes it. m_ctrlUnits must point
 * to a live list. */
void BossVarParam::AddCtrlUnit(BossCtrlUnit *unit) {
    m_ctrlUnits->PushBack(boost::shared_ptr<BossCtrlUnit>(unit));
}

/* Motion node callback (name inferred): param->argument is the callback in which the function of
 * a MotionCallbackContainer was stored (see _stMtnCallbackParam). Nothing happens when it is null
 * or empty. */
void DispatchMotionCallback(_stMtnCallbackParam *param) {
    CallbackSlot<void, _stMtnCallbackParam &> *callback =
        static_cast<CallbackSlot<void, _stMtnCallbackParam &> *>(param->argument);
    if (callback != NULL && !callback->IsEmpty()) {
        (*callback)(*param);
    }
}
