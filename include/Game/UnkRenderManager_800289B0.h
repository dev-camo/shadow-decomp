#ifndef GAME_UNKRENDERMANAGER_800289B0_H
#define GAME_UNKRENDERMANAGER_800289B0_H

#include "Game/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpWorld;
class UnkRenderManager_800289B0;

extern "C" {
/* Stores index in the byte at 0x456 when it lies in 0..16 (behaviour from its body; the meaning
 * of the index is unknown). */
void fn_80048390(UnkRenderManager_800289B0 *manager, s8 index);
/* When index differs from the byte at 0x454, passes the two 16-byte records of the 0x34-byte
 * entry index (at 0x20 + 0x34 * index) to fn_80048238 and the entry's two words, as floats, to
 * fn_8004815C, and stores index at 0x454 (behaviour from its body; purpose unknown). */
void fn_800482E0(UnkRenderManager_800289B0 *manager, s8 index);
/* Copies the byte at 0x455 to 0x456 when it lies in 0..16, then calls fn_800477BC (behaviour
 * from its body; purpose unknown). */
void fn_80047780(UnkRenderManager_800289B0 *manager);
/* For each index 0 to 7: with a null world passes the manager and the index to fn_80047E70;
 * otherwise passes them and world to fn_80047EC8 and then passes the manager to fn_80047780
 * (behaviour from its body; purpose unknown). */
void fn_80047DFC(UnkRenderManager_800289B0 *manager, RpWorld *world);
/* Stores index in the byte at 0x457 + slot when it lies in 0..16 (behaviour from its body; the
 * meaning of the slot is unknown, and it is not range-checked). */
void fn_80047DD4(UnkRenderManager_800289B0 *manager, s8 slot, s8 index);
}

/* The object that UnkRenderManagerSingleton_800289B0::Instance() returns (placeholder name; only
 * the byte the gadgets read and the world pointer at 0x45C are mapped). The drawing code selects an index
 * with fn_80048390 and applies it with ApplyIndex, then restores it with fn_80047780. Besides
 * the RING gadget and ScatteringRing::OnDraw, eight functions (fn_800382DC, fn_800383B4,
 * fn_800384F4, fn_800386C4, fn_80038AB8, fn_801641EC, fn_80238A98 and fn_80357BF4) follow
 * fn_80048390 with the same three instructions (call Instance(), load the byte at 0x456, call
 * fn_800482E0), which suggests the inline below. */
class UnkRenderManager_800289B0 {
  public:
    /* Stores in field_0x45C the world that fn_80460138 creates from a box of two corners
     * (USA (GUPE8P) 0x800487E4). */
    UnkRenderManager_800289B0();
    /* Destroys that world (fn_8045FFA0) when there is one (USA (GUPE8P) 0x80048790). */
    ~UnkRenderManager_800289B0();

    /* Passes the index at 0x456 to fn_800482E0 (name inferred). */
    void ApplyIndex() {
        fn_800482E0(this, field_0x456);
    }

    /* 0x000 */ u8 field_0x0[0x456];
    /* 0x456 */ s8 field_0x456; /* the index that fn_80048390 stores */
    /* 0x457 */ u8 field_0x457[0x45C - 0x457];
    /* When it is not null, CameraRender::Update adds fn_8000DCC0's camera to this world and
     * CameraRenderClose::Update removes it. */
    /* 0x45C */ RpWorld *field_0x45C;
};
CHECK_OFFSETOF(UnkRenderManager_800289B0, field_0x456, 0x456);
CHECK_OFFSETOF(UnkRenderManager_800289B0, field_0x45C, 0x45C);
/* The singleton's static object fills 0x460 bytes of .bss (USA (GUPE8P) 0x80570D18 to the end of
 * the section's part for that file, 0x80571178). */
CHECK_SIZEOF(UnkRenderManager_800289B0, 0x460);

/* The accessor and its creating function are expanded into one out-of-line copy (USA (GUPE8P)
 * 0x800289B0), as for the other classes with out-of-line constructors in Game/Singleton.h; that
 * the manager uses these templates is inferred from that code. */
typedef Sonicteam::System::Singleton<UnkRenderManager_800289B0,
                                     Sonicteam::System::CreateStatic<UnkRenderManager_800289B0> >
    UnkRenderManagerSingleton_800289B0;

#endif
