#ifndef GAME_UNKMODEL_8022F058_H
#define GAME_UNKMODEL_8022F058_H

#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {
class TVehicleBase;
} // namespace Vehicle

/* The descriptor records that UnkModel_8022F058's constructor reads (placeholder names, after the
 * first static instances, the Air Wing model's at USA (GUPE8P) 0x804CD558-0x804CD5E4; the field
 * roles are inferred from the constructor's code at 0x8023037C, 0x8022F54C, 0x8022F2DC and
 * 0x8022F154). */

/* One motion of a group (0xC bytes). The constructor resolves field_0x0 to a motion id through
 * fn_80012608 (with the model's resource key) and adds field_0x4; a negative field_0x0 gives the
 * id 0xFFFF. field_0x8 is the index of the motion that the model plays when this one ends. */
struct UnkModelPart_804CD594 {
    /* 0x0 */ s32 field_0x0;
    /* 0x4 */ s32 field_0x4;
    /* 0x8 */ s32 field_0x8;
};
CHECK_SIZEOF(UnkModelPart_804CD594, 0xC);

/* One clump of the model (0x14 bytes). field_0x4 is the resource index of the clump, which the
 * constructor clones; field_0x0 is the id of the frame of the first clump that it is attached to.
 * A negative id skips the lookup, and an id whose lookup finds no frame gets the same fallback:
 * the clump is attached to the model's root frame. field_0x8 is the resource index of its motion
 * set (negative: not animated); field_0xC and field_0x10 are its motions and their count. */
struct UnkModelGroup_804CD5D0 {
    /* 0x00 */ s32 field_0x00;
    /* 0x04 */ s32 field_0x04;
    /* 0x08 */ s32 field_0x08;
    /* 0x0C */ const UnkModelPart_804CD594 *field_0x0C;
    /* 0x10 */ s32 field_0x10;
};
CHECK_SIZEOF(UnkModelGroup_804CD5D0, 0x14);

/* Three values for one motion (0xC bytes): when the motion changes, the model passes the entry for
 * the new motion to the owner's character in a command, adding the descriptor's resource offset to
 * each value that is not negative. */
struct UnkModelCommand_804CD558 {
    /* 0x0 */ s32 field_0x0;
    /* 0x4 */ s32 field_0x4;
    /* 0x8 */ s32 field_0x8;
};
CHECK_SIZEOF(UnkModelCommand_804CD558, 0xC);

/* The model descriptor (0x1C bytes). field_0x00/field_0x04 are the clumps and their count;
 * field_0x08/field_0x0C are frame ids of the first clump and their count, which the model looks
 * up. field_0x10 has one command entry per motion; it may be null (no commands). The model keeps
 * the pointer without copying the table (USA (GUPE8P) 0x8023043C-0x80230440), so a table must stay
 * alive as long as the model and have an entry for every motion index the model plays. Only when
 * it is set does the constructor compute the resource offset added to the commands: fn_80012608's
 * result for field_0x14 less field_0x18. The bird vehicles' models and the vehicle code at USA
 * (GUPE8P) 0x8020E5B0 each pass their own static descriptor. */
struct UnkModelDesc_804CD5E4 {
    /* 0x00 */ const UnkModelGroup_804CD5D0 *field_0x00;
    /* 0x04 */ s32 field_0x04;
    /* 0x08 */ const u32 *field_0x08;
    /* 0x0C */ s32 field_0x0C;
    /* 0x10 */ const UnkModelCommand_804CD558 *field_0x10;
    /* 0x14 */ s32 field_0x14;
    /* 0x18 */ s32 field_0x18;
};
CHECK_SIZEOF(UnkModelDesc_804CD5E4, 0x1C);

/* Opaque 0x4-byte inner vehicle model wrapper (placeholder name; constructor 0x8022F058,
 * destructor 0x8022EF9C). Its methods forward through a 0x6C-byte inner object at 0x0. */
class UnkModel_8022F058 {
  public:
    UnkModel_8022F058(Vehicle::TVehicleBase *owner, int arg1, const UnkModelDesc_804CD5E4 *desc);
    ~UnkModel_8022F058();

    void fn_8022EC24(int arg0);
    bool fn_8022EC48();
    void fn_8022EC6C();
    void fn_8022EC90();
    float fn_8022EEC4();
    Fn8040Matrix34 *fn_8022EEE8(int index);
    void fn_8022EF30(int anim, float blend);
    void fn_8022EF54(float dt);
    void fn_8022EF78(const Fn8040Vector3 *position, const UnkRotation3 *rotation);

    /* 0x0 */ void *field_0x0;
};
CHECK_SIZEOF(UnkModel_8022F058, 0x4);

#endif
