#ifndef GAME_EVENT_PJSEVENTCAMERA_H
#define GAME_EVENT_PJSEVENTCAMERA_H

#include "Game/Camera/CameraModeUser.h"
#include "Game/Camera/ExternalCameraRequest.h"
#include "layout_check.h"

struct KeyFrameFile;
struct KeyFrameMotion;
class TOneFile;

/* ".SNB", the extension of the files that PjsEventCamera loads (name inferred). The scene tests
 * names against it too (TPjsEventActionScene::IsSnbFile). */
extern const char g_snbExtension[];

/* The camera of an event scene. It plays the camera motion of the scene's .SNB file, whose end is
 * also that of the scene. Every event archive on the discs of the GameCube releases has one such
 * file.
 *
 * "camera" is the word of the North American Xbox release, which prints "... camera loading" for
 * the file (0x22AD62) and "Camera CB" when it has loaded (0x22BA83). The names of the class, which
 * has no RTTI, and of its members are inferred. */
class PjsEventCamera {
  public:
    PjsEventCamera();
    /* Calls Release. */
    ~PjsEventCamera();

    /* When entry index of the scene's archive is a .SNB file, keeps its name, requests it and
     * returns true; returns false for another file. The object has to live until the archive calls
     * OnLoaded. */
    bool Load(TOneFile *archive, int index);
    /* The archive's callback: stores the file (data) in the object (user), and the file's camera
     * motion when it is a key frame file (PrepareKeyFrameFile). */
    static void OnLoaded(void *data, void *user);
    /* Whether there is no camera motion yet. */
    bool IsLoading() const;
    /* Releases the camera request and the camera mode and frees the file, once it has loaded. */
    void Release();

    /* Moves the camera on to frame of the event. */
    void SetFrame(float frame);
    /* Applies the motion at m_frame to the mode of camera unit 0, at the place of the event, and
     * gives the camera mode the view angles of the events (TPjsEventActionData). The first time it
     * also creates the camera mode and requests it. Does nothing while m_frame is negative. */
    void Update();
    /* The frame at which the motion ends, or 0 without a motion. */
    float GetEndFrame() const;

    /* The camera motion in the loaded file, and the file. */
    /* 0x00 */ const KeyFrameMotion *m_motion;
    /* 0x04 */ KeyFrameFile *m_file;
    /* 0x08 */ float m_frame;
    /* The motion has reached its end. */
    /* 0x0C */ bool m_isFinished;
    /* Update has created the camera mode and its request. */
    /* 0x0D */ bool m_hasRequest;
    /* 0x0E */ char m_fileName[0x40];
    /* 0x50 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
    /* 0x58 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_cameraMode;
};
CHECK_OFFSETOF(PjsEventCamera, m_request, 0x50);
CHECK_SIZEOF(PjsEventCamera, 0x60);

#endif
