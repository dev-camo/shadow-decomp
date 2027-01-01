/* Container reward-spawn helpers SpawnContainerContents and SpawnSecretWeapons (USA (GUPE8P)
 * 0x8033E828..0x8033ED10, Japan (GUPJ8P) 0x8033EDD8..0x8033F2C0, PAL (GUPP8P)
 * 0x8033F604..0x8033FAEC; file name ContainerItem.cpp and function names inferred;
 * SpawnSecretWeapons is confirmed cdecl, free or static member function, in the North American
 * Xbox release at 0x1917B0): SpawnContainerContents creates what select says a container holds;
 * SpawnSecretWeapons checks save flags and invokes SpawnScatteringWeapon for each unlocked special
 * weapon (incrementing the dispatch count after each call even if task allocation or item creation
 * inside SpawnScatteringWeapon fails), falling back to a single SpawnScatteringWeapon call with
 * fallbackWeapon only when no unlocked-item calls to SpawnScatteringWeapon were made (save == 0 or
 * no unlock flag group matched). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * Translation-unit boundary and name evidence: in all three GameCube releases, .sdata2 repeats
 * 0.0f, 1.0f and 10.0f after ContainerDebris.cpp (SpawnContainerDebris), and
 * ThrowVacuumBomb.cpp repeats 0.0f after this unit and owns its own .ctors entry. In the PS2
 * release (SLUS-21261), SpawnContainerDebris (0x649B20) follows SpawnContainerContents (0x649560)
 * and SpawnSecretWeapons (0x649710), whereas the GameCube releases place SpawnContainerDebris
 * before them (USA 0x8033E644, 0x8033E828, 0x8033E9A0), consistent with separate translation units.
 * In the North American Xbox release, this folder links alphabetically, placing SpawnSecretWeapons
 * (0x1917B0..0x191A3A) and SpawnContainerContents (0x191A40..0x191C28) immediately between
 * ContainerHard (last method 0x191700..0x1917A7) and ContainerSecret (starting at 0x191C30), so
 * the original file name sorts between ContainerHard and ContainerSecret.
 *
 * Preconditions (unchecked in the bytes): in SpawnContainerContents, position must be non-null for
 * every value but SELECT_NONE and rotation for every value but SELECT_NONE and SELECT_RING; in
 * SpawnSecretWeapons, position and rotation must be non-null, and velocity must be non-null when no
 * unlocked-item calls to SpawnScatteringWeapon are made. */
#include "Game/Gadget/Common/ContainerSpawn.h"
#include "Game/Gadget/Common/EnergyCore.h"
#include "Game/Gadget/Common/HealingUnit.h"
#include "Game/Gadget/Common/ItemBox.h"
#include "Game/Gadget/Common/ScatteringRing.h"
#include "Game/Common/SaveData.h"
#include "Game/Gadget/Common/ScatteringWeapon.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/Geometry.h"
#include <dolphin/types.h>

static Weapon::Kind::Id s_specialWeaponIds[11] = {
    Weapon::Kind::Katana01,         Weapon::Kind::Katana02,     Weapon::Kind::SatelliteLaser01,
    Weapon::Kind::SatelliteLaser02, Weapon::Kind::VacuumEgg01,  Weapon::Kind::VacuumEgg02,
    Weapon::Kind::OmochaoGun01,     Weapon::Kind::OmochaoGun02, Weapon::Kind::HealCannon01,
    Weapon::Kind::HealCannon02,     Weapon::Kind::ShadowRifle};

