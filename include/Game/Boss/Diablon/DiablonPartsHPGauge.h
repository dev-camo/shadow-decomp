#ifndef GAME_BOSS_DIABLON_DIABLONPARTSHPGAUGE_H
#define GAME_BOSS_DIABLON_DIABLONPARTSHPGAUGE_H

#include "Game/Boss/Diablon/DiablonPartsBase.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* Creates the HPGauge part (Boss::Diablon::Parts::HPGauge, 0x28 bytes, constructor 0x802DA738)
 * beneath parent. The caller at USA (GUPE8P) 0x802DA0A0 ignores the result; the name, base-pointer
 * return type and reference spelling are inferred. */
PartsBase *CreateHPGauge(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

#endif
