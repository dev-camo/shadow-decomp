#ifndef GAME_AUDIOLOOPMANAGERTASK_H
#define GAME_AUDIOLOOPMANAGERTASK_H

#include "Game/Task.h"
#include "layout_check.h"

/* AudioLoopManagerTask (class name from RTTI): the task whose Update passes every handle stored in
 * UnkSoundList_801D3CC8 to AudioManager::Play each frame (UnkSoundList_801D3CC8::fn_801D42B0). */
class AudioLoopManagerTask : public Task {
  public:
    AudioLoopManagerTask(Task *parent);
    virtual ~AudioLoopManagerTask();
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(AudioLoopManagerTask, 0x28);

#endif
