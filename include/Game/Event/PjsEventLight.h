#ifndef GAME_EVENT_PJSEVENTLIGHT_H
#define GAME_EVENT_PJSEVENTLIGHT_H

#include "Game/Motion/KeyFrameFile.h"
#include "Game/Motion/LightMotionPlayer.h"
#include <dolphin/types.h>
#include "layout_check.h"

class TOneFile;

/* ".SNN", the extension of the files that PjsEventLight loads (name inferred). The scene tests
 * names against it too (TPjsEventActionScene::IsSnnFile). */
extern const char g_snnExtension[];

/* The light of an event scene. It plays the light motion of the scene's .SNN file on lighting entry
 * 0. None of the event archives on the discs of the GameCube releases has such a file.
 *
 * "light" is the word of the North American Xbox release, which prints "... light loading" for the
 * file (0x22ADF8) and "Light CB" when it has loaded (0x22C362), and in whose Load an assertion says
 * in Japanese that a scene has two lights or more (0x22C3A6). The names of the class, which has no
 * RTTI, and of its members are inferred. */
class PjsEventLight {
  public:
    PjsEventLight();
    /* Calls Release. */
    ~PjsEventLight();

    /* When entry index of the scene's archive is a .SNN file, keeps its name, requests it and
     * returns true; returns false for another file. The object has to live until the archive calls
     * OnLoaded. */
    bool Load(TOneFile *archive, int index);
    /* The archive's callback: stores the file (data) in the object (user), and the file's light
     * motion when it is a key frame file (PrepareKeyFrameFile), and creates the player. The file
     * has to have a light motion: without one the player has no light, and updating it reads the
     * light all the same (LightMotionPlayer.h). */
    static void OnLoaded(void *data, void *user);
    /* Whether the file is still loading. */
    bool IsLoading() const;
    /* Deletes the player and frees the file. */
    void Release();

    /* Sets the frame and calls Update, once the file has loaded. The player counts the frames of
     * the motion itself, so only the sign of frame matters. */
    void SetFrame(float frame);
    /* Moves the motion on by the time of one frame in seconds, unless m_frame is negative. */
    void Update();

    /* The light motion in the loaded file, the file, and the player of the motion. */
    /* 0x00 */ const KeyFrameMotion *m_motion;
    /* 0x04 */ KeyFrameFile *m_file;
    /* 0x08 */ LightMotionPlayer *m_motionPlayer;
    /* 0x0C */ float m_frame;
    /* The motion has reached its end. Nothing reads it. */
    /* 0x10 */ bool m_isFinished;
    /* 0x11 */ bool m_isLoading;
    /* 0x12 */ char m_fileName[0x40];
};
CHECK_OFFSETOF(PjsEventLight, m_fileName, 0x12);
CHECK_SIZEOF(PjsEventLight, 0x54);

#endif
