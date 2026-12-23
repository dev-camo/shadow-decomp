/* The scene's camera track (UnkSceneTrack_80171B38), which plays the .SNB camera motion (USA
 * (GUPE8P) 0x80171B38..0x80171FE0; original file name unknown). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). Function names are
 * placeholders unless stated. */
#include "Game/TPjsEventActionScene.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_80051734.h"
#include "Game/TTextureChange.h"
#include "Game/UnkArchive_8004CA28.h"
#include "Game/TGameDefaultParam.h"
#include "Game/AngleConversion.h"
#include "Game/EffectElement.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkManager_80079808.h"
#include <cstring>

const char lbl_805F4C60[] = ".SNB";

UnkSceneTrack_80171B38::UnkSceneTrack_80171B38()
    : field_0x0(0), field_0x4(0), field_0x8(0.0f), field_0xC(false), field_0xD(false) {
    field_0xE[0] = '\0';
}

UnkSceneTrack_80171B38::~UnkSceneTrack_80171B38() {
    fn_80171ECC();
}

void UnkSceneTrack_80171B38::fn_80171ECC() {
    if (field_0x4 != 0) {
        fn_801CEAD4(field_0x50);
        fn_80009618(field_0x58);
        fn_80049B34(field_0x4);
        field_0x4 = 0;
    }
}

/* Not matching: the original calls an out-of-line HasExtension, which follows this function (USA
 * (GUPE8P) 0x80171E74) and which fn_8022887C in Game/fn_8022873C.cpp calls too (0x802288A8); the
 * inline HasExtension of Game/UnkArchive_8004CA28.h expands here. */
bool UnkSceneTrack_80171B38::fn_80171DEC(UnkFile_8004CFB0 *archive, int index) {
    if (HasExtension(fn_8004CA28(archive, index)->name, lbl_805F4C60)) {
        strcpy(field_0xE, fn_8004CA28(archive, index)->name);
        fn_8004C358(archive, index, fn_80171B54, this);
        return true;
    }
    return false;
}

bool UnkSceneTrack_80171B38::fn_80171DDC() {
    return field_0x0 == 0;
}

void UnkSceneTrack_80171B38::fn_80171DB8(float time) {
    field_0x8 = time;
    fn_80171BA0();
}

/* Not matching: the original puts the angle pair's temporary above the three shared pointer
 * temporaries of the first-call block in the frame (r1+0x24 against r1+0xC here), which moves four
 * stack offsets; the code is otherwise the same. */
void UnkSceneTrack_80171B38::fn_80171BA0() {
    if (field_0x8 < 0.0f) {
        return;
    }
    if (!field_0xD) {
        field_0x58 = fn_80009704(0, 0);
        field_0x50 = fn_801CED24(field_0x58, 0, 0, 0, 0, 0, 1);
        field_0xD = true;
    }
    /* Matching workaround: the original constructs the offset with a call to the vector's
     * out-of-line constructor, which this compiler emits for a vector built in the arguments of an
     * inline call that is a statement of its own (see Vector3); ApplyMotion is that inferred
     * inline function. */
    ApplyMotion(Vector3(TPjsEventActionData::s_basePosition.x,
                        TPjsEventActionData::s_basePosition.y,
                        TPjsEventActionData::s_basePosition.z));
    field_0x58->SetViewAngles(Vector2(fn_8000AB90(lbl_805E6838[0]), fn_8000AB90(lbl_805E6838[1])));
    float step = 1.0f / static_cast<float>(lbl_8057D6A0.field_0x50);
    field_0x8 -= step;
    if (fn_80011B7C(field_0x0, &field_0x8, &step)) {
        field_0xC = true;
    }
}

void fn_80171B54(void *data, void *user) {
    UnkSceneTrack_80171B38 *track = static_cast<UnkSceneTrack_80171B38 *>(user);
    track->field_0x4 = data;
    if (fn_80010648(track->field_0x4) != 0) {
        track->field_0x0 = static_cast<const UnkCameraMotion_80012510 *>(
            fn_80011CE8(static_cast<UnkCameraResource_80011CE8 *>(track->field_0x4), 2));
    }
}

float UnkSceneTrack_80171B38::fn_80171B38() {
    if (field_0x0 != 0) {
        return field_0x0->field_0x8;
    }
    return 0.0f;
}
