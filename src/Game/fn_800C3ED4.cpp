/* The collision world (UnkWorld_80021B08): probe creation, attack dispatch to the probes' hits and
 * the world's constructor and destructor, with the inline copies the file emits. File name from
 * its first function; the original name is unknown. */
#include "Game/UnkWorld_80021B08.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharInfo.h"
#include "Game/UnkWorldEntry_800C7768.h"

using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;

bool fn_800C3ED4(UnkWorld_80021B08 *world, CollisionResult *node) {
    boost::weak_ptr<CharaColliBase> target = fn_800587A0(&node->target);
    if (!target.expired()) {
        boost::shared_ptr<CharaColliBase> probe(target);
        if (probe) {
            boost::weak_ptr<CharaColliAttack> attack = fn_800C42D0(world, probe);
            if (!attack.expired()) {
                boost::shared_ptr<CharaColliAttack> locked(attack);
                if (locked) {
                    return !locked->field_0x1C.IsEmpty();
                }
            }
        }
    }
    return false;
}

/* The entries are not released (behaviour from the bytes: only the bit table is destroyed). */
UnkWorld_80021B08::~UnkWorld_80021B08() {}

UnkWorld_80021B08::UnkWorld_80021B08() : field_0x4(1), field_0x8(1, 1, true) {
    field_0x0 = new UnkWorldEntry_800C7768[1];
    field_0x0->Clear();
}

/* Not matching: the original sets up the weak pointer's address (addi r3) before it loads the
 * probe's pointer (USA (GUPE8P) 0x800C4BA0); ours does it after. */
void fn_800C4B8C(UnkWorld_80021B08 *world,
                 const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> &probe) {
    SonicteamUSA::System::CharaColli::CharaColliBase *object = probe.get();
    world->field_0x0[object->field_0x4].PushFront(probe);
}

void fn_800C40C4(UnkWorld_80021B08 *world, boost::weak_ptr<CharaColliAttack> attack,
                 CollisionResult *node, void *payload) {
    boost::shared_ptr<CharaColliBase> target = fn_800587A0(&node->target).lock();
    CharaColliBase *object = target.get();
    if (object == 0) {
        return;
    }
    /* The original tests the pointer a second time (USA (GUPE8P) 0x800C413C). */
    if (target) {
        fn_800C6220(world, attack, object, node, payload);
    }
}

void fn_800C4190(UnkWorld_80021B08 *world, boost::weak_ptr<CharaColliAttack> attack,
                 CollisionResultList *hits, void *payload) {
    UnkProbeIterator_80027374 iterator;

    for (iterator = hits->fn_8001EE04(); iterator != hits->fn_8001EDEC();
         fn_80027374(&iterator, 0)) {
        fn_800C40C4(world, attack, iterator.node, payload);
    }
}

boost::weak_ptr<CharaColliAttack> fn_800C42D0(UnkWorld_80021B08 *world,
                                              boost::shared_ptr<CharaColliBase> probe) {
    CharaColliBaseCharInfo *colli = dynamic_cast<CharaColliBaseCharInfo *>(probe.get());
    if (colli != 0) {
        return colli->field_0x38;
    }
    return lbl_805EE6A0;
}

bool fn_800C423C(UnkWorld_80021B08 *world, boost::weak_ptr<CharaColliAttack> attack, int arg2,
                 const AttackCallback &callback) {
    boost::shared_ptr<CharaColliAttack> locked = attack.lock();
    CharaColliAttack *object = locked.get();
    if (object == 0) {
        return false;
    }
    object->field_0x55 = 1;
    object->field_0x3C = arg2;
    object->field_0x1C = callback;
    return true;
}

boost::weak_ptr<CharaColliAttack> fn_800C4374(UnkWorld_80021B08 *world,
                                              boost::shared_ptr<CharaColliBase> probe) {
    CharaColliBaseCharInfo *colli = dynamic_cast<CharaColliBaseCharInfo *>(probe.get());
    if (colli != 0) {
        boost::shared_ptr<CharaColliAttack> attack(new CharaColliAttack());
        colli->field_0x38 = attack;
        attack->field_0x0 = probe;
        attack->m_owner = colli->m_owner;
        return attack;
    }
    return lbl_805EE6A0;
}

boost::weak_ptr<CharInfo> fn_800C4568(UnkWorld_80021B08 *world,
                                      boost::weak_ptr<CharaColliBase> target) {
    CharaColliBase *object;
    if (target.expired() || (object = target.lock().get()) == 0) {
        return lbl_805EE698;
    }
    CharaColliBaseCharInfo *colli = dynamic_cast<CharaColliBaseCharInfo *>(object);
    if (colli != 0) {
        return fn_800586EC(colli);
    }
    return lbl_805EE698;
}
