#ifndef GAME_SYSTEM_UPDATECLUMPUVANIM_H
#define GAME_SYSTEM_UPDATECLUMPUVANIM_H

struct RpClump;

/* For each material of clump that has UV animations: sets their time to time when it is not
 * negative, advances them by delta and applies them when the material's MatFX effect is a UV
 * transform. Does nothing for a null clump. Six of its callers pass a time step and -1.0f;
 * EggLastMech::SlotSwitch::Update passes 0.0f and the position of its reel, which sets the time.
 * The name is inferred. */
void UpdateClumpUVAnim(RpClump *clump, float delta, float time);

#endif
