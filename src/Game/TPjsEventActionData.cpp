/* TPjsEventActionData (class name from RTTI): the state that the parts of the running event share
 * (USA (GUPE8P) 0x80172EE8-0x80172F48). File name inferred from the class.
 *
 * Why it is a file of its own: the static initializer, which the compiler writes last, ends its
 * code in front of the event manager's (0x80172F44), and in the PS2 release (SLUS-21261)
 * fn_80172EE8 (0x37F7A0) stands behind TPjsEventFolder.cpp, far from the actor table's functions
 * that precede it here (0x300390-0x300F5C). The PS2 release also has all eleven objects in one
 * section (0x9C5300-0x9C5368), which gives the order of their definitions. In the North American
 * Xbox release the function stands between those of two other files as well (0x227950). That
 * release repeats the constant 0.0001f once per source file, in front of the data that the file's
 * code uses, and between the copies of those two files (0x46DD24, 0x46DD38) it has one without such
 * data (0x46DD28). */
#include "Game/TPjsEventActionData.h"
#include <cstring>

int TPjsEventActionData::s_eventId;
int TPjsEventActionData::s_sceneId;
float TPjsEventActionData::s_frame;
TPjsEventActionScene *TPjsEventActionData::s_scenes[2];
RwV3d TPjsEventActionData::s_basePosition;
bool TPjsEventActionData::s_isLoading;
bool TPjsEventActionData::s_isHalfRate;
RwV3d TPjsEventActionData::s_keyPosition;
Vector3 TPjsEventActionData::s_position;
int TPjsEventActionData::s_keyIndex;
bool TPjsEventActionData::s_holdsLastFrame;

void TPjsEventActionData::fn_80172EE8() {
    s_eventId = -1;
    s_sceneId = -1;
    s_frame = 0.0f;
    memset(s_scenes, 0, sizeof(s_scenes));
    memset(&s_basePosition, 0, sizeof(s_basePosition));
    s_isLoading = false;
}
