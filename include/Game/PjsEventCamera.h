#ifndef GAME_PJSEVENTCAMERA_H
#define GAME_PJSEVENTCAMERA_H

#include "Game/CameraModeUser.h"
#include "Game/ExternalCameraRequest.h"
#include "layout_check.h"

struct UnkCameraMotion_80012510;
class TOneFile;

/* The scene's camera track, at 0x180 of the scene (placeholder name). */
struct UnkSceneTrack_80171B38 {
    UnkSceneTrack_80171B38();
    ~UnkSceneTrack_80171B38();

    /* The camera motion of the loaded .SNB file (kind 2 of fn_80011CE8). */
    /* 0x00 */ const UnkCameraMotion_80012510 *field_0x0;
    /* The loaded .SNB file. */
    /* 0x04 */ void *field_0x4;
    /* 0x08 */ float field_0x8;
    /* Set when the camera motion reports its end (fn_80171BA0). */
    /* 0x0C */ bool field_0xC;
    /* Set once the camera mode and its request exist (fn_80171BA0). */
    /* 0x0D */ bool field_0xD;
    /* The name of the .SNB entry (fn_80171DEC). */
    /* 0x0E */ char field_0xE[0x50 - 0xE];
    /* 0x50 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> field_0x50;
    /* 0x58 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> field_0x58;

    /* The camera motion's end time, or 0 without a motion. */
    float fn_80171B38();
    /* Whether no camera motion has loaded yet. */
    bool fn_80171DDC();
    /* Sets the time and updates the camera (fn_80171BA0). */
    void fn_80171DB8(float time);
    void fn_80171BA0();
    /* Releases the camera request, the camera mode and the loaded file, if any. */
    void fn_80171ECC();
    /* When archive entry index is a .SNB file, keeps its name, requests it (fn_80171B54) and
     * returns true. */
    bool fn_80171DEC(TOneFile *archive, int index);
};
CHECK_SIZEOF(UnkSceneTrack_80171B38, 0x60);

/* ".SNB" (placeholder name; defined in the camera track's file, which passes it to
 * nFileName::CheckFileExt in fn_80171DEC; the scene tests names against it in IsSnbFile). */
extern const char lbl_805F4C60[];

/* The archive callback of the scene track (user): stores the .SNB file (data) and its camera
 * motion when the file is valid. */
void fn_80171B54(void *data, void *user);

#endif
