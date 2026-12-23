#ifndef GAME_FN_80254E90_H
#define GAME_FN_80254E90_H

extern "C" {
/* The four callbacks of the "Sky" stage's record: fn_80254EFC, fn_80254ED8, fn_80254EB4 and
 * fn_80254E90 in the order of its slots (USA (GUPE8P) 0x804C4FC4; see UnkObject_800B74B4.h). Each
 * calls one function of Game/EscapePlane.cpp and returns 1 (return type inferred). */
bool fn_80254E90(void);
bool fn_80254EB4(void);
bool fn_80254ED8(void);
bool fn_80254EFC(void);
}

#endif
