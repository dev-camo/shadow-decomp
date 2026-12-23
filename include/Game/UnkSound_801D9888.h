#ifndef GAME_UNKSOUND_801D9888_H
#define GAME_UNKSOUND_801D9888_H

#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct UnkSoundEntry_801D852C;

/* One of the 43 sound slots of the audio manager (placeholder name): the manager keeps them in an
 * array of 0x34-byte elements at its word 0x4 and passes each its index to fn_801D9888. A slot
 * plays one record (field_0x30) on the voice that its field_0x0 selects; each frame the manager
 * calls fn_801D898C, which passes the changes to the manager's sound functions. */
class UnkSound_801D9888 {
  public:
    /* Stops the voice (fn_801D5D48 and fn_801D5E60) and clears the pan, the rear value, the key
     * (field_0x18), the sound id, the countdown, the flags, the update count and the record. */
    void fn_801D88EC();
    /* The frame update. A slot with flag 0x1 starts its sound: it passes the voice's settings
     * (fn_801D5D10 for voices below 0x26), the volume, the pan when flag 0x40 or 0x80 requests it,
     * the pitch, and field_0x1 to field_0x3 with the distance (fn_801D5E98) to the manager, then
     * clears 0x1. Otherwise, while field_0xC counts down, it passes on the volume, pan and pitch
     * changes that the flags request. When field_0xC reaches 0, flag 0x4000 restarts the sound with
     * field_0xE as the new count, and otherwise flag 0x4 stops it. */
    void fn_801D898C();
    /* Passes the pan to the manager: field_0x5 with fn_801D5DF0 in sound mode 2 when it is not 0,
     * otherwise field_0x4 with fn_801D5E28. */
    void fn_801D8FAC();
    /* Returns the pitch shift from the change of the distance to player 0 since the last call: 20
     * times the decrease, clamped to [-6144, 6144], and stores the new distance in field_0x2C (the
     * distance is measured from the origin while player 0 is not there). It returns 0 for the
     * first distance (field_0x2C was 0) and field_0xA unchanged when the last distance was more
     * than 800. */
    s16 fn_801D9068();
    /* Returns the pan, from -127 to 127, from the direction of the sound on the ground plane, seen
     * from the camera (the view of unit 0), scaled down within a distance of 50. It returns 0 in
     * sound modes 1 and 2 and while field_0xA of lbl_8057D6A0.field_0xA8 is set; in mode 2 it also
     * stores 0 through rear when rear is not null. Outside mode 1 and while that byte is clear, the
     * camera manager must have its unit 0: the camera's position is copied (USA 0x801D9290) before
     * the test for mode 2 (0x801D92E0). */
    s8 fn_801D9214(s8 *rear);
    /* Returns the volume for the distance from fn_801D9964: -127 at or beyond field_0x28; otherwise
     * 0 within a distance of 60 and beyond it a fall from 0 (30 in sound mode 2), plus field_0x7,
     * clamped to at least -127 and at most field_0x8 (field_0x8 plus 30 and at most 127 in sound
     * mode 2). */
    s8 fn_801D93FC();
    /* Returns volume moved by the record's percentage of full volume (UnkSoundEntry_801D852C's
     * field_0xA) and clamped to [-127, 127], or volume itself when that is 0 (name inferred). The
     * North American Xbox release has this function at 0x25DCD0 and calls it twice in its version
     * of fn_801D898C. This DOL has no copy left: fn_801D898C, the only caller, expands it. The
     * slot must have a record. */
    s8 AdjustVolume(s8 volume);
    /* Copies position when the slot has a position (flag 0x10) and position is not null. */
    void fn_801D956C(const Vector3 *position);
    /* Sets the countdowns to time (the record's field_0xD when time is 0): with bit 0x4 of flags,
     * field_0xE and flag 0x4000; with bit 0x2, field_0xC and flag 0x2. */
    void fn_801D95A4(u16 flags, s16 time);
    /* True when the slot has a record and a position, the record's bit 0x10 is set and the
     * distance from fn_801D9964 is greater than the record's distance (fn_801D9BCC). */
    bool fn_801D9608();
    /* With bit 0x1 of flags and a position: copies the position and sets flag 0x10, flag 0x40
     * unless bit 0x8 of the record's field_0xE is set, and flag 0x100 with bit 0x20 of flags. */
    void fn_801D9688(u16 flags, const Vector3 *position);
    /* Sets field_0xC to time (the record's field_0xD when time is 0): with bit 0x4 of flags also
     * field_0xE and flag 0x4000, otherwise flag 0x2 with bit 0x2 of flags. */
    void fn_801D9714(u16 flags, s16 time);
    /* Sets the flags to 0x5 (start, then stop at the end of the count). */
    void fn_801D9780();
    /* Sets the slot up for record entry with sound id and arg3 (stored as field_0x3). entry must
     * be a live record: it is read without a null test (USA 0x801D97AC). */
    void fn_801D978C(u16 id, UnkSoundEntry_801D852C *entry, u8 arg3);
    /* Splits field_0x0 into the two numbers passed to the manager's voice functions: above 0x26,
     * field_0x0 - 0x23 and 0, otherwise its high and its low four bits. */
    void fn_801D984C(s8 *high, s8 *low);
    /* Stores voice in field_0x0 unless it is negative, and clears the rest of the slot (field_0x1
     * and field_0x2 to -1). */
    void fn_801D9888(s8 voice);
    /* Clears the slot as fn_801D9888 does and leaves field_0x0 unset. The audio manager passes it
     * to __construct_new_array as the element constructor of its 43 slots (fn_801D6858). */
    UnkSound_801D9888();
    /* Empty (the copy at USA 0x801D681C in Game/AudioManagerTask.cpp). fn_801D6858 passes it to
     * __construct_new_array and the delete[] in fn_801D6760 passes it to __destroy_new_array, so
     * the class declares a destructor: without one the array would be built without a destructor. */
    ~UnkSound_801D9888() {}
    /* Whether there is a record and its field_0xE has flag set. Matching workaround: an inferred
     * inline member (name inferred). fn_801D5288 builds the result as a byte before it tests it
     * (USA (GUPE8P) 0x801D5298 to 0x801D52B4), and fn_801D54F4 still calls that function
     * (0x801D5550 and 0x801D55C4), which the compiler would expand if it contained no call that
     * could be expanded as well. Revisit when a release with a copy turns up. */
    bool HasEntryFlag(u8 flag) const {
        return m_entry != 0 && (m_entry->field_0xE & flag) != 0;
    }

