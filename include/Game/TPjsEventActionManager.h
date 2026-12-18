#ifndef GAME_TPJSEVENTACTIONMANAGER_H
#define GAME_TPJSEVENTACTIONMANAGER_H

#include "Game/Task.h"
#include "layout_check.h"

/* TPjsEventActionData (class name from RTTI): a base class of TPjsEventActionManager. The manager's
 * RTTI base list gives it offset 0, the same as Task, so it has no data members and no virtual
 * functions; its member functions are unknown. TPjsEventActionScene's RTTI base list (USA
 * 0x8052BA10) also names it at offset 0, so that class, which has no source yet, derives from
 * this one too. */
class TPjsEventActionData {};
/* An empty class has size 1 on its own; as a base of the manager it takes no room. */
CHECK_SIZEOF(TPjsEventActionData, 0x1);

/* TPjsEventActionManager (class name from RTTI): the 0x90-byte task that fn_8017430C creates
 * (USA 0x80174330-0x80174350). Its RTTI base list names Task and then TPjsEventActionData, both at
 * offset 0, which is what the compiler writes when the empty class is the first base and Task the
 * second. Its vtable (USA 0x8052BA7C) has Task's two slots. Its constructor (USA 0x80173B10) and
 * its own members are not mapped. */
class TPjsEventActionManager : public TPjsEventActionData, public Task {
  public:
    virtual ~TPjsEventActionManager();
    virtual void Update(float dt);

    /* Event state polled by StageAction::GoalAction (5 = ready/playing; meaning inferred). */
    /* 0x28 */ s32 field_0x28;
    /* 0x2C */ u8 field_0x2C[0x34 - 0x2C];
    /* StageTriggerEventTask's Update starts its fade only while it is clear (meaning unknown). */
    /* 0x34 */ u8 field_0x34;
    /* 0x35 */ u8 field_0x35[0x4C - 0x35];
    /* Player index (0 or 1) stored by StageAction::ShowAction (meaning inferred). */
    /* 0x4C */ s32 field_0x4C;
    /* 0x50 */ u8 field_0x50[0x90 - 0x50];
};
CHECK_SIZEOF(TPjsEventActionManager, 0x90);

/* The object that fn_801723E0 returns (placeholder name; USA 0x80580208 in .bss). Only its first
 * word is mapped; the size is unknown. */
class UnkObject_801723E0 {
  public:
    /* fn_8017430C stores the manager it creates here. */
    /* 0x00 */ TPjsEventActionManager *field_0x0;
};
/* Checks only the mapped prefix, not the object's size. */
CHECK_SIZEOF(UnkObject_801723E0, 0x4);

/* Returns obj's manager (inferred helper, name inferred). Matching workaround: StageAction::GoalAction
 * and StageTriggerEventTask's Update read the manager through a null-checked copy (a branch that
 * yields 0 when the pointer is null), which a plain member read does not produce. Revisit if the
 * original accessor (perhaps a smart pointer's get) is identified. */
inline TPjsEventActionManager *GetEventActionManager(UnkObject_801723E0 *obj) {
    return obj->field_0x0 != 0 ? obj->field_0x0 : 0;
}

extern "C" {
/* Returns the address of the object at USA 0x80580208, which it stores in a static pointer on the
 * first call (behaviour inferred from its body). */
UnkObject_801723E0 *fn_801723E0(void);
/* Allocates and starts a TPjsEventActionManager for eventId on obj->field_0x4 when non-null,
 * storing the created manager in obj->field_0x0 (USA 0x8017430C; requires obj to be non-null). */
void fn_8017430C(UnkObject_801723E0 *obj, int eventId);
/* Stops/clears the active TPjsEventActionManager on obj (USA 0x801742E0; requires obj non-null). */
void fn_801742E0(UnkObject_801723E0 *obj);
/* Sets pause/hold state on a TPjsEventActionManager (USA 0x80172F48; requires manager non-null). */
void fn_80172F48(TPjsEventActionManager *manager, bool arg1);
/* Calls UnkManager_80044254::FadeIn on the fade with value and arg2. The float and the integer
 * arrive in different registers, so the code does not show which parameter comes first. */
void fn_80173834(float value, int arg2);
/* Calls UnkManager_80044254::FadeOut on the fade with value, arg2 and arg3. As for fn_80173834, the
 * code does not show where the float stands among the parameters. */
void fn_80173878(float value, int arg2, int arg3);
}

#endif