void SpawnSecretWeapons(const Vector3 *position, const Angle3 *rotation, const Vector3 *velocity,
                        Weapon::Kind::Id fallbackWeapon) {
    static const float s_height = MetersToUnits(1.0f);

    int spawned = 0;
    SaveData *save = SaveData::Instance();
    if (save) {
        Weapon::Kind::Id weapons[6];
        for (int i = 0; i < 6; ++i) {
            weapons[i] = Weapon::Kind::None;
        }

        {
            int tier = -1;
            if (save->m_current.game.reachedEndings.Test(0)) {
                tier = 0;
            }
            if (save->m_current.game.reachedEndings.Test(1)) {
                tier++;
            }
            if (tier >= 0) {
                weapons[0] = s_specialWeaponIds[tier];
            }
        }

        {
            int tier = -1;
            if (save->m_current.game.reachedEndings.Test(2)) {
                tier = 0;
            }
            if (save->m_current.game.reachedEndings.Test(3)) {
                tier++;
            }
            if (tier >= 0) {
                weapons[1] = s_specialWeaponIds[2 + tier];
            }
        }

        {
            int tier = -1;
            if (save->m_current.game.reachedEndings.Test(4)) {
                tier = 0;
            }
            if (save->m_current.game.reachedEndings.Test(5)) {
                tier++;
            }
            if (tier >= 0) {
                weapons[2] = s_specialWeaponIds[4 + tier];
            }
        }

        {
            int tier = -1;
            if (save->m_current.game.reachedEndings.Test(6)) {
                tier = 0;
            }
            if (save->m_current.game.reachedEndings.Test(7)) {
                tier++;
            }
            if (tier >= 0) {
                weapons[3] = s_specialWeaponIds[6 + tier];
            }
        }

        {
            int tier = -1;
            if (save->m_current.game.reachedEndings.Test(8)) {
                tier = 0;
            }
            if (save->m_current.game.reachedEndings.Test(9)) {
                tier++;
            }
            if (tier >= 0) {
                weapons[4] = s_specialWeaponIds[8 + tier];
            }
        }

        if (save->m_current.game.reachedEndings.Test(SaveData::ENDING_LAST_STORY)) {
            weapons[5] = s_specialWeaponIds[10];
        }

        Vector3 pos(*position);
        pos.y += s_height;

        Weapon::Kind::Id *pWeapon = weapons;
        for (int i = 0; i < 6; ++i) {
            if (pWeapon[i] != Weapon::Kind::None) {
                Vector3 dir(0.0f, 1.0f, -1.0f);
                Matrix34 matrix;
                matrix.SetIdentity();
                matrix.RotateY(rotation->y);
                matrix.RotateY(DegreesToRadians(60.0f * (float)i));
                dir = matrix.TransformPoint(dir);
                dir *= 10.0f;
                SpawnScatteringWeapon(pos, *rotation, dir, pWeapon[i], -1);
                spawned++;
            }
        }
    }

    if (spawned == 0) {
        Vector3 pos(*position);
        pos.y += s_height;
        SpawnScatteringWeapon(pos, *rotation, *velocity, fallbackWeapon, -1);
    }
}

void SpawnContainerContents(Container::Select select, int value, const Vector3 *position,
                            const Angle3 *rotation) {
    switch (select) {
    case Container::SELECT_NONE:
        break;
    case Container::SELECT_ITEM: {
        Vector3 pos(*position);
        Angle3 rot(*rotation);
        SetItem::ItemBoxTask::Create(static_cast<SetItem::ItemBox::Type>(value), &pos, &rot, 0.5f);
        break;
    }
    case Container::SELECT_WEAPON: {
        Vector3 vel(0.0f, 1.0f, 0.0f);
        SpawnScatteringWeapon(*position, *rotation, vel, static_cast<Weapon::Kind::Id>(value), -1);
        break;
    }
    case Container::SELECT_RING: {
        ScatteringRing::ScatteringRingParams params;
        params.position = *position;
        params.ringCount = value;
        ScatteringRing::ScatteringRing::Create(params, true);
        break;
    }
    case Container::SELECT_HEAL_UNIT: {
        Vector3 pos(*position);
        pos.y -= 10.0f;
        HealingUnit::HealingUnit::Create(&pos, rotation, 500.0f);
        break;
    }
    case Container::SELECT_ENERGY_CORE: {
        Vector3 pos(*position);
        Angle3 rot(*rotation);
        EnergyCore::EnergyCoreTask::Create(static_cast<EnergyCore::Type>(value), &pos, &rot,
                                           500.0f);
        break;
    }
    case Container::SELECT_SECRET: {
        Vector3 vel(0.0f, 1.0f, 0.0f);
        SpawnSecretWeapons(position, rotation, &vel, static_cast<Weapon::Kind::Id>(value));
        break;
    }
    }
}
