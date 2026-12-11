#ifndef GAME_DIABLONPARTSHPGAUGE_H
#define GAME_DIABLONPARTSHPGAUGE_H

#include "Game/DiablonPartsBase.h"

extern "C" {
/* Creates the HPGauge part (Boss::Diablon::Parts::HPGauge, 0x28 bytes, constructor 0x802DA738)
 * beneath parent. The caller at USA (GUPE8P) 0x802DA0A0 ignores the result; the base-pointer
 * return type and reference spelling are inferred. */
Boss::Diablon::Parts::PartsBase *
fn_802DA638(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon);
}

#endif
