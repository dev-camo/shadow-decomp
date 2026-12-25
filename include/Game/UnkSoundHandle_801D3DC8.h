#ifndef GAME_UNKSOUNDHANDLE_801D3DC8_H
#define GAME_UNKSOUNDHANDLE_801D3DC8_H

#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The sound handle that fn_801D3C38, fn_801D3DC8, fn_801D3E58 and fn_801D3EF0 return (placeholder
 * name; the layout comes from the constructor at 0x8007D770, the assignment at 0x8007D624 and the
 * functions that fill it). The assignment is the implicit one: it copies the fields one by one, the
 * position with the vector's out-of-line assignment. It and the constructor stand in Dark Spin's
 * file, each right behind the function that uses it first in the game: they are weak copies. */
class UnkSoundHandle_801D3DC8 {
  public:
    UnkSoundHandle_801D3DC8()
        : field_0x0(0), field_0x4(0), field_0x6(0), field_0x8(0), field_0xA(0), field_0xB(0),
          field_0x18(0) {}
    /* Matching workaround: an empty inline destructor, inferred from Game/AudioLoopManagerTask.cpp.
     * The list of handles there calls its allocator's destroy out of line, and that copy is empty
     * (USA (GUPE8P) 0x801D4694, one blr): the shape of a destroy that calls an inline destructor
     * under the game's inline depth of one. Without a declared destructor destroy is expanded and
     * has no copy (31 words of that unit differ). Units that destroy a handle now also emit an
     * unreferenced weak copy of the destructor, which the linker drops. Revisit when another unit
     * shows the handle's destructor. */
    ~UnkSoundHandle_801D3DC8() {}
    /* True when owner, id and serial (field_0x0, field_0x4, field_0x6) are equal (name and form
     * inferred). Matching workaround: an inline comparison, inferred from the remove function
     * UnkSoundList_801D3CC8::fn_801D4110 (USA (GUPE8P) 0x801D4110). That function computes this
     * result as a bool and reaches the list element through an out-of-line call of the iterator's
     * operator* (0x801D41EC), which is what an expanded inline comparison whose argument is *it
     * gives; the three comparisons written out in the loop give a shorter loop without that call or
     * the bool. Revisit when another use of the comparison is found. */
    bool operator==(const UnkSoundHandle_801D3DC8 &other) const {
        return field_0x0 == other.field_0x0 && field_0x4 == other.field_0x4 &&
               field_0x6 == other.field_0x6;
    }
    /* When field_0x0 (the owner) is not null, removes the stored handle equal to this one from the
     * sound list, so AudioLoopManagerTask's Update no longer passes it; then clears the handle. */
    void fn_801D455C();
    /* Copies position into field_0xC (behaviour inferred from its body). */
    void fn_800CCE14(const Vector3 *position);

    /* The object that owns the sound: a task, or a falling stone of the STONE_POLE gadget. */
    /* 0x00 */ void *field_0x0;
    /* 0x04 */ u16 field_0x4; /* the sound id */
    /* 0x06 */ u16 field_0x6; /* the serial number that fn_801D41F8 gives the stored copy */
    /* 0x08 */ u16 field_0x8; /* the options for AudioManager::Play (SEOption) */
    /* 0x0A */ s8 field_0xA;  /* the volume for AudioManager::Play */
    /* Bit 0x1: the sound has a position; bit 0x4: the position is field_0x18's pointee, otherwise
     * the copy in field_0xC (from fn_801D42B0's use of them). */
    /* 0x0B */ u8 field_0xB;
    /* 0x0C */ Vector3 field_0xC;
    /* 0x18 */ const Vector3 *field_0x18;
};
CHECK_SIZEOF(UnkSoundHandle_801D3DC8, 0x1C);

/* Defined in Game/AudioLoopManagerTask.cpp. Each one returns a default-constructed handle and
 * stores nothing for the id 0xFFFF. Otherwise it fills a default-constructed handle with owner and
 * id, sets the bits given below, stores a copy in the sound list (UnkSoundList_801D3CC8::
 * fn_801D41F8, which gives the copy the next serial number) and returns that copy. Every frame,
 * AudioLoopManagerTask's Update passes each stored handle to AudioManager::Play until fn_801D455C
 * removes it, which it does only for a handle whose owner is not null (owner is not checked here,
 * so a handle stored with a null owner is never removed by it). position is used in two ways.
 * fn_801D3E58 dereferences it at once to copy the vector, without a null check, so it must not be
 * null there. fn_801D3DC8 and fn_801D3C38 only store the borrowed pointer, which Update passes on
 * every frame while the handle is stored; every use of it reached from AudioManager::Play tests it
 * for null first (USA (GUPE8P) 0x801D5C4C, 0x801D9584, 0x801D96A8) and none keeps it, so null is
 * allowed, but a non-null pointer must stay valid while the handle is stored. Storing the copy can
 * abort on allocation failure (see fn_801D41F8). The parameter names are inferred. */
extern "C" {
/* Keeps the borrowed position pointer (field_0x18) and sets bits 0x3 of field_0x8 and 0x5 of
 * field_0xB. */
UnkSoundHandle_801D3DC8 fn_801D3DC8(u16 id, const Vector3 *position, void *owner);
/* Copies *position into field_0xC (position must not be null) and sets bits 0x3 of field_0x8 and
 * 0x1 of field_0xB. */
UnkSoundHandle_801D3DC8 fn_801D3E58(u16 id, const Vector3 *position, void *owner);
/* Sets bit 0x2 of field_0x8 only: the handle has no position. */
UnkSoundHandle_801D3DC8 fn_801D3EF0(u16 id, void *owner);
/* Keeps the borrowed position pointer (field_0x18) and sets bits 0x43 of field_0x8 and 0x5 of
 * field_0xB. */
UnkSoundHandle_801D3DC8 fn_801D3C38(u16 id, const Vector3 *position, void *owner);
}

#endif
