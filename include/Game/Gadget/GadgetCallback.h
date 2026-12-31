#ifndef GAME_GADGET_GADGETCALLBACK_H
#define GAME_GADGET_GADGETCALLBACK_H

#include "Game/Common/CharInfo.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>

class ColliDetectArgs;

/* Helpers for the collision callbacks of the gadgets: they look for the players and other objects
 * among the hits of args. A hit whose collision object or character info no longer exists is
 * skipped. All names are inferred, that of the file too. */

/* What the ForEach functions call for a hit, with its character info and the pointer that their
 * caller passes as context. */
typedef void (*ColliHitCallback)(boost::shared_ptr<CharInfo> hit, void *context);

/* Calls callback for each hit of a player (CharInfo::IsPlayer). A null callback is not called, here
 * and in the four functions below. */
void ForEachPlayerHit(ColliDetectArgs &args, ColliHitCallback callback, void *context);
/* The same for a player, but not for the vehicle of one (CharInfo::IsPlayerCharacter). */
void ForEachPlayerCharacterHit(ColliDetectArgs &args, ColliHitCallback callback, void *context);
/* The same for players and NPCs (CharInfo::IsPlayerOrNpc). */
void ForEachPlayerOrNpcHit(ColliDetectArgs &args, ColliHitCallback callback, void *context);
/* The same for the objects that can recover (CharInfo::CanRecover). */
void ForEachRecoverableHit(ColliDetectArgs &args, ColliHitCallback callback, void *context);
/* The same for the objects of this category. */
void ForEachHitOfCategory(ColliDetectArgs &args, ColliHitCallback callback, void *context,
                          CharInfo::Category category);

/* True when one of the hits is a player (CharInfo::IsPlayer). */
bool IsTouchedByPlayer(ColliDetectArgs &args);
/* True when one of the hits is a player or NPC (CharInfo::IsPlayerOrNpc). */
bool IsTouchedByPlayerOrNpc(ColliDetectArgs &args);
/* True when one of the hits is an object with this category and id. */
bool IsTouchedBy(ColliDetectArgs &args, CharInfo::Category category, CharInfo::Id id);

/* The count that the ELEVATOR gadget passes to AudioManager::Play for the looping sound that it
 * renews in every update: the sound's length in frames (2). */
extern const s16 g_loopSoundCount;

#endif
