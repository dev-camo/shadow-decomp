/* Unrecovered .SNN archive resource loader helper (0x8022873C-0x802289D8, USA). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/UnkArchive_8004CA28.h"
#include "Game/UnkCameraResource_80011CE8.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkLightAnim_80048A44.h"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

/* Placeholder type for the .SNN loader object (original class name unknown; 0x54-byte extent
 * bounded by enclosing constructor fn_80171A68 placing this member at 0x1E0 and the next member at
 * 0x234, with a 0x40-byte filename buffer at 0x12 plus 2 bytes of tail alignment padding). */
struct UnkSnnLoader_8022873C {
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
/* Global .sdata2 string literal also referenced by fn_80170EC4 (placeholder name). */
extern const char UnkSnnExtension_805F6F80[] = ".SNN";

/* All functions below except fn_80228968 dereference self/user unchecked. fn_8022887C requires a
 * valid archive/index (fn_8004CA28 non-null) and a name fitting in field_0x12[0x40]; fn_8004C358
 * retains the self pointer until the asynchronous read completes, so self must remain live until
 * fn_8022873C runs. On failure paths, the original preserves unchecked behavior: if fn_8004C358
 * invokes fn_8022873C with null data after a failed read, data is passed unchecked to fn_80010648;
 * if the light animation cannot be allocated, field_0x8 is stored as null and fn_802287C4 is still
 * called, passing the null field_0x8 to UnkLightAnim_80048A44::Update (which reads offset 0x18)
 * whenever field_0xC >= 0. When field_0x0 is still null (no NSML chunk was found), the light
 * animation is created without its values, which Update and its destructor then use (see
 * Game/UnkLightAnim_80048A44.h). fn_802287C4 also requires non-zero lbl_8057D6A0.field_0x50 when
 * field_0xC >= 0. */
void fn_802289B0(UnkSnnLoader_8022873C *self);
UnkSnnLoader_8022873C *fn_80228968(UnkSnnLoader_8022873C *self, short flag);
void fn_8022890C(UnkSnnLoader_8022873C *self);
bool fn_8022887C(UnkSnnLoader_8022873C *self, UnkFile_8004CFB0 *archive, int index);
u8 fn_80228874(UnkSnnLoader_8022873C *self);
void fn_80228844(UnkSnnLoader_8022873C *self, float arg1);
void fn_8022873C(void *data, void *user);

void fn_802289B0(UnkSnnLoader_8022873C *self) {
    self->field_0x0 = 0;
    self->field_0x4 = 0;
    self->field_0x8 = 0;
    self->field_0xC = 0.0f;
    self->field_0x10 = 0;
    self->field_0x11 = 0;
    self->field_0x12[0] = 0;
}

UnkSnnLoader_8022873C *fn_80228968(UnkSnnLoader_8022873C *self, short flag) {
    if (self != 0) {
        fn_8022890C(self);
        if (flag > 0) {
            ::operator delete(self);
        }
    }
    return self;
}

void fn_8022890C(UnkSnnLoader_8022873C *self) {
    if (self->field_0x8 != 0) {
        delete self->field_0x8;
        self->field_0x8 = 0;
    }
    if (self->field_0x4 != 0) {
        fn_80049B34(self->field_0x4);
        self->field_0x4 = 0;
    }
}

bool fn_8022887C(UnkSnnLoader_8022873C *self, UnkFile_8004CFB0 *archive, int index) {
    if (HasExtension(fn_8004CA28(archive, index)->name, UnkSnnExtension_805F6F80)) {
        self->field_0x11 = 1;
        std::strcpy(self->field_0x12, fn_8004CA28(archive, index)->name);
        fn_8004C358(archive, index, fn_8022873C, self);
        return true;
    }
    return false;
}

u8 fn_80228874(UnkSnnLoader_8022873C *self) {
    return self->field_0x11;
}

void fn_80228844(UnkSnnLoader_8022873C *self, float arg1) {
    if (self->field_0x8 != 0) {
        self->field_0xC = arg1;
        self->fn_802287C4();
    }
}
}

void UnkSnnLoader_8022873C::fn_802287C4() {
    if (field_0xC < 0.0f) {
        return;
    }
    if (field_0x8->Update(1.0f / static_cast<float>(lbl_8057D6A0.field_0x50)) != 0) {
        field_0x10 = 1;
    }
}

extern "C" {
void fn_8022873C(void *data, void *user) {
    UnkSnnLoader_8022873C *self = static_cast<UnkSnnLoader_8022873C *>(user);
    self->field_0x4 = data;
    if (fn_80010648(self->field_0x4) != 0) {
        /* Kind 4: the data of the loaded file's NSML chunk, or null when it has none. */
        self->field_0x0 = static_cast<const UnkCameraMotion_80012510 *>(
            fn_80011CE8(static_cast<UnkCameraResource_80011CE8 *>(self->field_0x4), 4));
    }
    self->field_0x8 =
        new UnkLightAnim_80048A44(self->field_0x0, UnkLightAnim_80048A44::KIND_ENTRY, 0, NULL);
    self->fn_802287C4();
    self->field_0x11 = 0;
}
}
