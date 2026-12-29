/* BossForceClear (class name from RTTI): see Game/BossForceClear.h. File name inferred from the
 * class. Definitions are in reverse address order (the compiler emits functions last-defined
 * first). */
#include "Game/BossForceClear.h"

BossForceClear::BossForceClear(Task *parent) : Task(parent), m_bossTask(parent) {
    m_name = "ForceClear";
}

BossForceClear::~BossForceClear() {}

/* Does nothing. */
void BossForceClear::Update(float dt) {}

bool BossForceClear::IsTriggered() {
    return false;
}
