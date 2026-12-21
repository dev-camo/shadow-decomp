#ifndef GAME_BLACKDOOMVARPARAM_H
#define GAME_BLACKDOOMVARPARAM_H

#include "Game/BossCharInfo.h"
#include "Game/BossVarParam.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct UnkMotionEventPayload_802A5A20;

/* The constructor and destructor of BlackDoomVarParam are inline; the linker keeps the copies in
 * the BLACK_DOOM unit (constructor 0x802835B8, destructor 0x80282E24). */

/* The 0x7C-byte block of settings at 0x74 of BlackDoomVarParam (placeholder name; the meanings of
 * the values are unknown). */
struct UnkBlackDoomParams_802835B8 {
    UnkBlackDoomParams_802835B8() {
        field_0x0 = 100.0f;
        field_0x4 = 1.2f;
        field_0x8 = 100.0f;
        field_0xC = 20.0f;
        field_0x10 = 120.0f;
        field_0x14 = 5.0f;
        field_0x18 = 0.5f;
        field_0x1C = 500;
        field_0x20 = 3;
        field_0x24 = 80.0f;
        field_0x28 = 280.0f;
        field_0x2C = 10.0f;
        field_0x30 = 5.0f;
        field_0x34 = 10.0f;
        field_0x38 = 30.0f;
        field_0x3C = 50.0f;
        field_0x40 = 60.0f;
        field_0x44 = 30.0f;
        field_0x48 = 300.0f;
        field_0x4C = 70.0f;
        field_0x50 = 0.3f;
        field_0x54 = 300.0f;
        field_0x58 = 400.0f;
        field_0x5C = 1.0f;
        field_0x60 = 100.0f;
        field_0x64 = 2.0f;
        field_0x68 = -1;
        field_0x6C = 1.0f;
        field_0x70 = 0.2f;
        field_0x74 = 10.0f;
        field_0x78 = 2.0f;
    }

    /* 0x00 */ float field_0x0;
    /* 0x04 */ float field_0x4;
    /* 0x08 */ float field_0x8;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
    /* 0x18 */ float field_0x18;
    /* 0x1C */ s32 field_0x1C;
    /* 0x20 */ s32 field_0x20;
    /* 0x24 */ float field_0x24;
    /* 0x28 */ float field_0x28;
    /* 0x2C */ float field_0x2C;
    /* 0x30 */ float field_0x30;
    /* 0x34 */ float field_0x34;
    /* 0x38 */ float field_0x38;
    /* 0x3C */ float field_0x3C;
    /* 0x40 */ float field_0x40;
    /* 0x44 */ float field_0x44;
    /* 0x48 */ float field_0x48;
    /* 0x4C */ float field_0x4C;
    /* 0x50 */ float field_0x50;
    /* 0x54 */ float field_0x54;
    /* 0x58 */ float field_0x58;
    /* 0x5C */ float field_0x5C;
    /* 0x60 */ float field_0x60;
    /* 0x64 */ float field_0x64;
    /* 0x68 */ s32 field_0x68;
    /* 0x6C */ float field_0x6C;
    /* 0x70 */ float field_0x70;
    /* 0x74 */ float field_0x74;
    /* 0x78 */ float field_0x78;
};
CHECK_SIZEOF(UnkBlackDoomParams_802835B8, 0x7C);

/* A slot of BlackDoomVarParam::m_alterEgos (placeholder type name). The constructor of
 * BlackDoomCtrlUnit_AlterEgo (0x802C0B2C) claims the next free slot, sets field_0x0 and
 * field_0x4 to 0 and copies the position of the boss to field_0x8 and the second angle of its
 * m_rotation to field_0x14; the mode units test and set field_0x0 (values 4 to 7 seen). The
 * implicit constructor does nothing (Fn8040Vector3's is empty); the linker keeps its copy at
 * 0x802838A0. */
struct UnkBlackDoomAlterEgoSlot {
    /* 0x00 */ s32 field_0x0;
    /* 0x04 */ u8 field_0x4;
    /* 0x08 */ Fn8040Vector3 field_0x8;
    /* 0x14 */ float field_0x14;
};
CHECK_SIZEOF(UnkBlackDoomAlterEgoSlot, 0x18);

/* BlackDoomVarParam (class name from RTTI; base BossVarParam): the variables of the BLACK_DOOM
 * boss. */
