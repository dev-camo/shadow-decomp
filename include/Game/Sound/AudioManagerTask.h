#ifndef GAME_SOUND_AUDIOMANAGERTASK_H
#define GAME_SOUND_AUDIOMANAGERTASK_H

#include "Game/System/Task.h"
#include "layout_check.h"

/* AudioManagerTask (class name from RTTI, base Task): the task whose Update passes the frame time
 * to the audio manager (AudioManager::Update). InitializeGame creates it. */
class AudioManagerTask : public Task {
  public:
    AudioManagerTask(Task *parent);
    virtual ~AudioManagerTask();
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(AudioManagerTask, 0x28);

#endif
