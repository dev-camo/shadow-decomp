/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h come first, in that order, because
 * they emit the RTTI records for TNumEdit and its derived classes and for CharaColliBase and
 * CharaColliBaseCharInfo, whose name strings open this file's .rodata in the original (USA (GUPE8P)
 * 0x804CA768), as in GunRobot's file. Revisit with TNumEdit.h's placeholder casts. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GunSoldier.h"
#include "Game/EnemyTarget.h"
#include "Game/CharInfo.h"
#include "Game/EnemyCharInfo.h"
#include "Game/AngleConversion.h"
#include "Game/CharaColliAttack.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/fn_801A4430.h"
#include "Game/UnkEnemyParaData_8017B8E4.h"
#include "Game/Unk802CD448.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_80169BB0.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkGadgetOwner_800C9CD0.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_801A1FA0.h"
#include <cstdio>

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

namespace GunSoldier {

/* Parameter groups passed to EnemyParamCommon's slot 0x40 (layout from its readers). */
const UnkEnemyParaEntry_800C9178 lbl_805F55A0[1] = {
    {1, -1, -1, 30, 1},
};

const UnkEnemyParaEntry_800C9178 lbl_805F55A8[1] = {
    {2, -1, -1, 30, 1},
};

const UnkEnemyParaEntry_800C9178 lbl_805F55B0[1] = {
    {3, -1, -1, 30, 1},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA828[2] = {
    {12, -1, -1, 30, 0},
    {12, -1, -1, 0, 1},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA838[2] = {
    {13, -1, -1, 30, 0},
    {13, -1, -1, 0, 1},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA848[2] = {
    {14, -1, -1, 30, 0},
    {14, -1, -1, 0, 1},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA858[2] = {
    {28, -1, -1, 30, 0},
    {28, -1, -1, 0, 1},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA868[4] = {
    {4, -1, 14, 0, 0},
    {4, 14, 15, 0, 2},
    {4, 15, -1, 0, 0},
    {31, -1, -1, 0, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA888[4] = {
    {5, -1, 14, 0, 0},
    {5, 14, 15, 0, 2},
    {5, 15, -1, 0, 0},
    {32, -1, -1, 0, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA8A8[2] = {
    {6, -1, -1, 30, 0},
    {6, -1, -1, 0, 1},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA8B8[2] = {
    {7, -1, -1, 30, 0},
    {7, -1, -1, 0, 1},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA8C8[3] = {
    {4, -1, 14, 0, 0},
    {4, 14, 15, 0, 2},
    {4, 15, -1, 0, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA8E0[3] = {
    {5, -1, 14, 0, 0},
    {5, 14, 15, 0, 2},
    {5, 15, -1, 0, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_805F55B8[1] = {
    {11, -1, -1, 20, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_805F55C0[1] = {
    {49, -1, -1, 10, 1},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA8F8[2] = {
    {8, -1, -1, 30, 2},
    {10, -1, -1, 0, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_805F55C8[1] = {
    {1, -1, -1, 30, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_805F55D0[1] = {
    {2, -1, -1, 30, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_805F55D8[1] = {
    {3, -1, -1, 30, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_805F55E0[1] = {
    {29, -1, -1, 30, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_805F55E8[1] = {
    {30, -1, -1, 30, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_805F55F0[1] = {
    {26, -1, -1, 30, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA908[4] = {
    {37, -1, -1, 10, 0},
    {37, 10, -1, 30, 0},
    {16, -1, -1, 0, 0},
    {1, -1, -1, 30, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA928[4] = {
    {38, -1, -1, 10, 0},
    {38, 10, -1, 30, 0},
    {17, -1, -1, 0, 0},
    {2, -1, -1, 30, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA948[4] = {
    {39, -1, -1, 10, 0},
    {39, 10, -1, 30, 0},
    {18, -1, -1, 0, 0},
    {3, -1, -1, 30, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA968[6] = {
    {40, -1, -1, 10, 0}, {40, 10, -1, 30, 0}, {19, -1, -1, 0, 0},
    {19, -1, -1, 0, 0},  {19, -1, -1, 0, 0},  {19, -1, -1, 0, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA998[6] = {
    {41, -1, -1, 10, 0}, {41, 10, -1, 30, 0}, {20, -1, -1, 0, 0},
    {20, -1, -1, 0, 0},  {20, -1, -1, 0, 0},  {20, -1, -1, 0, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA9C8[6] = {
    {42, -1, -1, 10, 0}, {42, 10, -1, 30, 0}, {21, -1, -1, 0, 0},
    {21, -1, -1, 0, 0},  {21, -1, -1, 0, 0},  {21, -1, -1, 0, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_804CA9F8[10] = {
    {43, -1, -1, 10, 0}, {43, 10, -1, 30, 0}, {22, -1, -1, 0, 0}, {22, -1, -1, 0, 0},
    {22, -1, -1, 0, 0},  {22, -1, -1, 0, 0},  {22, -1, -1, 0, 0}, {22, -1, -1, 0, 0},
    {22, -1, -1, 0, 0},  {22, -1, -1, 0, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_804CAA48[10] = {
    {44, -1, -1, 10, 0}, {44, 10, -1, 30, 0}, {23, -1, -1, 0, 0}, {23, -1, -1, 0, 0},
    {23, -1, -1, 0, 0},  {23, -1, -1, 0, 0},  {23, -1, -1, 0, 0}, {23, -1, -1, 0, 0},
    {23, -1, -1, 0, 0},  {23, -1, -1, 0, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_804CAA98[11] = {
    {46, -1, -1, 10, 0}, {46, 10, -1, 30, 0}, {24, -1, -1, 0, 0}, {24, -1, -1, 0, 0},
    {24, -1, -1, 0, 0},  {24, -1, -1, 0, 0},  {24, -1, -1, 0, 0}, {24, -1, -1, 0, 0},
    {24, -1, -1, 0, 0},  {24, -1, -1, 0, 0},  {24, -1, -1, 0, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_804CAAF0[4] = {
    {33, -1, -1, 10, 0},
    {33, 10, -1, 30, 0},
    {15, -1, -1, 0, 0},
    {1, -1, -1, 30, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_804CAB10[4] = {
    {45, -1, -1, 10, 0},
    {45, 10, -1, 30, 0},
    {25, -1, -1, 0, 0},
    {1, -1, -1, 30, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_804CAB30[2] = {
    {47, -1, -1, 10, 0},
    {47, -1, -1, 0, 0},
};

const UnkEnemyParaEntry_800C9178 lbl_805F55F8[1] = {
    {9, -1, -1, 30, 0},
};

const UnkEnemyParaGroup_800C961C lbl_804CAB40[105] = {
    {lbl_805F55A0, 1, -3},  {lbl_805F55A8, 1, -3},  {lbl_805F55B0, 1, -3},  {lbl_804CA828, 2, -3},
    {lbl_804CA838, 2, -3},  {lbl_804CA848, 2, -3},  {lbl_804CA858, 2, -3},  {lbl_804CA868, 4, -3},
    {lbl_804CA888, 4, -3},  {lbl_804CA8A8, 2, -3},  {lbl_804CA8B8, 2, -3},  {lbl_804CA8C8, 3, -3},
    {lbl_804CA8E0, 3, -3},  {lbl_805F55B8, 1, -3},  {lbl_805F55C0, 1, -3},  {lbl_804CA8F8, 2, -3},
    {lbl_805F55C8, 1, -3},  {lbl_805F55D0, 1, -3},  {lbl_805F55D8, 1, -3},  {lbl_805F55E0, 1, -3},
    {lbl_805F55E8, 1, -3},  {lbl_805F55F0, 1, -3},  {lbl_804CA908, 4, -3},  {lbl_804CA928, 4, -3},
    {lbl_804CA948, 4, -3},  {lbl_804CA968, 6, -3},  {lbl_804CA998, 6, -3},  {lbl_804CA9C8, 6, -3},
    {lbl_804CA9F8, 10, -3}, {lbl_804CAA48, 10, -3}, {lbl_804CAA98, 11, -3}, {lbl_804CAAF0, 4, -3},
    {lbl_804CAB10, 4, -3},  {lbl_804CAB30, 2, -3},  {lbl_805F55F8, 1, -3},  {lbl_805F55A0, 1, -3},
    {lbl_805F55A8, 1, -3},  {lbl_805F55B0, 1, -3},  {lbl_804CA828, 2, -3},  {lbl_804CA838, 2, -3},
    {lbl_804CA848, 2, -3},  {lbl_804CA858, 2, -3},  {lbl_804CA868, 4, -3},  {lbl_804CA888, 4, -3},
    {lbl_804CA8A8, 2, -3},  {lbl_804CA8B8, 2, -3},  {lbl_804CA8C8, 3, -3},  {lbl_804CA8E0, 3, -3},
    {lbl_805F55B8, 1, -3},  {lbl_805F55C0, 1, -3},  {lbl_804CA8F8, 2, -3},  {lbl_805F55C8, 1, -3},
    {lbl_805F55D0, 1, -3},  {lbl_805F55D8, 1, -3},  {lbl_805F55E0, 1, -3},  {lbl_805F55E8, 1, -3},
    {lbl_805F55F0, 1, -3},  {lbl_804CA908, 4, -3},  {lbl_804CA928, 4, -3},  {lbl_804CA948, 4, -3},
    {lbl_804CA968, 6, -3},  {lbl_804CA998, 6, -3},  {lbl_804CA9C8, 6, -3},  {lbl_804CA9F8, 10, -3},
    {lbl_804CAA48, 10, -3}, {lbl_804CAA98, 11, -3}, {lbl_804CAAF0, 4, -3},  {lbl_804CAB10, 4, -3},
    {lbl_804CAB30, 2, -3},  {lbl_805F55F8, 1, -3},  {lbl_805F55A0, 1, -3},  {lbl_805F55A8, 1, -3},
    {lbl_805F55B0, 1, -3},  {lbl_804CA828, 2, -3},  {lbl_804CA838, 2, -3},  {lbl_804CA848, 2, -3},
    {lbl_804CA858, 2, -3},  {lbl_804CA868, 4, -3},  {lbl_804CA888, 4, -3},  {lbl_804CA8A8, 2, -3},
    {lbl_804CA8B8, 2, -3},  {lbl_804CA8C8, 3, -3},  {lbl_804CA8E0, 3, -3},  {lbl_805F55B8, 1, -3},
    {lbl_805F55C0, 1, -3},  {lbl_804CA8F8, 2, -3},  {lbl_805F55C8, 1, -3},  {lbl_805F55D0, 1, -3},
    {lbl_805F55D8, 1, -3},  {lbl_805F55E0, 1, -3},  {lbl_805F55E8, 1, -3},  {lbl_805F55F0, 1, -3},
    {lbl_804CA908, 4, -3},  {lbl_804CA928, 4, -3},  {lbl_804CA948, 4, -3},  {lbl_804CA968, 6, -3},
    {lbl_804CA998, 6, -3},  {lbl_804CA9C8, 6, -3},  {lbl_804CA9F8, 10, -3}, {lbl_804CAA48, 10, -3},
    {lbl_804CAA98, 11, -3}, {lbl_804CAAF0, 4, -3},  {lbl_804CAB10, 4, -3},  {lbl_804CAB30, 2, -3},
    {lbl_805F55F8, 1, -3},
};

const UnkEnemyParaData_8017B8E4 lbl_805F5600 = {lbl_804CAB40, 105};

/* The EnemyWeapon kinds of the placement WeaponType values. */
static const int s_weaponKinds[7] = {0, 30, 1, 2, 3, 12, 18};

/* The model part of the shield (fn_801972D4). */
const Unk801A35ACEntry lbl_805F5610[1] = {
    {2, -1},
};

/* The squared distance within which a soldier at a RADIO_CONTACT or ATTACK waiting point reacts
 * (fn_8019B3A8).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * that stores 90000.0f in the unit's static initializer (0x80198898, USA). Revisit when the
 * original initializer is found. */
static float lbl_805EF6C8 = UnkStartupFloat_800E2570(300.0f * 300.0f).value;

// Read by fn_801A9138 into the two status bytes at 0x1A0 and 0x1A1 (USA 0x805E7E30).
static bool lbl_805E7E30 = true;

/* The stage names that pick the soldier's data file (indexed by fn_801A2064). */
static const char *s_stageNames[9] = {
    "ark00", "ark50", "citii", "densi", "iseki", "jungl", "kichi", "nazca", "ark00",
};

/* The labels of the WeaponType, AppearType and Pos*_WaitType values. */
static const char *s_weaponLabels[7] = {
    "Weapon : NONE",  "Weapon : KNIFE",   "Weapon : GUN",     "Weapon : MACHINEGUN",
    "Weapon : RIFLE", "Weapon : GRENADE", "Weapon : MISSILE",
};
static const char *s_appearTypeLabels[6] = {
    "AppearType : STAND",       "AppearType : LINEAR_MOVE", "AppearType : TRIANGLE_MOVE",
    "AppearType : RANDOM_MOVE", "AppearType : OFFSETPOS",   "AppearType : HINSHI",
};
static const char *s_waitTypeLabels[4] = {
    "WaitType : RADIO_CONTACT",
    "WaitType : ATTACK",
    "WaitType : HIDE",
    "WaitType : KAMAE",
};

extern "C" const char *fn_80196EA8(UnkParamCursor_800CBC20 *cursor);
extern "C" void fn_80196B04();
extern "C" void fn_80196ADC();

} // namespace GunSoldier

GadgetParamInfo lbl_805383A0[] = {
    {4, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, fn_800CBC20, 0},
    {4, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {1, "HaveShield", 0, 0, 1, 0.0f, 0.0f, 0.0f, GunSoldier::fn_80196EA8, 0},
    {1, "WeaponType", 0, 0, 6, 0.0f, 0.0f, 0.0f, GunSoldier::fn_80196EA8, 0},
    {1, "AppearType", 0, 0, 5, 0.0f, 0.0f, 0.0f, GunSoldier::fn_80196EA8, 0},
    {1, "Pos0_WaitType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GunSoldier::fn_80196EA8, 0},
    {4, "Pos0_WaitSec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GunSoldier::fn_80196EA8, 0},
    {4, "Pos0_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GunSoldier::fn_80196EA8, 0},
    {4, "Pos1_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GunSoldier::fn_80196EA8, 0},
    {4, "Pos1_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GunSoldier::fn_80196EA8, 0},
    {1, "Pos1_WaitType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GunSoldier::fn_80196EA8, 0},
    {4, "Pos1_WaitSec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GunSoldier::fn_80196EA8, 0},
    {4, "Pos1_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GunSoldier::fn_80196EA8, 0},
    {4, "Pos2_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GunSoldier::fn_80196EA8, 0},
    {4, "Pos2_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GunSoldier::fn_80196EA8, 0},
    {1, "Pos2_WaitType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GunSoldier::fn_80196EA8, 0},
    {4, "Pos2_WaitSec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GunSoldier::fn_80196EA8, 0},
    {4, "Pos2_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GunSoldier::fn_80196EA8, 0},
    {0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0},
};

GadgetTypeInfo lbl_80538760 = {
    "GUN_SOLDIER",
    GunSoldier::fn_80196B04,
    GunSoldier::fn_80196ADC,
    GunSoldier::GunSoldier::Create,
    0,
    0,
    0x64,
    2,
    0,
    5,
    lbl_805383A0,
};

namespace GunSoldier {

const char *GunSoldier::s_name = "GunSoldier";

static char s_label[0x80];

STemporaryData::~STemporaryData() {}

GunSoldierBase::GunSoldierBase()
    : SoldierCommonBase(0), m_weapon(0), field_0x354(false), field_0x355(false), field_0x356(false),
      field_0x357(false), field_0x358(false) {
    m_enemy = this;
    fn_8019B4BC(&lbl_805F5600);
    field_0x344 = 0;
}

GunSoldierBase::~GunSoldierBase() {
    if (!field_0x348.expired()) {
        field_0x348.lock()->fn_801A7478();
        field_0x348.reset();
    }
    if (m_weapon != 0) {
        delete m_weapon;
        m_weapon = 0;
    }
}

void GunSoldierBase::fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner) {
    fn_8019B360(owner);
    fn_8019B404(*fn_8017C690(this), *fn_8017C684(this));
    m_control->fn_8017C680();
}

STemporaryData::STemporaryData() : field_0x4(0), field_0x8(0) {}

/* Keeps a placement setting within its range. */
template <class T> static inline void ClampSetting(T &value, T min, T max) {
    if (value < min) {
        value = min;
    }
    if (value > max) {
        value = max;
    }
}

/* Reads the placement settings, keeps each within its range and sets up the waiting records.
 * The owner's STemporaryData restores a state the soldier had before (0: not in HINSHI, 1: in
 * HINSHI, 2: defeated); without one a new record is stored, marked 1 in the HINSHI appear type.
 * In HINSHI the soldier drops its shield and weapon; with the OFFSETPOS appear type the offset
 * moves its position. */
void GunSoldierBase::fn_8019B360(UnkGadgetOwner_800C9CD0 *owner) {
    TEnemySetBase::fn_8019B360(owner);
    fn_800C9DBC(owner, &field_0x2E8, sizeof(field_0x2E8));
    ClampSetting(field_0x2E8.field_0x1C, 0, 1);
    ClampSetting(field_0x2E8.field_0x20, 0, 6);
    ClampSetting(field_0x2E8.field_0x24, 0, 5);
    ClampSetting(field_0x2E8.field_0x2C, 0.0f, 65536.0f);
    ClampSetting(field_0x2E8.field_0x30, 0.0f, 65536.0f);
    ClampSetting(field_0x2E8.field_0x28, 0, 3);
    ClampSetting(field_0x2E8.field_0x34, -65536.0f, 65536.0f);
    ClampSetting(field_0x2E8.field_0x38, -65536.0f, 65536.0f);
    ClampSetting(field_0x2E8.field_0x40, 0.0f, 65536.0f);
    ClampSetting(field_0x2E8.field_0x44, 0.0f, 65536.0f);
    ClampSetting(field_0x2E8.field_0x3C, 0, 3);
    ClampSetting(field_0x2E8.field_0x48, -65536.0f, 65536.0f);
    ClampSetting(field_0x2E8.field_0x4C, -65536.0f, 65536.0f);
    ClampSetting(field_0x2E8.field_0x54, 0.0f, 65536.0f);
    ClampSetting(field_0x2E8.field_0x58, 0.0f, 65536.0f);
    ClampSetting(field_0x2E8.field_0x50, 0, 3);
    fn_801989D4(field_0x2E8, *fn_8017C690(this));

    STemporaryData *state = static_cast<STemporaryData *>(owner->m_adapterState);
    if (state != 0) {
        if (state->field_0x4 == 0) {
            if (field_0x274 == 5) {
                field_0x274 = 0;
            }
        } else if (state->field_0x4 == 1) {
            if (field_0x274 != 5) {
                field_0x274 = 5;
            }
        } else if (state->field_0x4 == 2) {
            if (field_0x274 == 5) {
                field_0x274 = 0;
            }
            field_0x356 = true;
        }
    } else {
        state = new STemporaryData;
        if (state != 0) {
            if (field_0x274 == 5) {
                state->field_0x4 = 1;
            }
            fn_800C9930(owner, state);
        }
    }

    if (field_0x274 == 5) {
        field_0x357 = field_0x270 != 0;
        field_0x270 = false;
        field_0x278 = 0;
        field_0x2E8.field_0x20 = 0;
    }
    if (field_0x274 == 4) {
        fn_8017C690(this)->x += field_0x2E8.field_0x34;
        fn_8017C690(this)->y += field_0x2E8.field_0x40;
        fn_8017C690(this)->z += field_0x2E8.field_0x38;
    }
}

/* In the OFFSETPOS appear type (4): outside the boundary the weapon (if any) gets fn_801AA830
 * and the status fn_8017B718(true), fn_8017B710(false); inside, fn_801AA868 and the opposite
 * values. */
void GunSoldierBase::fn_801A7FA0() {
    if (field_0x274 != 4) {
        return;
    }
    if (!m_boundary.fn_801A68C0(*m_control->fn_8017C3C8())) {
        if (m_weapon != 0) {
            m_weapon->fn_801AA830();
        }
        m_status->fn_8017B718(1);
        m_status->fn_8017B710(0);
    } else {
        if (m_weapon != 0) {
            m_weapon->fn_801AA868();
        }
        m_status->fn_8017B718(0);
        m_status->fn_8017B710(1);
    }
}

void GunSoldierBase::fn_801919C0() {
    const Unk801A35ACEntry parts[2] = {
        {4, -1},
        {3, 30},
    };
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    int key = Enemy::field_0x24;
    unsigned int resourceId = resources->GetPackId(key, 7);
    u32 resourceValue = resources->GetMotionId(key, 8);
    EnemyDispCommon::field_0x14 =
        fn_802CDB08(key, Unk801A35ACDescriptor(parts, 2), resourceId, resourceValue);
}

/* While the soldier is in the HINSHI appear type (5) after the common update: clears
 * field_0x7C, sets the two bytes from lbl_805E7E30, updates the targets and passes false to
 * fn_8019B41C. */
void GunSoldierBase::fn_801A9138() {
    EnemyStatusCommon::fn_801A9138();
    if (field_0x274 == 5) {
        EnemyStatusCommon::field_0x7C = 0.0f;
        EnemyStatusCommon::field_0x91 = EnemyStatusCommon::field_0x90 = lbl_805E7E30;
        m_targets->fn_80319964();
        fn_8019B41C(false);
    }
}

void GunSoldierBase::fn_801A86A8(float dt) {
    EnemyStatusCommon::fn_801A86A8(dt);
    fn_80197228();
}

int GunSoldierBase::fn_80191A58() {
    int value = 0x4F;
    if (field_0x2E8.field_0x1C != 0) {
        value = 0x50;
    }
    return value;
}

/* After the common handling: detaches the shield, drops the weapon (as GunRobot does, offset
 * (0, 20, 10) turned by the yaw) and clears the weapon type, then switches to the HINSHI appear
 * type with sound 0x600E unless already in it, and passes false to fn_8019B41C. */
void GunSoldierBase::fn_801A84DC() {
    EnemyStatusCommon::fn_801A84DC();
    if (!field_0x348.expired()) {
        field_0x348.lock()->fn_801A74C4();
        field_0x348.reset();
    }
    if (m_weapon != 0) {
        float yaw = fn_8017C684(this)->y;
        if (m_enemy->m_status->fn_8017B780() == 1) {
            yaw = -yaw;
        }
        Fn8040Vector3 offset = fn_8040D0AC(Fn8040Vector3(0.0f, 20.0f, 10.0f), yaw);
        m_weapon->fn_801AA8A0(offset);
        delete m_weapon;
        m_weapon = 0;
        field_0x278 = 0;
    }
    if (field_0x274 != 5) {
        field_0x274 = 5;
        fn_8019A954(this, 0x600E, true);
    }
    fn_8019B41C(false);
}

/* Sets field_0x356, makes the appear type STAND and passes true to fn_8019B41C. */
void GunSoldierBase::fn_801A84D8() {
    field_0x356 = true;
    field_0x274 = 0;
    fn_8019B41C(true);
}

/* In the HINSHI appear type (5), after the common handling, passes 0x200201 and then (0, 1) to
 * the status object at 0x118. */
void GunSoldierBase::fn_801A8CE8() {
    EnemyStatusCommon::fn_801A8CE8();
    if (field_0x274 == 5) {
        EnemyStatusCommon::field_0x8.fn_801A9578(0x200201);
        EnemyStatusCommon::field_0x8.fn_801A9844(0, 1);
    }
}

/* Not matching (89%): the weapon construction differs in registers and order, as in GunRobot.
 * After the common setup: creates the shield when the soldier has one and it does not exist,
 * and the weapon of the placement's weapon type when there is none yet. */
void GunSoldierBase::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
    if (field_0x348.expired() && field_0x270) {
        field_0x348 = fn_801972D4();
    }
    if (m_weapon == 0 && field_0x278 != 0) {
        m_weapon = new EnemyWeapon(boost::weak_ptr<CharInfo>(fn_8017D014(this)),
                                   s_weaponKinds[field_0x278]);
    }
}

/* After the walker update: inside the boundary, plays the state's voice (field_0x35C) once
 * (3 in HINSHI, 4 after defeat, otherwise 2); outside it, plays voice 0 or 1 once when the
 * target comes within the reaction range at a RADIO_CONTACT or ATTACK waiting point. Then
 * updates the weapon on frame 0x18 of the model and plays sound 0x600D when fn_8017B738 holds
 * and fn_8017B760 does not. */
void GunSoldierBase::fn_8019B3A8(float dt) {
    EnemyWalkerCommon::fn_8019B3A8(dt);
    if (m_boundary.fn_801A68C0(*m_control->fn_8017C3C8())) {
        if (!field_0x354) {
            if (field_0x274 == 5) {
                field_0x35C.fn_802FA9C0(3);
            } else if (field_0x356) {
                field_0x35C.fn_802FA9C0(4);
            } else {
                field_0x35C.fn_802FA9C0(2);
            }
            field_0x354 = true;
        }
    } else {
        if (!field_0x355 && fn_8019B200(this, m_control->fn_8017C3C8()) < lbl_805EF6C8 &&
            field_0x274 != 5) {
            int waitType = field_0x288[field_0x280].field_0x14;
            if (waitType == 0) {
                field_0x355 = true;
                field_0x35C.fn_802FA9C0(0);
            } else if (waitType == 1) {
                field_0x355 = true;
                field_0x35C.fn_802FA9C0(1);
            }
        }
        field_0x354 = false;
    }
    if (m_weapon != 0) {
        m_weapon->fn_801AB650(m_display->fn_8017CC74()->fn_801A46E4(0x18));
        m_weapon->fn_801AA8E4(field_0xEC);
        m_weapon->fn_801AB4F4(dt);
    }
    if (fn_8017B738() && !fn_8017B760()) {
        fn_8019A954(this, 0x600D, true);
    }
}

void GunSoldierBase::fn_8019B408(EnemyMotionEventArg &event) {
    EnemyDispCommon::fn_8019B408(event);
    EnemyWeapon *weapon = m_weapon;
    if (weapon != 0 && event.field_0x0 == 0x5000 &&
        static_cast<const int *>(event.field_0x4)[0] == 2) {
        weapon->field_0x0 = field_0x358;
        weapon->fn_801AB3F0();
        field_0x358 = false;
    }
}

/* Event 0 plays sound 0x6006 in the HINSHI appear type, 1 plays 0x600B and calls fn_8017CA2C,
 * 2 requests vibration 10 and plays 0x600C. Every event counts as handled. */
bool GunSoldierBase::fn_8019B40C(UnkEnemyDispEvent_8019B40C *event) {
    if (EnemyDispCommon::fn_8019B40C(event)) {
        return true;
    }
    switch (event->field_0x0) {
    case 0:
        if (field_0x274 == 5) {
            fn_8019AA40(this, 0x6006, true);
        }
        break;
    case 1:
        fn_8019AA40(this, 0x600B, true);
        fn_8017CA2C();
        break;
    case 2:
        fn_8034DE08(10, fn_8017C690(this), -2);
        fn_8019AA40(this, 0x600C, true);
        break;
    }
    return true;
}

float GunSoldierBase::fn_8019B4E8() const {
    return EnemyParamCommon::fn_8019B4E8();
}

int GunSoldierBase::fn_8017E14C() const {
    return fn_8018019C();
}

/* Like fn_8018019C: 3 up to GUN; for the others 5 with a shield, otherwise 4. */
int GunSoldierBase::fn_8017EE98() {
    int value = 3;
    switch (field_0x278) {
    case 0:
    case 1:
    case 2:
        break;
    case 3:
    case 4:
    case 5:
    case 6:
        if (field_0x270) {
            value = 5;
        } else {
            value = 4;
        }
        break;
    }
    return value;
}

int GunSoldierBase::fn_8019B4C8() {
    return 0xF;
}

/* By weapon type (field_0x278: NONE, KNIFE, GUN, MACHINEGUN, RIFLE, GRENADE, MISSILE): 0 up to
 * GUN; for the others 2 with a shield (field_0x270), otherwise 1. */
int GunSoldierBase::fn_8018019C() const {
    int value = 0;
    switch (field_0x278) {
    case 0:
    case 1:
    case 2:
        break;
    case 3:
    case 4:
    case 5:
    case 6:
        if (field_0x270) {
            value = 2;
        } else {
            value = 1;
        }
        break;
    }
    return value;
}

/* By weapon type; the gun-type weapons have a shield variant (field_0x270) and a variant while
 * field_0x344 is set. -1 for values outside the table. */
int GunSoldierBase::fn_8017FA78() {
    int value = -1;
    switch (field_0x278) {
    case 0:
        if (field_0x344 == 0) {
            value = 0x13;
        } else {
            value = 0x14;
        }
        break;
    case 1:
        value = 0x15;
        break;
    case 2:
        if (field_0x270) {
            value = 0x18;
        } else if (field_0x344 == 0) {
            value = 0x16;
        } else {
            value = 0x17;
        }
        break;
    case 3:
        if (field_0x270) {
            value = 0x1B;
        } else if (field_0x344 == 0) {
            value = 0x19;
        } else {
            value = 0x1A;
        }
        break;
    case 4:
        if (field_0x270) {
            value = 0x1E;
        } else if (field_0x344 == 0) {
            value = 0x1C;
        } else {
            value = 0x1D;
        }
        break;
    case 5:
        value = 0x1F;
        break;
    case 6:
        value = 0x20;
        break;
    }
    return value;
}

int GunSoldierBase::fn_8019B4D0() {
    if (field_0x357) {
        return 7;
    }
    return 8;
}

int GunSoldierBase::fn_80180C58() {
    if (field_0x357) {
        return 0xB;
    }
    return 0xC;
}

int GunSoldierBase::fn_8019B4D8() {
    return 0x21;
}

/* The value for the waiting record at index, chosen by its wait type (field_0x14: RADIO_CONTACT,
 * ATTACK, HIDE, KAMAE in the placement labels): 6, the parameter object's fn_8017FA78, 0x22 or
 * this object's fn_8017E14C; 0 for other values. */
int GunSoldierBase::fn_8018D6E4(int index) {
    int value = 0;
    switch (field_0x288[index].field_0x14) {
    case 0:
        value = 6;
        break;
    case 1:
        value = m_parameter->fn_8017FA78();
        break;
    case 2:
        value = 0x22;
        break;
    case 3:
        value = fn_8017E14C();
        break;
    }
    return value;
}

/* Maps the appear type (field_0x274: STAND, LINEAR_MOVE, TRIANGLE_MOVE, RANDOM_MOVE, OFFSETPOS,
 * HINSHI) to the waiting route kind: 1, 2 and 3 for the three moves, 0 otherwise. */
int GunSoldierBase::fn_8018D694() {
    int kind = 0;
    switch (field_0x274) {
    case 0:
    case 4:
    case 5:
        break;
    case 1:
        kind = 1;
        break;
    case 2:
        kind = 2;
        break;
    case 3:
        kind = 3;
        break;
    }
    return kind;
}

/* Outside the HINSHI appear type: clears field_0x356 and, while the shield exists, lets it take
 * the attack as EggPawn's does (an attack from the front with flag 0x40 is blocked; one without
 * flag 0x4 damages the shield, which breaks or holds). Then records in field_0x357 whether
 * fn_8017B780 returns 0. */
void GunSoldierBase::fn_801A8020(AttackCallbackParam *param) {
    if (field_0x274 == 5) {
        return;
    }
    field_0x356 = false;
    boost::shared_ptr<CharaColliAttack> attack(param->field_0x0);
    if (!field_0x348.expired() && attack) {
        if (attack->field_0x40 & 0x40) {
            if (fn_8000A980(fn_8019B184(m_enemy, &param->field_0x34)) < 0.5f * lbl_805FAD38) {
                param->field_0x54 = 5;
                fn_8017B83C()->Set(5);
                fn_8019AA40(this, 0x6074, true);
                return;
            }
        }
        if (!(attack->field_0x40 & 0x4)) {
            field_0x348.lock()->fn_801A7508(param);
            param->field_0x54 = 1;
            if (field_0x348.lock()->fn_801A74E8()) {
                fn_8019AA40(this, 0x6075, true);
                EnemyStatusCommon::field_0x75 = 1;
                field_0x348.reset();
                field_0x270 = false;
            } else {
                fn_8019AA40(this, 0x6074, true);
                fn_8017B83C()->Set(5);
            }
        }
    }
    EnemyStatusCommon::fn_801A8020(param);
    if (m_status->fn_8017B780() == 0) {
        field_0x357 = true;
    } else {
        field_0x357 = false;
    }
}

boost::weak_ptr<EnemyShield> GunSoldierBase::fn_801972D4() {
    boost::weak_ptr<EnemyShield> shield =
        fn_801A752C(this, Unk801A35ACDescriptor(lbl_805F5610, 1), 0x1C);
    return shield;
}

void GunSoldierBase::fn_801972A8() {
    EnemyStatusCommon::field_0x8.fn_801A9578(0x200201);
}

void GunSoldierBase::fn_80197280() {
    EnemyStatusCommon::field_0x8.fn_801A9578(g_unk_805F56D0[0]);
}

/* Not matching: the original tests the adapter state twice (two returns after one compare). */
void GunSoldier::fn_80197228() {
    UnkGadgetOwner_800C9CD0 *owner = TEnemySetTask::field_0x2C;
    if (owner == 0 || owner->m_adapterState == 0) {
        return;
    }
    STemporaryData *state = static_cast<STemporaryData *>(owner->m_adapterState);
    if (field_0x274 == 5) {
        state->field_0x4 = 1;
    } else if (field_0x356) {
        state->field_0x4 = 2;
    } else {
        state->field_0x4 = 0;
    }
}

void GunSoldier::fn_801971FC() {
    if (TEnemySetTask::field_0x2C != 0) {
        fn_800C985C(TEnemySetTask::field_0x2C);
    }
}

/* Label callback of the placement entries from HaveShield on. HaveShield becomes the HINSHI
 * motion direction and WeaponType is hidden in the HINSHI appear type; AppearType is recorded;
 * the waiting-point entries are named for the route the appear type uses (Stnd_, Pos0_ to Pos2_,
 * Rand_) and get an empty label when it does not use them. */
extern "C" const char *fn_80196EA8(UnkParamCursor_800CBC20 *cursor) {
    static int s_appearType = 0;
    switch (cursor->m_index) {
    case 7:
        if (s_appearType != 5) {
            return cursor->m_params[cursor->m_index].name;
        }
        sprintf(s_label, "MotDir : %s", cursor->m_value == 0 ? "Upper" : "Lower");
        return s_label;
    case 8:
        if (s_appearType != 5) {
            return s_weaponLabels[cursor->m_value];
        }
        break;
    case 9:
        s_appearType = cursor->m_value;
        return s_appearTypeLabels[cursor->m_value];
    case 10:
        if (s_appearType == 3) {
            sprintf(s_label, "Rand_%s", s_waitTypeLabels[cursor->m_value]);
        } else if (s_appearType == 1 || s_appearType == 2) {
            sprintf(s_label, "Pos0_%s", s_waitTypeLabels[cursor->m_value]);
        } else {
            sprintf(s_label, "Stnd_%s", s_waitTypeLabels[cursor->m_value]);
        }
        return s_label;
    case 11:
        if (s_appearType == 1 || s_appearType == 2 || s_appearType == 3) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 12:
        if (s_appearType == 3) {
            return "Rand_MoveSpeedRatio";
        }
        if (s_appearType == 1 || s_appearType == 2) {
            return "Pos0_MoveSpeedRatio";
        }
        break;
    case 13:
    case 14:
        if (s_appearType == 1 || s_appearType == 2 || s_appearType == 4) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 15:
        if (s_appearType == 1 || s_appearType == 2) {
            sprintf(s_label, "Pos1_%s", s_waitTypeLabels[cursor->m_value]);
            return s_label;
        }
        break;
    case 16:
        if (s_appearType == 3) {
            return "RandomMoveRange";
        }
        if (s_appearType == 4) {
            return "Pos1_Y";
        }
        if (s_appearType == 1 || s_appearType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 17:
        if (s_appearType == 1 || s_appearType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 18:
    case 19:
    case 21:
        if (s_appearType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 22:
        if (s_appearType == 2) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 20:
        if (s_appearType == 2) {
            sprintf(s_label, "Pos2_%s", s_waitTypeLabels[cursor->m_value]);
            return s_label;
        }
        break;
    }
    return "";
}

GunSoldier::GunSoldier(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : EnemyTemplate<GunSoldierBase, GunSoldierAI>(parent, owner) {
    m_enemy = this;
    m_name = s_name;
    fn_801971FC();
}

GunSoldier::~GunSoldier() {
    fn_80197228();
}

extern "C" void fn_80196B04() {
    char path[0x20];
    sprintf(path, "enemy/GunSoldierData_%s.one", s_stageNames[fn_801A2064()]);
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    resources->Register(7, new ResourceOneFile(path, false));
}

extern "C" void fn_80196ADC() {
    UnkResourceManager_800122D4::Instance()->Remove(7);
}

void GunSoldier::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new GunSoldier(fn_801EB304(fn_8001C4F8(), 14), owner);
}

} // namespace GunSoldier
