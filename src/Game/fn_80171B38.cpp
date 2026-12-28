/* The scene's camera track (UnkSceneTrack_80171B38), which plays the .SNB camera motion (USA
 * (GUPE8P) 0x80171B38..0x80171FE0; original file name unknown). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). Function names are
 * placeholders unless stated. */
#include "Game/PjsEventCamera.h"
#include "Game/TPjsEventActionScene.h"
#include "Game/SetClumpWorld.h"
#include "Game/GameState.h"
#include "Game/UnkObject_80051734.h"
#include "Game/TTextureChange.h"
#include "Game/FileName.h"
#include "Game/TOneFile.h"
#include "Game/TGameDefaultParam.h"
#include "Game/AngleConversion.h"
#include "Game/EffectElement.h"
#include "Game/AllocateMemory.h"
#include "Game/StageStatus.h"
#include <cstring>

/* Matching workaround: #pragma dont_inline on for the whole file (the pragma is inferred). The
 * original calls every inline function used here, also the smallest ones, such as
 * nFileName::CheckFileExt (USA 0x80171E74) and the vectors' constructors, which other files expand.
 * Game/EventLightLoader.cpp is compiled the same way. The PS2 release (SLUS-21261) has the same
 * calls in the same two files, so the setting probably stood in the source and not in one console's
 * project. Revisit if the original's form of the setting is found. */
#pragma dont_inline on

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
        FreeMemory(field_0x4);
        field_0x4 = 0;
    }
}

bool UnkSceneTrack_80171B38::fn_80171DEC(TOneFile *archive, int index) {
    if (nFileName::CheckFileExt(archive->GetEntry(index)->name, lbl_805F4C60)) {
        strcpy(field_0xE, archive->GetEntry(index)->name);
        archive->OneFileLoadData(index, fn_80171B54, this);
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

void UnkSceneTrack_80171B38::fn_80171BA0() {
    if (field_0x8 < 0.0f) {
        return;
    }
    if (!field_0xD) {
        field_0x58 = fn_80009704(0, 0);
        field_0x50 = fn_801CED24(field_0x58, 0, 0, 0, 0, 0, 1);
        field_0xD = true;
    }
    Vector3 position(TPjsEventActionData::s_basePosition.x, TPjsEventActionData::s_basePosition.y,
                     TPjsEventActionData::s_basePosition.z);
    /* The motion is applied at whole frames. */
    field_0x8 = static_cast<int>(field_0x8);
    fn_80010010(field_0x0, field_0x8, &position);
    UnkViewAngles_80171D6C angles(ToRadians(TPjsEventActionData::s_viewAngles[0]),
                                  ToRadians(TPjsEventActionData::s_viewAngles[1]));
    field_0x58->SetViewAngles(angles);
    float step = 1.0f / static_cast<float>(g_gameState.refreshRate);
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
