/* Copies the build settings from the default parameters. File name from its only function; the
 * original name is unknown. That it is a file of its own is inferred: in .bss the default
 * parameters stand before the state that fn_800CBB10 sets up, while GC/2.7 puts the statics of
 * inline functions behind a file's own variables. The PS2 release (SLUS-21261) has the two
 * functions far apart, the North American Xbox release has three other files between them, and the
 * E3 2005 prototype (G9SJ8P) has no function of fn_800CBB10.cpp here. */
#include "Game/TGameDefaultParam.h"
#include "Game/UnkGlobal_8057D6A0.h"

extern "C" void fn_800CBA58(UnkBuildSettings_800CBA58 *settings) {
    settings->rom = TGameDefaultParam::Instance()->field_0x0;
    settings->region = TGameDefaultParam::Instance()->field_0x4;
    settings->area = TGameDefaultParam::Instance()->field_0x8;
}
