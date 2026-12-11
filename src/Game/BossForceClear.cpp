/* BossForceClear (class name from RTTI): see Game/BossForceClear.h. File name inferred from the
 * class. Definitions are in reverse address order (the compiler emits functions last-defined
 * first). */
#include "Game/BossForceClear.h"

BossForceClear::BossForceClear(Task *parent) : Task(parent), field_0x28(parent) {
    m_name = "ForceClear";
}

BossForceClear::~BossForceClear() {}

/* Does nothing. */
void BossForceClear::Update(float dt) {}

extern "C" bool fn_802DFA00(void) {
    return false;
}