class BlackDoomVarParam : public BossVarParam {
  public:
    BlackDoomVarParam() {
        m_charInfo = boost::shared_ptr<BossCharInfo>(new BossCharInfo(0xAA));
        field_0x24 = 0.0f;
        field_0x48 = lbl_805E07A0;
        field_0x150 = 0;
        field_0x100 = 0;
        field_0x101 = 0;
        field_0x102 = 0;
        field_0x104 = 0.0f;
        field_0x108 = 0.0f;
        field_0x120 = 0.0f;
        field_0x15C = 0;
        field_0x154 = 0.0f;
        field_0x284 = 0;
        field_0x114 = -1;
        field_0x110 = -1;
        field_0x10C = -1;
        field_0x118 = 0;
        field_0x170[2] = 1;
        field_0x170[1] = 1;
        field_0x170[0] = 1;
        field_0x160 = 0.0f;
        field_0x168 = 1.0f;
        field_0x16C = 1.0f;
        field_0x18C = 0;
        field_0x188 = 0;
        m_alterEgoCount = 0;
    }
    virtual ~BlackDoomVarParam() {}

    /* The number of alter egos (name inferred). BlackDoom::Init creates this many, and the alter
     * ego's constructor compares m_alterEgoCount with it before it takes a slot. Both read it
     * through the object: MWCC then loads the value (USA (GUPE8P) 0x80283040 and 0x802C0BE0) and
     * emits the weak object after the type names in .sdata2 (0x805F81E8). It folds the qualified
     * name BlackDoomVarParam::kAlterEgoLimit into a constant instead. */
    static const int kAlterEgoLimit = 10;

    /* 0x074 */ UnkBlackDoomParams_802835B8 m_params;
    /* Init copies the position of the boss here. */
    /* 0x0F0 */ Fn8040Vector3 field_0xF0;
    /* 0x0FC */ float field_0xFC;
    /* 0x100 */ u8 field_0x100;
    /* 0x101 */ u8 field_0x101;
    /* 0x102 */ u8 field_0x102;
    /* 0x104 */ float field_0x104;
    /* 0x108 */ float field_0x108;
    /* 0x10C */ s32 field_0x10C;
    /* 0x110 */ s32 field_0x110;
    /* 0x114 */ s32 field_0x114;
    /* 0x118 */ s32 field_0x118;
    /* 0x11C */ float field_0x11C;
    /* 0x120 */ float field_0x120;
    /* 0x124 */ Fn8040Vector3 field_0x124;
    /* 0x130 */ Fn8040Vector3 field_0x130;
    /* 0x13C */ Fn8040Vector3 field_0x13C;
    /* 0x148 */ float field_0x148;
    /* 0x14C */ float field_0x14C;
    /* 0x150 */ u8 field_0x150;
    /* 0x154 */ float field_0x154;
    /* 0x158 */ float field_0x158;
    /* 0x15C */ s32 field_0x15C;
    /* 0x160 */ float field_0x160;
    /* 0x164 */ float field_0x164;
    /* 0x168 */ float field_0x168;
    /* 0x16C */ float field_0x16C;
    /* One flag per attack of BlackDoomModeCtrlUnit_ATK_READY (disk, meteor and boomerang, in that
     * order), set when the attack is chosen. ATK_READY chooses among the clear ones and clears all
     * three when every one is set; the constructor sets them, so the first choice clears them. */
    /* 0x170 */ u8 field_0x170[3];
    /* 0x174 */ Fn8040Vector3 field_0x174;
    /* 0x180 */ float field_0x180;
    /* The number of slots of m_alterEgos in use (name inferred): each BlackDoomCtrlUnit_AlterEgo
     * constructor takes the next one while fewer than kAlterEgoLimit are in use. */
    /* 0x184 */ s32 m_alterEgoCount;
    /* 0x188 */ s32 field_0x188;
    /* 0x18C */ s32 field_0x18C;
    /* The wait of BlackDoomModeCtrlUnit_ATK_READY before it chooses an attack. */
    /* 0x190 */ float field_0x190;
    /* One slot per alter ego (name inferred). */
    /* 0x194 */ UnkBlackDoomAlterEgoSlot m_alterEgos[kAlterEgoLimit];
    /* 0x284 */ UnkMotionEventPayload_802A5A20 *field_0x284;
};
CHECK_SIZEOF(BlackDoomVarParam, 0x288);

#endif
