#ifndef GAME_AUDIOLOOPMANAGERTASK_H
#define GAME_AUDIOLOOPMANAGERTASK_H

#include "Game/Task.h"
#include "layout_check.h"

/* AudioLoopManagerTask (class name from RTTI): the task whose Update passes every handle stored in
 * AudioLoopManager to AudioManager::Play each frame (AudioLoopManager::Update). */
class AudioLoopManagerTask : public Task {
  public:
    AudioLoopManagerTask(Task *parent);
    virtual ~AudioLoopManagerTask();
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(AudioLoopManagerTask, 0x28);

#endif
