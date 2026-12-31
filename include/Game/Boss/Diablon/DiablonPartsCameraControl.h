#ifndef GAME_BOSS_DIABLON_DIABLONPARTSCAMERACONTROL_H
#define GAME_BOSS_DIABLON_DIABLONPARTSCAMERACONTROL_H

#include "Game/Boss/Diablon/DiablonPartsBase.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* Creates the CameraControl part beneath parent. The caller at USA (GUPE8P) 0x802DA0B0 ignores the
 * result; the name, base-pointer return type and reference spelling are inferred. */
PartsBase *CreateCameraControl(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

#endif
