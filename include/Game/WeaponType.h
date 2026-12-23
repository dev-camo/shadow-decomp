#ifndef GAME_WEAPONTYPE_H
#define GAME_WEAPONTYPE_H

namespace Weapon {

/* A weapon type: the index of a record in the weapon type table (Game/fn_8005B760.cpp), 0 to 0x47.
 * An enum in the original: where ShadowWeapon::fn_800ADDD8 compares the types of the new and the
 * held weapon (USA (GUPE8P) 0x8023B238-0x8023B248), an accessor that returns an enum gives the
 * original's registers (r0 and r4), while int, long and unsigned types exchange them. The PS2
 * release (SLUS-21261) loads a word here (0x502054), although enums take one byte there when their
 * values allow it, so one enumerator must be large. The names are inferred, and the two enumerators
 * only state the range that the table gives; the original ones are unknown. */
enum WeaponType {
    WEAPON_TYPE_NONE = 0, /* no weapon: the table's record 0 has no description */
    WEAPON_TYPE_LAST = 0x47
};

} // namespace Weapon

#endif
