#include "Game/CharInfo.h"
#include "Game/GameState.h"
#include <cstring>

/* Empty shared pointer initialized at startup (USA .sbss 0x805EF980). */
boost::shared_ptr<CharInfo> lbl_805EF980;

/* Definitions are in reverse address order for MWCC's -inline deferred emission. */

CharInfo::CharInfo(Id id) {
    m_rotateOrder = ROTATE_ORDER_XYZ;
    std::strcpy(m_name, "");
    field_0x4C = 0;
    m_id = id;
    m_userID = -1;
    m_nodeIndex = -1;
    m_position.Clear();
    m_velocity.Clear();
    m_acceleration.Clear();
    fn_8040E970(&m_rotation);
    m_category = CATEGORY_NONE;
    m_weaponKind = 0;
    m_frameTime = &g_gameState.frameTime.character;
}

CharInfo::~CharInfo() {}

/* Requires non-null name. */
void CharInfo::SetName(const char *name) {
    std::strncpy(m_name, name, sizeof(m_name) - 1);
    //! @bug The original writes the terminator one byte behind the array, into field_0x4C. A name
    //! of 15 or more characters is then followed by the last byte of the array, which nothing sets.
#ifdef SHADOW_MATCHING
    m_name[sizeof(m_name)] = '\0';
#else
    m_name[sizeof(m_name) - 1] = '\0';
#endif
}

void CharInfo::ReceiveCommand(CharCommand *command) {}

void CharInfo::fn_801DC97C(CharCommand *command) {}
