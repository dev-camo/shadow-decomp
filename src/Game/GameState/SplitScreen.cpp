/* SplitScreen's Init (file name from the class). That it has a file of its own is inferred: here it
 * stands in front of BossRootTask's functions, but in the North American Xbox release (0x258320)
 * between those of GameState and FrameTime. */
#include "Game/GameState/SplitScreen.h"

namespace ScreenMode = SonicteamUSA::System::Camera::ScreenMode;

void SplitScreen::Init() {
    screenMode = ScreenMode::Single;
    cameraUnitIndices[0] = 0;
    cameraUnitIndices[1] = 0;
    mipmapK = g_defaultMipmapK;
}
