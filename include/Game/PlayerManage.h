/* The filename is inferred from the Player::PlayerManageUnit RTTI name. */
#ifndef GAME_PLAYERMANAGE_H
#define GAME_PLAYERMANAGE_H

#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>

class CharInfo;
/* The manager returned by fn_80074194 keeps a list of character infos. */
class UnkManager_80074194;
namespace Player {
class Player;
}

/* A player id, initialised to 1 by PlayerManage.cpp. In USA (GUPE8P), fn_800AD298 stores here
 * (0x800AD334) the id that fn_800A8F08 gave the player it creates for index 1, as it stores the
 * id for index 0 in lbl_805EE588; fn_801D9964 passes it to fn_800A8B74, and fn_80176E84 also
 * reads it. */
extern s32 lbl_805E4968;
/* The id of the player created for index 0: fn_800AD298 stores fn_800A8F08's id for index 0 here
 * (USA 0x800AD31C-24). Callers pass it to fn_800A8B74; 43 functions read it. */
extern s32 lbl_805EE588;

/* Signatures inferred from the original callers and bodies. */
extern "C" {
/* Returns the manager (behaviour inferred): constructs a function-local static manager on first
 * use, registers its destructor and caches its address in a static pointer. The E3 2005
 * prototype (G9SJ8P) expands this sequence in its callers (62 copies), which suggests a header
 * inline accessor. */
UnkManager_80074194 *fn_80074194(void);
/* Returns the listed character info nearest to position, or an empty pointer when the list is
 * empty (behaviour inferred). */
boost::weak_ptr<CharInfo> fn_800A8A7C(UnkManager_80074194 *manager, const Fn8040Vector3 *position);
/* Returns the listed character info nearest to the segment (by fn_8003C660's distance), or an
 * empty pointer when the list is empty (behaviour inferred). The segment is taken by const
 * reference (inferred): the ELEC_LIGHT gadget passes a temporary whose constructor's result it
 * hands on. */
boost::weak_ptr<CharInfo> fn_800A8810(UnkManager_80074194 *manager,
                                      const Sonicteam::System::Geometry::Line &segment);
/* Returns the listed character info whose object has the word id at 0x298, or an empty pointer
 * when there is none (behaviour inferred). */
boost::weak_ptr<CharInfo> fn_800A8B74(UnkManager_80074194 *manager, s32 id);
/* Returns the listed character info whose player has the word id at 0x54, or an empty pointer
 * when there is none (behaviour inferred from its body, which takes the player from the manager
 * entry and reads 0x54 directly, USA 0x800A8C8C-94; the mission clear gadgets pass 0). */
boost::weak_ptr<CharInfo> fn_800A8C54(UnkManager_80074194 *manager, s32 id);
/* Erases from the list of the manager that fn_80074194 returns the first element whose pointee's
 * first word equals the pointer that player holds (behaviour from its body, which reads only the
 * first word at player). The destructor of PlayerWatch.cpp's Watch task passes the address of its
 * shared pointer member; the reference to a shared pointer is inferred from that one caller. */
void fn_800A8E5C(UnkManager_80074194 *manager, const boost::shared_ptr<Player::Player> &player);
/* Assigns the lowest non-negative id that no listed player has to the player's signed word at
 * 0x298 (fn_80077294), then appends a new PlayerManageUnit for the player (behaviour inferred). */
void fn_800A8F08(UnkManager_80074194 *manager, const boost::shared_ptr<Player::Player> &player);
/* Call each listed player's virtual fn_80073AA8 (fn_800A8DFC) or fn_80073A80 (fn_800A8D9C)
 * (behaviour inferred). */
void fn_800A8DFC(UnkManager_80074194 *manager);
void fn_800A8D9C(UnkManager_80074194 *manager);
/* Call fn_800794C8 (fn_800A8D48) or fn_80079404 (fn_800A8CF4) for each listed player
 * (behaviour inferred). */
void fn_800A8D48(UnkManager_80074194 *manager);
void fn_800A8CF4(UnkManager_80074194 *manager);
/* Respawns active players using the stage spawn data (USA 0x80176E84). */
void fn_80176E84(bool useOffset);
/* Returns true when charInfo resolves to a Player::PlayerBase with flag 0x12 set in
 * field_0xA8.field_0x0 (USA 0x800B77A0). */
bool fn_800B77A0(const boost::shared_ptr<CharInfo> &charInfo);
/* Resets/updates the player referenced by target when not expired (USA 0x800B7EF8; dereferences
 * target.lock() without a null check after checking expired()). */
void fn_800B7EF8(const boost::weak_ptr<CharInfo> &target);
}

#endif
