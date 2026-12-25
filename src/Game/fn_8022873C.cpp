/* Unrecovered .SNN archive resource loader helper (0x8022873C-0x802289D8, USA). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/UnkSnnLoader_8022873C.h"
#include "Game/FileName.h"
#include "Game/TOneFile.h"
#include "Game/UnkCameraResource_80011CE8.h"
#include "Game/AllocateMemory.h"
#include "Game/GameState.h"
#include "Game/UnkLightAnim_80048A44.h"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

/* Matching workaround: #pragma dont_inline on for the whole file, as in Game/fn_80171B38.cpp (see
 * there). fn_8022887C calls nFileName::CheckFileExt, the destructor calls fn_8022890C, and
 * fn_8022873C and fn_80228844 call fn_802287C4, all of them in the PS2 release (SLUS-21261) as
 * well. */
#pragma dont_inline on

extern "C" {
/* Global .sdata2 string literal also referenced by fn_80170EC4 (placeholder name). */
const char UnkSnnExtension_805F6F80[] = ".SNN";

UnkSnnLoader_8022873C::UnkSnnLoader_8022873C() {
    field_0x0 = 0;
    field_0x4 = 0;
    field_0x8 = 0;
    field_0xC = 0.0f;
    field_0x10 = 0;
    field_0x11 = 0;
    field_0x12[0] = 0;
}

UnkSnnLoader_8022873C::~UnkSnnLoader_8022873C() {
    fn_8022890C(this);
}

void fn_8022890C(UnkSnnLoader_8022873C *self) {
    if (self->field_0x8 != 0) {
        delete self->field_0x8;
        self->field_0x8 = 0;
    }
    if (self->field_0x4 != 0) {
        FreeMemory(self->field_0x4);
        self->field_0x4 = 0;
    }
}

bool fn_8022887C(UnkSnnLoader_8022873C *self, TOneFile *archive, int index) {
    if (nFileName::CheckFileExt(archive->GetEntry(index)->name, UnkSnnExtension_805F6F80)) {
        self->field_0x11 = 1;
        std::strcpy(self->field_0x12, archive->GetEntry(index)->name);
        archive->OneFileLoadData(index, fn_8022873C, self);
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
    if (field_0x8->Update(1.0f / static_cast<float>(g_gameState.refreshRate)) != 0) {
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
