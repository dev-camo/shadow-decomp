#ifndef GAME_UNKSNNLOADER_8022873C_H
#define GAME_UNKSNNLOADER_8022873C_H

#include "Game/UnkCameraResource_80011CE8.h"
#include "Game/UnkLightAnim_80048A44.h"
#include <dolphin/types.h>
#include "layout_check.h"

class TOneFile;

/* Placeholder type for the .SNN loader object (original class name unknown; 0x54-byte extent
 * bounded by enclosing constructor fn_80171A68 placing this member at 0x1E0 and the next member at
 * 0x234, with a 0x40-byte filename buffer at 0x12 plus 2 bytes of tail alignment padding). */
struct UnkSnnLoader_8022873C {
    /* Clears the members and the file name. */
    UnkSnnLoader_8022873C();
    /* Releases the loaded file (fn_8022890C). */
    ~UnkSnnLoader_8022873C();
    void fn_802287C4();

    /* 0x00 */ const UnkCameraMotion_80012510 *field_0x0;
    /* 0x04 */ void *field_0x4;
    /* 0x08 */ UnkLightAnim_80048A44 *field_0x8;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ u8 field_0x10;
    /* 0x11 */ u8 field_0x11;
    /* 0x12 */ char field_0x12[0x40];
};
CHECK_OFFSETOF(UnkSnnLoader_8022873C, field_0x12, 0x12);
CHECK_SIZEOF(UnkSnnLoader_8022873C, 0x54);

extern "C" {
/* ".SNN" (placeholder name; defined in Game/fn_8022873C.cpp and also used by the event scene
 * code). */
extern const char UnkSnnExtension_805F6F80[];

/* All functions below dereference self/user unchecked. fn_8022887C requires a valid archive/index
 * (TOneFile::GetEntry non-null) and a name fitting in field_0x12[0x40]; TOneFile::OneFileLoadData
 * retains the self pointer until the asynchronous read completes, so self must remain live until
 * fn_8022873C runs. On failure paths, the original preserves unchecked behavior: if
 * TOneFile::OneFileLoadData invokes fn_8022873C with null data after a failed read, data is passed
 * unchecked to fn_80010648; if the light animation cannot be allocated, field_0x8 is stored as null
 * and fn_802287C4 is still called, passing the null field_0x8 to UnkLightAnim_80048A44::Update
 * (which reads offset 0x18) whenever field_0xC >= 0. When field_0x0 is still null (no NSML chunk
 * was found), the light animation is created without its values, which Update and its destructor
 * then use (see Game/UnkLightAnim_80048A44.h). fn_802287C4 also requires non-zero
 * g_gameState.refreshRate when field_0xC >= 0. */
void fn_8022890C(UnkSnnLoader_8022873C *self);
bool fn_8022887C(UnkSnnLoader_8022873C *self, TOneFile *archive, int index);
u8 fn_80228874(UnkSnnLoader_8022873C *self);
void fn_80228844(UnkSnnLoader_8022873C *self, float arg1);
void fn_8022873C(void *data, void *user);
}

#endif
