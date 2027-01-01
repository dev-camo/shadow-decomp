/* TPjsEventFolder (class name from RTTI). The file name is inferred from the class and the link
 * order: the North American Xbox release links most files of this folder in alphabetical order, and
 * this one (0x226C50) stands between EventControl.cpp and EventMovieManager.cpp there. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Event/EventFolder.h"

const char *TPjsEventFolder::s_name = "TPjsEventFolder";

TPjsEventFolder::TPjsEventFolder(Task *parent) : Task(parent) {
    m_name = s_name;
}

TPjsEventFolder::~TPjsEventFolder() {}
