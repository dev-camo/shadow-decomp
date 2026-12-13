#ifndef GAME_FN_8040C340_H
#define GAME_FN_8040C340_H

#include "Game/PathCtrl.h"

extern "C" {
// fn_8040C340.cpp
float fn_8040C340(const UnkBss_80570B50 *record, const Fn8040Vector3 *point, Fn8040Vector3 *result);
// fn_8040C3AC.cpp
float fn_8040C3AC(const UnkBss_80570B50 *record, const Fn8040Vector3 *point);
/* Whether segment crosses the plane through record's first vector with normal its second, storing
 * the crossing point in hit when hit is not null (USA (GUPE8P) 0x8003BADC; placeholder name,
 * parameter roles inferred from its body, which measures both ends with fn_8040C340 and
 * fn_8040C3AC, and from RangeCylinder's cap tests). */
bool fn_8003BADC(const UnkSegment_80020A20 *segment, const UnkBss_80570B50 *record,
                 Fn8040Vector3 *hit);
}

#endif
