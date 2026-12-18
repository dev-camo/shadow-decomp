/* The collision world (UnkWorld_80021B08): probe creation, attack dispatch to the probes' hits and
 * the world's constructor and destructor, with the inline copies the file emits. File name from
 * its first function; the original name is unknown. */
#include "Game/UnkWorld_80021B08.h"
#include "Game/UnkWorldEntry_800C7768.h"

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
