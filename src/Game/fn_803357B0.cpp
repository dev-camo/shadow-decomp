#include "Game/AttackCallbackContainer.h"
#include "Game/BossCtrlUnit.h"
#include "Game/BossVarParam.h"
#include "Game/MotionCallbackContainer.h"
#include "Game/SecretKey.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkPtrList_80028B30.h"
#include "Game/fn_8011BE9C.h"
#include "Game/fn_804157E8_motion_control.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"

/* The file's name is a placeholder (its first function's address). The definitions are in reverse
 * address order: the compiler emits a file's non-inline functions from last to first. The weak
 * copies it keeps (boost::function and shared_ptr helpers, and the empty
 * MotionCallbackContainer slot) follow the code. */

boost::function1<void, _stMtnCallbackParam &> MotionCallbackContainer::fn_8033637C() {
    return boost::bind(&MotionCallbackContainer::fn_803365D4, this, _1);
}

AttackCallback AttackCallbackContainer::fn_80335FFC() {
    return boost::bind(&AttackCallbackContainer::fn_80233574, this, _1);
}

AttackCallback AttackCallbackContainer::fn_80335D6C() {
    return boost::bind(&AttackCallbackContainer::fn_80233578, this, _1);
}

AttackCallback AttackCallbackContainer::fn_80335A80() {
    return boost::bind(&AttackCallbackContainer::fn_8023357C, this, _1);
}

/* unit must come from new: the shared pointer the list keeps deletes it. m_ctrlUnits must point
 * to a live list. */
void BossVarParam::AddCtrlUnit(BossCtrlUnit *unit) {
    m_ctrlUnits->PushBack(boost::shared_ptr<BossCtrlUnit>(unit));
}

/* fn_803358C0, fn_80335894 and fn_80335844 are global functions with placeholder names; what
 * they do is read from the code. callback and param must point to live objects. */

/* Returns true when callback holds no target. */
bool fn_803358C0(const boost::function1<void, _stMtnCallbackParam &> *callback) {
    return callback->empty();
}

/* Calls callback with param when it holds a target. */
void fn_80335894(const boost::function1<void, _stMtnCallbackParam &> *callback,
                 _stMtnCallbackParam &param) {
    if (!callback->empty()) {
        (*callback)(param);
    }
}

/* Motion node callback: param->argument is the boost::function that a MotionCallbackContainer
 * binding was stored in (see _stMtnCallbackParam); a null argument or an empty function does
 * nothing. */
void fn_80335844(_stMtnCallbackParam *param) {
    boost::function1<void, _stMtnCallbackParam &> *callback =
        static_cast<boost::function1<void, _stMtnCallbackParam &> *>(param->argument);
    if (callback != NULL && !fn_803358C0(callback)) {
        fn_80335894(callback, *param);
    }
}

void fn_80335808(u32 *value) {
    *value = lbl_8057D6A0.field_0x88.field_0x8;
    if (lbl_8057D6A0.field_0xA8.field_0x9) {
        fn_8011BE14();
    }
}

void fn_803357F4(u32 *value) {
    *value = lbl_8057D6A0.field_0x88.field_0x8;
}

u32 fn_803357B8(const u32 *value) {
    if (lbl_8057D6A0.field_0xA8.field_0x9) {
        return 0;
    }
    return fn_8011BE9C();
}

u32 fn_803357B0(const u32 *value) {
    return *value;
}
