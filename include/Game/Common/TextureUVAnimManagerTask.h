#ifndef GAME_COMMON_TEXTUREUVANIMMANAGERTASK_H
#define GAME_COMMON_TEXTUREUVANIMMANAGERTASK_H

#include "Game/System/Task.h"
#include "layout_check.h"

/* TextureUVAnimManagerTask (class name from RTTI, with Task as its only base): a task whose Update
 * passes its argument to TextureUVAnimManager::Update. InitializeGame allocates it (USA 0x801E253C)
 * and constructs it (0x801E255C) under the System root. */
class TextureUVAnimManagerTask : public Task {
  public:
    TextureUVAnimManagerTask(Task *parent);
    virtual ~TextureUVAnimManagerTask();
    virtual void Update(float dt);

    /* "TextureUVAnimManagerTask", which the constructor stores in m_name (name inferred). */
    static const char *s_name;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: a memberwise copy would duplicate Task's tree links. Declared and not
     * defined. */
    TextureUVAnimManagerTask(const TextureUVAnimManagerTask &);
    TextureUVAnimManagerTask &operator=(const TextureUVAnimManagerTask &);
};
CHECK_SIZEOF(TextureUVAnimManagerTask, 0x28);

#endif
