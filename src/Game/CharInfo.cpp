#include "Game/CharInfo.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include <cstring>

/* Empty shared pointer initialized at startup (USA .sbss 0x805EF980). */
boost::shared_ptr<CharInfo> lbl_805EF980;

/* Definitions are in reverse address order for MWCC's -inline deferred emission. */

CharInfo::CharInfo(int arg0) {
    m_rotation.x = 0.0f;
    m_rotation.y = 0.0f;
    m_rotation.z = 0.0f;
    field_0x30 = 0;
    std::strcpy(field_0x3C, "");
    field_0x4C = 0;
    field_0x50 = arg0;
    field_0x54 = -1;
    field_0x58 = -1;
    fn_8040CE60(&m_position);
    fn_8040CE60(&field_0x18);
    fn_8040CE60(&field_0x24);
    fn_8040E970(&m_rotation);
    field_0x5C = 0;
    field_0x34 = 0;
    field_0x60 = &lbl_8057D6A0.field_0xC.field_0x14;
}

CharInfo::~CharInfo() {}

/* Copies at most 15 characters of name into field_0x3C and zeroes the first byte of field_0x4C
 * (object offset 0x4C, preserving the remaining three bytes). Requires non-null name. */
void CharInfo::fn_801DC984(const char *name) {
    std::strncpy(field_0x3C, name, 15);
    reinterpret_cast<char *>(&field_0x4C)[0] = '\0';
}

void CharInfo::fn_801DC980(CharCommand *command) {}

void CharInfo::fn_801DC97C(CharCommand *command) {}
