/* Functions that the vehicles share. The file name is inferred: here the files are linked in
 * alphabetical order, and this one is the last of the vehicles, behind VehicleData. That the two
 * are separate files shows in the PS2 release (SLUS-21261): these functions stand behind the code
 * of GadgetCommand (0x3FEC30), those of VehicleData behind the code of TVehicleBase (0x3E95F0).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Vehicle/VehicleUtility.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Vehicle/TVehicleBase.h"
#include "Game/Collision/CollisionResultList.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Weapon/Weapon.h"

using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

void fn_801C0ADC(void) {}

int fn_801C0AD4(void) {
    return 0;
}

boost::shared_ptr<CharaColliAttack> CreateVehicleAttack(boost::weak_ptr<CharInfo> owner,
                                                        AttackCallback hitBeforeCallback,
                                                        AttackCallback hitAfterCallback) {
    boost::shared_ptr<CharaColliAttack> attack =
        boost::shared_ptr<CharaColliAttack>(new CharaColliAttack());

    if (attack) {
        attack->SetAttack(ATTACK_LEVEL_3, 0.0f, ATTACK_KIND_BODY | ATTACK_KIND_VEHICLE,
                          hitBeforeCallback, hitAfterCallback);
        attack->m_owner = owner;
    }

    return attack;
}

void PickUpWeapons(Vehicle::TVehicleBase *vehicle, boost::shared_ptr<CharaColliBase> colli) {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();

    if (vehicle->GetDriver().expired()) {
        return;
    }
    if (!colli) {
        return;
    }

    CollisionResultList *hits = colli->GetHits();

    /* The original tests the list's address as well (0x801C06C0 in USA (GUPE8P)), although it
     * cannot be null here. */
    if (!hits) {
        return;
    }
    if (!CanPlayerPickUpWeapons(vehicle->GetDriver().lock())) {
        return;
    }

    for (CollisionResultIterator iterator(hits->Begin()); iterator != hits->End(); iterator++) {
        boost::weak_ptr<CharaColliBase> target = (*iterator)->GetTarget();
        boost::shared_ptr<CharInfo> charInfo = manager->GetOwner(target).lock();

        if (charInfo) {
            switch (charInfo->GetId()) {
            case CharInfo::ID_WEAPON:
                if (Weapon::CanPickUpInVehicle(charInfo->m_weaponKind)) {
                    charInfo->ReceiveCommand(
                        new UseCommand(boost::weak_ptr<CharInfo>(vehicle->GetSelf())));
                }
                break;
            }
        }
    }
}
