#ifndef GAME_UNKSOUNDMANAGER_80053164_H
#define GAME_UNKSOUNDMANAGER_80053164_H

#include "Game/UnkBitFlags_80014E04.h"
#include "Game/Singleton.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

class IAudio;
class UnkSound_801D9888;
class UnkSoundData_801D8890;
struct UnkSoundEntry_801D852C;

/* The audio manager returned by fn_80053164 (placeholder names: the original class and function
 * names are unknown). fn_80053164 constructs it on first use, registers its destructor and caches
 * its address in a static pointer (behaviour inferred). Its functions are defined in
 * Game/AudioManagerTask.cpp. Sound ids are grouped by their bits 12 to 15 (see
 * UnkSoundData_801D8890::fn_801D8498); group 0xE holds the system sounds. */
class UnkSoundManager_80053164 {
  public:
    /* Clears field_0x0, field_0xC and field_0xD; the other members are set by fn_801D6858,
     * fn_801D6644 and fn_801D615C. */
    UnkSoundManager_80053164();
    ~UnkSoundManager_80053164();

    /* 0x00 */ IAudio *field_0x0; /* the sound back end (fn_801D6858); may be null */
    /* The 43 sound slots: fn_801D6858 creates them with new[], and fn_801D6760 deletes them and
     * clears the pointer. The slot code reads the array without a null test, so the array must
     * stay live from fn_801D6858 to fn_801D6760, and these functions must not run outside that
     * time (USA addresses of the unchecked loads): the slot resets of fn_801D4C5C (0x801D4C7C),
     * fn_801D4D0C (0x801D4D34), fn_801D615C (0x801D6184, 0x801D6224), fn_801D6340 (0x801D6370,
     * 0x801D6410) and fn_801D6644 (0x801D672C), the pause and resume of fn_801D4FBC (0x801D4FEC)
     * and fn_801D4EA0 (0x801D4EBC), the slot searches of fn_801D5678 (0x801D56BC, 0x801D57C4,
     * 0x801D58C0), fn_801D5A64 (0x801D5AF8) and fn_801D5B74 (0x801D5CCC), and the frame update of
     * fn_801D5ED0 (0x801D5F00). */
    /* 0x04 */ UnkSound_801D9888 *field_0x4;
    /* The sound records: fn_801D6644 creates them with new, and fn_801D658C deletes them and
     * clears the pointer. The slots borrow records from it (UnkSound_801D9888::m_entry). */
    /* 0x08 */ UnkSoundData_801D8890 *field_0x8;
    /* 0x0C */ s8 field_0xC; /* the slot fn_801D5678 tries first among slots 0 to 31 */
    /* 0x0D */ s8 field_0xD; /* the slot fn_801D5678 tries first among slots 38 to 42 */
    /* The pause mode that fn_801D4FBC stores (0 when nothing is paused): in mode 1 only the
     * system sounds of the first id table keep playing (see fn_801D4FBC), in mode 2 none. */
    /* 0x10 */ s32 field_0x10;
    /* Bit 0: set by fn_801D4FBC and cleared by fn_801D4EA0 (sounds paused); while it is set,
     * the slot code treats only ids 0xE000 to 0xE005 as allowed. Bit 1: set by fn_801D4E78 and
     * fn_801D4E20 and cleared by fn_801D4E50 and fn_801D4DF0; while it is set, only ids 0xE000 to
     * 0xE009 can start or be found (fn_801D5B74, fn_801D5A64). */
    /* 0x14 */ UnkBitFlags_80014E04 field_0x14;
    /* The time left before fn_801D5300 plays its sound again; fn_801D6094 counts it down. */
    /* 0x18 */ float field_0x18;
};
CHECK_SIZEOF(UnkSoundManager_80053164, 0x1C);

/* Other compilers use the generic Singleton so each caller sees the inline definition and
 * the template supplies s_instance. The specialization gets its storage from the original
 * .sbss object in the GameCube link. */
#ifdef __MWERKS__
/* Matching workaround: explicit class specialization of Singleton<UnkSoundManager_80053164,
 * CreateStatic<UnkSoundManager_80053164> > defined in the header with Instance() declared inline
 * and defined in Game/BulletCannon.cpp (USA (GUPE8P) 0x80053164; placeholder typedef). Evidence:
 * the original PoleHolder.o and DevilDoom.o .bss sections hold no copies of CreateStatic's statics
 * or destructor record, whereas the generic Singleton template instantiates CreateStatic at parse
 * time, adding 0x40 and 0x28 bytes there (pinned by ...bss.0) and breaking the USA SHA-1. The
 * whole class is specialized because MWCC rejects an explicit specialization of Instance() alone
 * and still instantiates the generic body from a member declaration. Revisit if the original
 * declaration form is recovered. */
