#ifndef GAME_TPJSEVENTFOLDER_H
#define GAME_TPJSEVENTFOLDER_H

#include "Game/Task.h"
#include "layout_check.h"

/* TPjsEventFolder (class name from RTTI): a task without members of its own that overrides only the
 * destructor. UnkObject_801723E0::Initialize creates one under the Scene root and keeps it at 0x4
 * of its object. */
class TPjsEventFolder : public Task {
  public:
    TPjsEventFolder(Task *parent);
    virtual ~TPjsEventFolder();

    /* The class name the constructor stores in m_name (name inferred). */
    static const char *s_name;

  private:
    /* Not copyable (declared only, as in C++03): an implicit copy would duplicate the task links. */
    TPjsEventFolder(const TPjsEventFolder &);
    TPjsEventFolder &operator=(const TPjsEventFolder &);
};
CHECK_SIZEOF(TPjsEventFolder, 0x28);

#endif
