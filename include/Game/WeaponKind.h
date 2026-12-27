#ifndef GAME_WEAPONKIND_H
#define GAME_WEAPONKIND_H

namespace Weapon {

/* The kinds of the weapons: the index of a record in the weapon table (Game/fn_8005B760.cpp) and in
 * the table of the bullets (Game/fn_80051AC8.cpp). The enumerators are the names in the weapons'
 * descriptions; the last four weapons have no description and are named after the namespaces of
 * their classes. The kinds 6 and 46 are not used.
 *
 * An enumeration in the original: where ShadowWeapon::fn_800ADDD8 compares the kinds of the new and
 * the held weapon (USA (GUPE8P) 0x8023B238-0x8023B248), an accessor that returns an enum gives the
 * original's registers (r0 and r4), while int, long and unsigned types exchange them. The PS2
 * release (SLUS-21261) loads a word here (0x502054), although enums take one byte there when their
 * values allow it, so the original has an enumerator that needs more; it is unknown. Kind and Id
 * are inferred names. Their form is that of ShootingGame::Kind::__Kind, which the RTTI strings
 * give, and of the weapons' Type::Laser (Game/WeaponBase.h). */
namespace Kind {
enum Id {
    None = 0,

    HandGun = 1,
    SubMachineGun,
    AutoRifle,
    AntiAircraftRifle,
    Vulcan,

    EggGun = 7,
    LightShot,
    FlashShot,
    RingShot,
    HeavyShot,

    Grenade = 12,
    Bazooka,
    TankCannon,
    BlackBarrel,
    BigBarrel,
    EggBazooka,

    AntiTankMissile = 18,
    RocketLauncher4,
    RocketLauncher8,
    WormShooter,
    WideWormShooter,
    BigWormShooter,

    VacuumPod = 24,
    LaserRifle,
    Splitter,
    Reflector,

    /* Built into vehicles and gadgets: nobody can carry them. */
    GunBattery = 28,
    BKBattery,

    SurvivalKnife = 30,
    BlackSword,
    DarkHammer,
    EggSpear,

    /* What the STICK gadgets of a stage leave when they break, to strike with. The digits are the
     * stage's number; stage 500 has none, and the kind in its place, 46, stays free. */
    Stick0100 = 34,
    Stick0200,
    Stick0201,
    Stick0202,
    Torch0300,
    Stick0301,
    Stick0302,
    Stick0400,
    Stick0401,
    Stick0402,
    Stick0403,
    Stick0404,
    Stick0501 = 47,
    Stick0502,
    Stick0503,
    Stick0504,
    Stick0600,
    Stick0601,
    Stick0602,
    Stick0603,
    Stick0604,
    Stick0700,

    /* The special weapons, two levels of each but the last. */
    Katana01 = 57,
    Katana02,
    SatelliteLaser01,
    SatelliteLaser02,
    VacuumEgg01,
    VacuumEgg02,
    OmochaoGun01,
    OmochaoGun02,
    HealCannon01,
    HealCannon02,
    ShadowRifle,

    /* The missiles of the vehicle AirBolt, the weapons built into four of the two-player characters
     * and Super Shadow's spear. */
    AirBolt = 68,
    EmbeddedGun,
    EmbeddedBazooka,
    ChaosSpear,

    Count
};
} // namespace Kind

} // namespace Weapon

#endif
