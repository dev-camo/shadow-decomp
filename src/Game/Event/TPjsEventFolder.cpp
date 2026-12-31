/* TPjsEventFolder (class name from RTTI). File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Event/TPjsEventFolder.h"

const char *TPjsEventFolder::s_name = "TPjsEventFolder";

TPjsEventFolder::TPjsEventFolder(Task *parent) : Task(parent) {
    m_name = s_name;
}

TPjsEventFolder::~TPjsEventFolder() {}