    /* The constant 0x80 that fn_801D898C ORs into field_0x9 when the sound starts (placeholder
     * name: what the bit means is not known). */
    static const u32 s_lbl_805F5E08;

    /* 0x00 */ s8 field_0x0; /* the voice; see fn_801D984C */
    /* 0x01 */ s8 field_0x1; /* the record's field_0x8 */
    /* 0x02 */ s8 field_0x2; /* the record's field_0x9 */
    /* 0x03 */ u8 field_0x3;
    /* 0x04 */ s8 field_0x4;   /* the pan (fn_801D9214) */
    /* 0x05 */ s8 field_0x5;   /* the rear value (fn_801D9214) */
    /* 0x06 */ s8 field_0x6;   /* the volume before the record's adjustment (field_0xA) */
    /* 0x07 */ s8 field_0x7;   /* the volume without distance */
    /* 0x08 */ s8 field_0x8;   /* the volume limit */
    /* 0x09 */ u8 field_0x9;   /* bit 0x80 is set when the sound starts; a restart stores 0x1F */
    /* 0x0A */ s16 field_0xA;  /* the pitch shift (fn_801D9068) */
    /* 0x0C */ s16 field_0xC;  /* the countdown in frames */
    /* 0x0E */ s16 field_0xE;  /* the countdown's starting value for a restart */
    /* 0x10 */ u16 field_0x10; /* counts the start and every countdown update */
    /* 0x12 */ u16 field_0x12; /* the sound id */
    /* Flags (meanings inferred from the uses): 0x1 start, 0x2 countdown set, 0x4 stop at the end
     * of the count, 0x10 positioned, 0x20 volume changed, 0x40 pan update, 0x80 pan changed, 0x100
     * pitch from movement, 0x200 pitch changed, 0x400 drop the position after the start, 0x4000
     * restart at the end of the count. */
    /* 0x14 */ u32 field_0x14;
    /* The caller's key that fn_801D53C4 stores, not a typed object. */
    /* 0x18 */ const void *field_0x18;
    /* Names inferred from their use: fn_801D956C and fn_801D9688 copy the position argument into
     * m_position, fn_801D9068, fn_801D9214, fn_801D93FC and fn_801D9608 measure from it, and
     * fn_801D978C, fn_801D9888 and the constructor clear it. fn_801D978C stores the record it is
     * given in m_entry; HasEntryFlag, fn_801D898C, fn_801D95A4, fn_801D9608, fn_801D9688 and
     * fn_801D9714 read it, and fn_801D88EC, fn_801D898C, fn_801D9888 and the constructor clear it.
     * m_entry is a record of its group's list, valid while the group stays loaded (see
     * UnkSoundData_801D8890::fn_801D8600). Of this class's functions only HasEntryFlag and
     * fn_801D9608 test it for null; the other readers need a live record (USA addresses of the
     * reads): fn_801D898C when the sound starts (0x801D8A78) and while it counts down, for a
     * positioned sound (0x801D8C14, 0x801D8CB4) and a volume change (0x801D8D00); fn_801D9688 with
     * bit 0x1 of flags and a position (0x801D96D4); fn_801D95A4 and fn_801D9714 with time 0
     * (0x801D95B0, 0x801D9720). */
    /* 0x1C */ Vector3 m_position;
    /* 0x28 */ float field_0x28;                /* the record's distance (fn_801D9BCC) */
    /* 0x2C */ float field_0x2C;                /* the last distance to player 0 (fn_801D9068) */
    /* 0x30 */ UnkSoundEntry_801D852C *m_entry; /* the record */
};
CHECK_SIZEOF(UnkSound_801D9888, 0x34);

/* Returns the distance from position to player 0, or to the nearer of players 0 and 1 while
 * field_0xA of lbl_8057D6A0.field_0xA8 is set (9999999 for a player that is not there); 0 when
 * player 0 is not there while that byte is clear. position must be valid whenever a player is
 * there: the subtraction for each player found reads it without a null test (the calls at USA
 * 0x801D9A14, 0x801D9AAC and 0x801D9B5C). */
extern "C" float fn_801D9964(const Vector3 *position);

#endif
