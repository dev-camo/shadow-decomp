#ifndef GAME_EVENT_TPJSEVENTFOLDER_H
#define GAME_EVENT_TPJSEVENTFOLDER_H

#include "Game/System/Task.h"
#include "layout_check.h"

/* TPjsEventFolder (class name from RTTI): a task without members of its own that overrides only the
 * destructor. EventControl::Initialize creates one under the Scene root and keeps it in
 * m_folder. */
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
