#ifndef GAME_UNKMANAGER_80109D64_H
#define GAME_UNKMANAGER_80109D64_H

#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include <vector>
#include "layout_check.h"

class MessageTask;
class UnkMessageData_80049E1C;

/* A 12-byte record of the manager's vector (placeholder name). fn_801FAF00 passes records holding
 * its id argument, its second argument and a running index to fn_801FAD90; fn_801FAAC8 compares
 * 1000 times the first word plus 100 times the second with the id it is given (behaviour inferred
 * from the bodies). */
struct UnkMessageRequest_801FAF00 {
    /* 0x0 */ s32 field_0x0;
    /* 0x4 */ s32 field_0x4;
    /* 0x8 */ s32 field_0x8;
};
CHECK_SIZEOF(UnkMessageRequest_801FAF00, 0xC);

/* The object that fn_80109D64 returns (placeholder name; the original class is unknown): a static
 * object that fn_80109D64 constructs on first use and registers for destruction. Its constructor
 * (0x801FB180, USA (GUPE8P)) constructs the vector and the weak pointer, then calls 0x801FBDA8 with
 * 0x40, whose error message is "vector::reserve length error". Its destructor (0x80109DD0) only
 * destroys the weak pointer and the vector. The HINTRING gadget passes it to fn_801FAF00 and
 * fn_801FAAC8. */
class UnkManager_80109D64 {
  public:
    UnkManager_80109D64();

    /* 0x00 */ std::vector<UnkMessageRequest_801FAF00> field_0x0;
    /* fn_801FAF00 locks it and passes the object to fn_80049E1C (type inferred). */
    /* 0x0C */ boost::weak_ptr<UnkMessageData_80049E1C> field_0xC;
    /* The three words of the record MessageTask shows; -1 in field_0x14 when none is shown.
     * fn_801FAAC8 compares ids with 1000 times field_0x14 plus 100 times field_0x18. */
    /* 0x14 */ s32 field_0x14;
    /* 0x18 */ s32 field_0x18;
    /* 0x1C */ s32 field_0x1C;
    /* The id fn_801FABE4 and MessageTask pass to fn_801D517C, and MessageTask's last id for
     * fn_801D51A0 (-1 after fn_801FB0BC). */
    /* 0x20 */ s32 field_0x20;
    /* fn_801FAC44 and fn_801FAF00 return -1 when this word is non-zero; fn_801FAAA4 decrements it
     * and fn_801FAAB4 increments it. */
    /* 0x24 */ s32 field_0x24;
    /* fn_801FAF00 returns -1 when the found entry's word at 0x8 is less than this word. */
    /* 0x28 */ s32 field_0x28;
    /* MessageTask's constructor and StageAction::FlashbackAction::FlashbackAction set it to 1;
     * while it is set, MessageTask shows records with fn_80049BC0 instead of only looking them up
     * with fn_80049E1C. */
    /* 0x2C */ u8 field_0x2C;
    /* While it is set, MessageTask uses the third row of its placement table (meaning unknown).
     * StageAction::FlashbackAction::FlashbackAction sets it to 1, and its destructor and
     * fn_801FB0BC clear it. */
    /* 0x2D */ u8 field_0x2D;
    /* The task fn_801FB0BC creates; fn_801FAFFC marks it finished (flag 0x01) and clears this
     * pointer. */
    /* 0x30 */ MessageTask *field_0x30;
    /* The size is the extent of the static object in .bss (0x8057FA58-0x8057FA90 in the USA build);
     * whether its last bytes are padding is not established. */
    /* 0x34 */ u8 field_0x34[0x38 - 0x34];

  private:
    /* Copying has not been recovered. */
    UnkManager_80109D64(const UnkManager_80109D64 &);
    UnkManager_80109D64 &operator=(const UnkManager_80109D64 &);
};
CHECK_SIZEOF(UnkManager_80109D64, 0x38);
CHECK_OFFSETOF(UnkManager_80109D64, field_0x14, 0x14);
CHECK_OFFSETOF(UnkManager_80109D64, field_0x18, 0x18);
CHECK_OFFSETOF(UnkManager_80109D64, field_0x24, 0x24);
CHECK_OFFSETOF(UnkManager_80109D64, field_0x28, 0x28);
CHECK_OFFSETOF(UnkManager_80109D64, field_0x2C, 0x2C);
CHECK_OFFSETOF(UnkManager_80109D64, field_0x2D, 0x2D);
CHECK_OFFSETOF(UnkManager_80109D64, field_0x30, 0x30);

extern "C" {
/* Marks the manager's MessageTask finished (flag 0x01) and forgets it when there is one, then
 * resets the manager's weak pointer (requires manager non-null; behaviour from its body). */
void fn_801FAFFC(UnkManager_80109D64 *manager);
/* Calls fn_801FAFFC, stores data in the manager's weak pointer, creates a MessageTask under the
 * task at m_levels[21] of fn_80046178's manager and resets the manager's state words (requires
 * manager non-null; behaviour from its body; the parameter type follows the weak_ptr copy
 * assignment it calls). */
void fn_801FB0BC(UnkManager_80109D64 *manager,
                 const boost::weak_ptr<UnkMessageData_80049E1C> &data);
}

#endif