namespace Sonicteam {
namespace System {
template <> class Singleton<UnkSoundManager_80053164, CreateStatic<UnkSoundManager_80053164> > {
  public:
    static inline UnkSoundManager_80053164 *Instance();

  private:
    static UnkSoundManager_80053164 *s_instance;
};
} // namespace System
} // namespace Sonicteam
#endif

typedef Sonicteam::System::Singleton<UnkSoundManager_80053164,
                                     Sonicteam::System::CreateStatic<UnkSoundManager_80053164> >
    UnkSoundManagerSingleton_80053164;

extern "C" {
/* Plays sound id at position, or renews the sound that owner already has (behaviour inferred; arg4
 * is passed on and not understood). Returns false for id 0xFFFF or when fn_801D5B74 gives no slot.
 * owner is a key, as in fn_801D53C4: fn_801D5A64 (called at USA 0x801D5538) compares it and id with
 * the slots' word at 0x18 and sound id (0x801D5B10 to 0x801D5B24), and a new sound stores it there
 * (0x801D55F0). When owner is not null and fn_801D5A64 finds a slot that plays id for it, no sound
 * starts: fn_801D5288 may set bits 0 and 1 of the local copy of arg4 from the slot's record,
 * fn_801D956C copies position into a positioned slot, and unless fn_801D9608 reports the slot
 * beyond its record's distance, fn_801D95A4 renews the countdowns that bits 0x4 and 0x2 of that
 * copy select. Both cases return true (0x801D5574, 0x801D558C), as a new sound does, so the result
 * does not tell the caller which happened. Two callers that pass the same key and id share one
 * slot: the second call renews the first's sound and starts none. While bit 1 of field_0x14 is set,
 * fn_801D5A64 finds no slot for ids outside 0xE000 to 0xE009, so a new sound is tried. Every caller
 * passes 0, so the renewal is not used. The weapons pass ids from 0x2000 upwards. */
bool fn_801D54F4(UnkSoundManager_80053164 *manager, u16 id, const Fn8040Vector3 *position,
                 const void *owner, u16 arg4);
/* Another way to play sound id: gets an object from fn_801D5B74 (with 0 for its last two
 * arguments), passes it to fn_801D9780 and stores arg2 as its byte at 0x6 and owner as its word at
 * 0x18; returns false for id 0xFFFF or when there is no object (behaviour inferred; arg2 is not
 * understood). owner is a key as in fn_801D53C4; every caller passes 0. */
bool fn_801D560C(UnkSoundManager_80053164 *manager, u16 id, int arg2, const void *owner);
/* Plays sound id at position (behaviour inferred); returns false for id 0xFFFF or when fn_801D5B74
 * gives no object. owner is a key identifying the caller, not a typed object: it is only compared
 * with a sound object's word at 0x18 and stored there, and callers pass themselves, other values
 * or 0. When owner is not null and fn_801D5A64 finds a sound for id and owner, it moves that sound
 * to position (fn_801D956C), stores arg5 as its byte at 0x6 and, unless fn_801D9608 returns 1,
 * passes arg4 and arg6 to fn_801D95A4; either way it returns true without starting another sound.
 * Otherwise it starts a new sound with fn_801D5B74 (bit 1 of arg4 selects that call's flag),
 * passes it to fn_801D9780, passes arg4 with the position to fn_801D9688 and arg4 with arg6 to
 * fn_801D9714, and stores arg5 as its byte at 0x6 and owner as its word at 0x18. arg4 to arg6 are
 * not understood. arg5 is wider than a byte: ElecFan converts a computed value to a signed byte
 * and sign-extends it when it passes it (the width is otherwise unknown). */
bool fn_801D53C4(UnkSoundManager_80053164 *manager, u16 id, const Fn8040Vector3 *position,
                 const void *owner, u16 arg4, int arg5, s16 arg6);
/* Plays sound 0xE00B through fn_801D5B74 and returns whether it started (behaviour inferred; the
 * RING gadget calls it when a ring is collected). It returns false without playing while the
 * float at 0x18 of manager is greater than the float at 0x805F5DD8, and when fn_801D5B74 returns
 * null; otherwise it sets that float to the float at 0x805F5DDC and gives the sound a byte from a
 * 14-byte table at 0x8053CE14, taking its first two entries in turn. */
bool fn_801D5300(UnkSoundManager_80053164 *manager);
/* Passes id, arg2 and arg3 to fn_801D7A50 and ignores manager (behaviour from its body; purpose
 * unknown, the return type is inferred). Weapon::ChaosSpear::ChaosSpear passes 0xF and 0x10 with -1
 * and -1. */
void fn_801D51A0(UnkSoundManager_80053164 *manager, int id, s8 arg2, int arg3);
/* Calls fn_801D7DA0 and ignores manager (behaviour from its body; the return type is inferred).
 * ActStageController's fn_801D3838 calls it for its indices other than 3 and 4. */
void fn_801D5118(UnkSoundManager_80053164 *manager);
/* Passes name to fn_801D7E10 and ignores manager (behaviour from its body; the return type is
 * inferred). ActStageController's fn_801D3888 passes it ADX file names. */
void fn_801D5138(UnkSoundManager_80053164 *manager, const char *name);
/* Passes name to fn_801D7F2C and then, with the object that fn_800BB74C returns, to fn_801E4F70;
 * it ignores manager (behaviour from its body; the return type is inferred). ActStageController
 * passes it ADX file names, among them the stage's song. */
void fn_801D524C(UnkSoundManager_80053164 *manager, const char *name);
/* Each of the following passes its arguments to one virtual function of the object at manager's
 * word 0 when that word is not null, and does nothing otherwise (behaviour from their bodies; the
 * purposes, the parameter types and the void returns are inferred from the callers in
 * Game/fn_801D88EC.cpp, which pass the two numbers of a sound slot's voice as high and low). The
 * slot in the vtable is given for each. */
void fn_801D5D10(UnkSoundManager_80053164 *manager, s8 high, s8 low, s8 arg3, s8 arg4); /* 0x50 */
void fn_801D5D48(UnkSoundManager_80053164 *manager, s8 high, s8 low);                   /* 0x48 */
void fn_801D5D80(UnkSoundManager_80053164 *manager, s16 pitch, s8 high, s8 low);        /* 0x4C */
void fn_801D5DB8(UnkSoundManager_80053164 *manager, s8 volume, s8 high, s8 low);        /* 0x38 */
void fn_801D5DF0(UnkSoundManager_80053164 *manager, s8 rear, s8 high, s8 low);          /* 0x44 */
void fn_801D5E28(UnkSoundManager_80053164 *manager, s8 pan, s8 high, s8 low);           /* 0x3C */
void fn_801D5E60(UnkSoundManager_80053164 *manager, s8 high, s8 low);                   /* 0x30 */
void fn_801D5E98(UnkSoundManager_80053164 *manager, s8 arg1, s8 arg2, u8 arg3, s8 high, s8 low,
                 float arg6); /* 0x24 */
/* Each of the following ignores manager and calls the Game/TObjBGM.cpp function named after it
 * (behaviour from their bodies; the return types are inferred): fn_801D4C18 fn_801D7500,
 * fn_801D4C38 fn_801D7544, fn_801D50D4 fn_801D756C, fn_801D50F4 fn_801D75B0, fn_801D515C
 * fn_801D77AC, fn_801D517C fn_801D7830, fn_801D51CC fn_801D7ED8 (returning its result),
 * fn_801D51EC fn_801D7BE0, fn_801D520C fn_801D7CB8, fn_801D522C fn_801D7EAC, fn_801D654C
 * fn_801D7FF0 and fn_801D656C fn_801D80AC. */
void fn_801D4C18(UnkSoundManager_80053164 *manager);
void fn_801D4C38(UnkSoundManager_80053164 *manager, int volume);
void fn_801D50D4(UnkSoundManager_80053164 *manager);
void fn_801D50F4(UnkSoundManager_80053164 *manager, const char *name);
void fn_801D515C(UnkSoundManager_80053164 *manager);
void fn_801D517C(UnkSoundManager_80053164 *manager, int fid);
const char *fn_801D51CC(UnkSoundManager_80053164 *manager);
void fn_801D51EC(UnkSoundManager_80053164 *manager);
void fn_801D520C(UnkSoundManager_80053164 *manager);
void fn_801D522C(UnkSoundManager_80053164 *manager);
void fn_801D654C(UnkSoundManager_80053164 *manager);
void fn_801D656C(UnkSoundManager_80053164 *manager);
/* For every slot: clears its halfword at 0xC and m_entry, sets bit 2 of its word at 0x14, sets
 * its byte at 0x6 to -128 when field_0x10 is not 0 and calls its fn_801D88EC; then sets field_0xC
 * to 0 and field_0xD to 38, calls fn_801F2594 of field_0x0 when that is not null and clears
 * field_0x10 (behaviour from its body). fn_801D4D0C, fn_801D615C and fn_801D6340 expand it in
 * place. */
void fn_801D4C5C(UnkSoundManager_80053164 *manager);
/* Calls fn_801D4C5C, passes mono to fn_801F1E9C of field_0x0 (when not null) and to
 * fn_801D763C, then calls fn_801D7F74 (behaviour from its body). */
void fn_801D4D0C(UnkSoundManager_80053164 *manager, int mono);
/* Clear (fn_801D4DF0) or set (fn_801D4E20) bit 1 of field_0x14 when arg1 is 0; fn_801D4E50 and
 * fn_801D4E78 clear and set it unconditionally (behaviour from their bodies). */
void fn_801D4DF0(UnkSoundManager_80053164 *manager, int arg1);
void fn_801D4E20(UnkSoundManager_80053164 *manager, int arg1);
void fn_801D4E50(UnkSoundManager_80053164 *manager);
void fn_801D4E78(UnkSoundManager_80053164 *manager);
/* Ends the pause that fn_801D4FBC started (behaviour from its body; the purpose is inferred):
 * passes the byte at 0x6 and the voice of each slot with a record that fn_801D4FBC paused (all of
 * them in mode 2, otherwise those whose id is not allowed) to fn_801F20A4 of field_0x0, then
 * clears bit 0 of field_0x14 and field_0x10. field_0x0 is called without a null test, so it must
 * be valid when such a slot exists. */
void fn_801D4EA0(UnkSoundManager_80053164 *manager);
/* Starts a pause (behaviour from its body; the purpose is inferred): sets bit 0 of field_0x14,
 * stores mode in field_0x10 and passes the voice of each slot with a record to fn_801F20F4 of
 * field_0x0: every such slot in mode 2, otherwise those whose id is not allowed (ids 0xE000 to
 * 0xE005 keep playing). field_0x0 is called without a null test, so it must be valid when such a
 * slot exists. */
void fn_801D4FBC(UnkSoundManager_80053164 *manager, int mode);
/* Sets bit 1 of *flags when the slot's record has bit 0 of its byte at 0xE set and bit 0 of
 * *flags when the record has bit 2 set, but only when bit 6 of *flags is set; manager is unused
 * (behaviour from its body). */
void fn_801D5288(UnkSoundManager_80053164 *manager, UnkSound_801D9888 *sound, u16 *flags);
/* Chooses a slot for a sound of record entry with the given priority and returns its index, or -1
 * (behaviour from its body). With bit 1 of the record's byte at 0xE it searches slots 38 to 42
 * from field_0xD, otherwise slots 0 to 31 from field_0xC, preferring a free slot, then one of
 * lower priority, then one of equal priority (see the source for the exact order), and stores
 * the slot after the chosen one for the next search. When a slot among 0 to 31 is chosen, its
 * voice is passed to fn_801D5E60, and first to fn_801D5D48 when its bytes at 0x4 and 0x5 are not
 * both 0 (they are then cleared). */
s8 fn_801D5678(UnkSoundManager_80053164 *manager, UnkSoundEntry_801D852C *entry, u8 priority);
/* Returns the slot playing id for owner (its word at 0x18), or null; while bit 1 of field_0x14 is
 * set, only ids 0xE000 to 0xE009 are looked for (behaviour from its body). */
UnkSound_801D9888 *fn_801D5A64(UnkSoundManager_80053164 *manager, u16 id, const void *owner);
/* Starts sound id (behaviour from its body): finds its record (fn_801D852C of field_0x8), gets a
 * slot from fn_801D5678 and passes id, the record and the priority to the slot's fn_801D978C;
 * returns that slot, or null when the id is not allowed (bit 1 of field_0x14), when field_0x8 or
 * the record is missing, when fn_801D5678 finds no slot, or when bit 4 of the record's byte at 0xE
 * is set, position is not null and fn_801D9964(position) is greater than the record's
 * fn_801D9BCC. The priority becomes 0 when the record's byte at 0xF is 10, otherwise one more than
 * the larger of that byte and the priority given. */
UnkSound_801D9888 *fn_801D5B74(UnkSoundManager_80053164 *manager, u16 id, u8 priority,
                               const Fn8040Vector3 *position);
/* Updates the slots (behaviour from its body): calls fn_801D844C of field_0x8 (when not null)
 * and returns when field_0x10 is 2. Otherwise it calls fn_801D898C of each slot with a record,
 * skipping in mode 1 those whose id is not allowed; while bit 1 of field_0x14 is set, a slot whose
 * id is not allowed first gets its halfword at 0xC set to 10 when that is above 10 or negative.
 * Finally it calls fn_801D6090 of field_0x0 (when not null). */
void fn_801D5ED0(UnkSoundManager_80053164 *manager);
/* Counts field_0x18 down by dt (not below 0), then calls fn_801D5ED0 and fn_801D82EC (behaviour
 * from its body; AudioManagerTask::Update calls it every frame). */
void fn_801D6094(UnkSoundManager_80053164 *manager, float dt);
/* Behaviour from its body: expands fn_801D4C5C, calls fn_801F1FF4 of field_0x0 (when not null),
 * passes every slot its index (fn_801D9888), clears field_0x14, field_0x10 and field_0x18, stops
 * BGM task 0 (fn_801D7EAC) unless keepBgm is set, passes 7, 1, 2, 6, 4, 5 and 3 to fn_801F271C of
 * field_0x0 (when not null) and 7 to fn_801D8600 of field_0x8 (when not null). */
void fn_801D615C(UnkSoundManager_80053164 *manager, u8 keepBgm);
/* Behaviour from its body: expands fn_801D4C5C, calls fn_801F1FF4 of field_0x0 (when not null),
 * passes every slot its index (fn_801D9888) and stops BGM task 0 (fn_801D7EAC) unless keepBgm is
 * set. When field_0x0 is not null and stage is not -1, it then passes 3, 5, 4, 6, 2, 1 and 7 with
 * arg2 to fn_801F2770 of field_0x0 and stage with 7 to fn_801D8680 of field_0x8 (not tested for
 * null). Finally it clears field_0x14, field_0x10 and field_0x18. */
void fn_801D6340(UnkSoundManager_80053164 *manager, int stage, int arg2, u8 keepBgm);
/* Passes 0 to fn_801F271C of field_0x0 (when not null) and, when field_0x8 is not null, passes
 * 5, 4, 6, 1, 3, 2 and 0 to its fn_801D8600 (USA 0x801D65D0 to 0x801D6618), deletes it and clears
 * field_0x8 (behaviour from its body). It does not touch the slots: a slot keeps its record
 * pointer (UnkSound_801D9888::m_entry) after the record's file is freed, so every slot must stop
 * using the records first (fn_801D4C5C clears every slot's record, and the slot resets of
 * fn_801D615C, fn_801D6340 and fn_801D6644 clear them with fn_801D9888), and no slot code may read
 * them afterwards. Group 7 (the stage file) is not unloaded here and the destructor of
 * UnkSoundData_801D8890 is empty, so while a stage file is loaded, fn_801D615C, which unloads it
 * (0x801D6328), must run first or that file is never freed. */
void fn_801D658C(UnkSoundManager_80053164 *manager);
/* When field_0x0 is not null, passes 0 and 0 to its fn_801F2770, creates field_0x8 and passes -1
 * with 0, 2, 3, 1, 6, 4 and 5 to its fn_801D8680; then calls fn_801F1FF4 of field_0x0 (when not
 * null) and passes every slot its index (fn_801D9888) (behaviour from its body). The slots of
 * fn_801D6858 must exist: field_0x4 is indexed without a test (USA 0x801D672C). The new
 * UnkSoundData_801D8890 is stored (0x801D6694) and passed to fn_801D8680 without a null test
 * (0x801D66A4), so that allocation must succeed, and an object already in field_0x8 is
 * overwritten without being deleted. */
void fn_801D6644(UnkSoundManager_80053164 *manager);
/* Deletes the slots (delete[]) and clears field_0x4, calls fn_801D830C, then deletes field_0x0
 * and clears it (behaviour from its body). It leaves field_0x8 (fn_801D658C frees it); after it,
 * none of the slot functions listed at field_0x4 may run. */
void fn_801D6760(UnkSoundManager_80053164 *manager);
/* Creates the back end (an AudioGCN) in field_0x0, calls fn_801D83AC, creates the 43 slots in
 * field_0x4, calls fn_801F1FF4 of field_0x0 (when not null) and passes every slot its index
 * (fn_801D9888) (behaviour from its body). The slot array's allocation is not tested: the result
 * of __construct_new_array is stored (USA 0x801D68B0) and indexed at once (0x801D68D8 to
 * 0x801D68E4), so that allocation must succeed. */
void fn_801D6858(UnkSoundManager_80053164 *manager);
}

#endif
