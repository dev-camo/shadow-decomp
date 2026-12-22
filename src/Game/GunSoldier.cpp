/* GunSoldier::GunSoldierBase, the GUN_SOLDIER enemy, and its task GunSoldier::GunSoldier (class
 * names from RTTI); original filename unknown. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). TNumEdit.h comes first: the unit's .rodata starts
 * with its type names, followed by CharaColliBaseCharInfo.h's (USA 0x804CA768). Matching
 * workaround: as in GunRobot.cpp and EggPawn.cpp, nothing else here uses the two headers; their
 * stand-in inline functions emit that data. Revisit with EggPawn's. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GunSoldier.h"
#include "Game/EnemyTarget.h"
#include "Game/EnemyCtrlFunc.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkEnemyParaData_8017B8E4.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include <cstdio>
#include "Game/UnkGadgetOwner_800C9CD0.h"
#include "Game/CharaColliAttack.h"
#include "Game/SharedConstants.h"
#include "Game/fn_801A1FA0.h"
#include "Game/UnkManager_80009548.h"
#include "Game/fn_80169BB0.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkResource_80012700.h"
#include "Game/EnemyRender.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

namespace GunSoldier {

/* A flag (true) that only fn_801A9138 reads, copying it into both bytes of the status flag pair
 * at 0x90; nothing in the DOL writes it. */
static bool lbl_805E7E30 = true;

/* The square of a value (helper name inferred). Matching workaround: the original computes the
 * range below in the unit's static initializer (USA 0x80198898 stores 90000.0f into the .sbss
 * word), which shows the value is not a constant expression but not which helper or call the
 * source used. Written as 300.0f * 300.0f, the value becomes initialized .sdata with no static
 * initializer; through this inline function it stays in .sbss and is set at start-up, as in the
 * original. Revisit if the original helper is found. */
inline float Square(float value) {
    return value * value;
}

/* The squared distance within which a waiting soldier reacts: it is compared with fn_8019B200,
 * the squared distance from the enemy to its control component's position. */
static float s_reactRangeSquared = Square(300.0f);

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

/* The label that fn_80196EA8 builds. */
static char s_label[0x80];

/* The parameter groups that the constructor registers (fn_8019B4BC). */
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
const UnkEnemyParaGroup_800C961C lbl_804CAB40[35] = {
    {lbl_805F55A0, 1, -3},  {lbl_805F55A8, 1, -3},  {lbl_805F55B0, 1, -3},  {lbl_804CA828, 2, -3},
    {lbl_804CA838, 2, -3},  {lbl_804CA848, 2, -3},  {lbl_804CA858, 2, -3},  {lbl_804CA868, 4, -3},
    {lbl_804CA888, 4, -3},  {lbl_804CA8A8, 2, -3},  {lbl_804CA8B8, 2, -3},  {lbl_804CA8C8, 3, -3},
    {lbl_804CA8E0, 3, -3},  {lbl_805F55B8, 1, -3},  {lbl_805F55C0, 1, -3},  {lbl_804CA8F8, 2, -3},
    {lbl_805F55C8, 1, -3},  {lbl_805F55D0, 1, -3},  {lbl_805F55D8, 1, -3},  {lbl_805F55E0, 1, -3},
    {lbl_805F55E8, 1, -3},  {lbl_805F55F0, 1, -3},  {lbl_804CA908, 4, -3},  {lbl_804CA928, 4, -3},
    {lbl_804CA948, 4, -3},  {lbl_804CA968, 6, -3},  {lbl_804CA998, 6, -3},  {lbl_804CA9C8, 6, -3},
    {lbl_804CA9F8, 10, -3}, {lbl_804CAA48, 10, -3}, {lbl_804CAA98, 11, -3}, {lbl_804CAAF0, 4, -3},
    {lbl_804CAB10, 4, -3},  {lbl_804CAB30, 2, -3},  {lbl_805F55F8, 1, -3},
};
const UnkEnemyParaData_8017B8E4 lbl_805F5600 = {lbl_804CAB40, 35};

/* Stage name for each stage index (fn_801A2064), used in the data file name. */
static const char *s_stageNames[9] = {
    "ark00", "ark50", "citii", "densi", "iseki", "jungl", "kichi", "nazca", "ark00",
};

const char *GunSoldier::s_name = "GunSoldier";

STemporaryData::~STemporaryData() {}

GunSoldierBase::GunSoldierBase()
    : SoldierCommonBase(ENEMY_GUN_SOLDIER), m_weapon(0), field_0x354(false), field_0x355(false),
      field_0x356(false), field_0x357(false), field_0x358(false) {
    m_enemy = this;
    fn_8019B4BC(&lbl_805F5600);
    field_0x344 = 0;
}

/* Stops the shield and deletes the weapon. */
GunSoldierBase::~GunSoldierBase() {
    if (!m_shield.expired()) {
        m_shield.lock()->fn_801A7478();
        m_shield.reset();
    }
    if (m_weapon != 0) {
        delete m_weapon;
        m_weapon = 0;
    }
}

/* Rereads the placement, then puts the display at the position and rotation and resets the
 * control. */
void GunSoldierBase::fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner) {
    fn_8019B360(owner);
    fn_8019B404(*fn_8017C690(this), *fn_8017C684(this));
    m_control->fn_8017C680();
}

STemporaryData::STemporaryData() : field_0x4(0), field_0x8(0) {}

/* Limits value to [minimum, maximum] (helper name inferred). */
template <class T> inline void Clamp(T &value, T minimum, T maximum) {
    if (value < minimum) {
        value = minimum;
    }
    if (value > maximum) {
        value = maximum;
    }
}

/* The EnemyWeapon kind for each weapon type (0 has no weapon). */
static const int s_weaponKinds[7] = {0, 30, 1, 2, 3, 12, 18};

/* The model part of the shield. */
static const Unk801A35ACEntry s_shieldParts[1] = {{2, -1}};

/* Reads the placement parameters, limits those from HaveShield on to their table ranges (the
 * first seven table entries are not limited), sets up the records, then
 * restores the state saved with the owner: 0 leaves a defeated soldier waiting, 1 keeps it
 * defeated and 2 marks it thanked; without saved state it creates one (defeated soldiers save 1).
 * A defeated soldier loses its shield and weapon; appear type 4 adds the offset to the position. */
void GunSoldierBase::fn_8019B360(UnkGadgetOwner_800C9CD0 *owner) {
    TEnemySetBase::fn_8019B360(owner);
    fn_800C9DBC(owner, &m_parameters, sizeof(m_parameters));
    Clamp(m_parameters.field_0x1C, 0, 1);
    Clamp(m_parameters.field_0x20, 0, 6);
    Clamp(m_parameters.field_0x24, 0, 5);
    Clamp(m_parameters.field_0x2C, 0.0f, 65536.0f);
    Clamp(m_parameters.field_0x30, 0.0f, 65536.0f);
    Clamp(m_parameters.field_0x28, 0, 3);
    Clamp(m_parameters.field_0x34, -65536.0f, 65536.0f);
    Clamp(m_parameters.field_0x38, -65536.0f, 65536.0f);
    Clamp(m_parameters.field_0x40, 0.0f, 65536.0f);
    Clamp(m_parameters.field_0x44, 0.0f, 65536.0f);
    Clamp(m_parameters.field_0x3C, 0, 3);
    Clamp(m_parameters.field_0x48, -65536.0f, 65536.0f);
    Clamp(m_parameters.field_0x4C, -65536.0f, 65536.0f);
    Clamp(m_parameters.field_0x54, 0.0f, 65536.0f);
    Clamp(m_parameters.field_0x58, 0.0f, 65536.0f);
    Clamp(m_parameters.field_0x50, 0, 3);
    fn_801989D4(m_parameters, field_0x48);

    if (owner->m_adapterState != 0) {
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
        }
    } else {
        STemporaryData *state = new STemporaryData();
        if (state != 0) {
            if (field_0x274 == 5) {
                state->field_0x4 = 1;
            }
            fn_800C9930(owner, state);
        }
    }
    if (field_0x274 == 5) {
        field_0x357 = field_0x270 != false;
        field_0x270 = false;
        field_0x278 = 0;
        m_parameters.field_0x20 = 0;
    }
    if (field_0x274 == 4) {
        fn_8017C690(this)->x += m_parameters.field_0x34;
        fn_8017C690(this)->y += m_parameters.field_0x40;
        fn_8017C690(this)->z += m_parameters.field_0x38;
    }
}

/* Outside the boundary in appear type OFFSETPOS (4) the weapon is put away and the enemy turns
 * inactive; otherwise the weapon is readied and the enemy turns active (as in BkGiant). */
void GunSoldierBase::fn_801A7FA0() {
    if (field_0x274 == 4 && !m_boundary.fn_801A68C0(*m_control->fn_8017C3C8())) {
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

/* Builds the display model from parts 4 and 3 (3 under frame 30) of this enemy's pack. */
void GunSoldierBase::fn_801919C0() {
    Unk801A35ACEntry parts[2] = {{4, -1}, {3, 30}};
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    int key = m_resourceKey;
    unsigned int resourceId = resources->GetPackId(key, 7);
    u32 resourceValue = resources->GetMotionId(key, 8);
    EnemyDispCommon::field_0x14 =
        fn_802CDB08(key, Unk801A35ACDescriptor(parts, 2), resourceId, resourceValue);
}

void GunSoldierBase::fn_801A9138() {
    EnemyStatusCommon::fn_801A9138();
    if (field_0x274 == 5) {
        EnemyStatusCommon::field_0x7C = 0.0f;
        EnemyStatusCommon::field_0x90.m_current = EnemyStatusCommon::field_0x90.m_previous =
            lbl_805E7E30;
        /* USA (GUPE8P) refreshes the targets here, without a null test; Japan (GUPJ8P) and PAL
         * (GUPP8P) do it in fn_801A8CE8 instead. */
#if defined(VERSION_GUPE8P)
        m_targets->fn_80319964();
#endif
        fn_8019B41C(false);
    }
}

void GunSoldierBase::fn_801A86A8(float dt) {
    EnemyStatusCommon::fn_801A86A8(dt);
    fn_80197228();
}

int GunSoldierBase::fn_80191A58() {
    int result = 0x4F;
    if (m_parameters.field_0x1C != 0) {
        result = 0x50;
    }
    return result;
}

/* Defeat: stops the shield, drops the weapon (pushed forward and up, turned with the enemy and
 * mirrored when the status says so), clears the weapon type, then enters AI state 5 with
 * sound 0x600E unless already there. */
void GunSoldierBase::fn_801A84DC() {
    EnemyStatusCommon::fn_801A84DC();
    if (!m_shield.expired()) {
        m_shield.lock()->fn_801A74C4();
        m_shield.reset();
    }
    if (m_weapon != 0) {
        float angle = fn_8017C684(this)->y;
        if (m_enemy->m_status->fn_8017B780() == 1) {
            angle = -angle;
        }
        Fn8040Vector3 push = fn_8040D0AC(Fn8040Vector3(0.0f, 20.0f, 10.0f), angle);
        m_weapon->fn_801AA8A0(push);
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

void GunSoldierBase::fn_801A84D8() {
    field_0x356 = true;
    field_0x274 = 0;
    fn_8019B41C(true);
}

/* Ends the status update; when the AI state is 5 also stops the effect flagged in field_0x8
 * (0x200201) and passes false and true to its fn_801A9844 (behaviour from the bodies). */
void GunSoldierBase::fn_801A8CE8() {
    EnemyStatusCommon::fn_801A8CE8();
    if (field_0x274 == 5) {
        /* Japan (GUPJ8P) and PAL (GUPP8P) refresh the targets here, when there are any; USA
         * (GUPE8P) does it in fn_801A9138 instead. */
#if !defined(VERSION_GUPE8P)
        if (m_targets) {
            m_targets->fn_80319964();
        }
#endif
        EnemyStatusCommon::field_0x8.fn_801A9578(0x200201);
        EnemyStatusCommon::field_0x8.fn_801A9844(false, true);
    }
}

/* Rebuilds the display, then the shield (while the parameters give one) and the weapon (for a
 * non-zero weapon type) when they are missing. */
void GunSoldierBase::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
    if (m_shield.expired() && field_0x270) {
        m_shield = fn_801972D4();
    }
    if (m_weapon == 0 && field_0x278 != 0) {
        m_weapon = new EnemyWeapon(boost::weak_ptr<CharInfo>(fn_8017D014(this)),
                                   s_weaponKinds[field_0x278]);
    }
}

/* Updates the walker, plays the voice for the state when the enemy is inside its boundary (once
 * per entry), otherwise the voice for the current record's type once within range, then moves the
 * weapon with the hand matrix and plays sound 0x600D when the status asks for it. */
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
        if (!field_0x355 && fn_8019B200(this, m_control->fn_8017C3C8()) < s_reactRangeSquared &&
            field_0x274 != 5) {
            int type = field_0x288[field_0x280].field_0x14;
            if (type == 0) {
                field_0x355 = true;
                field_0x35C.fn_802FA9C0(0);
            } else if (type == 1) {
                field_0x355 = true;
                field_0x35C.fn_802FA9C0(1);
            }
        }
        field_0x354 = false;
    }
    if (m_weapon != 0) {
        Fn8040Matrix34 *matrix = m_display->fn_8017CC74()->fn_801A46E4(0x18);
        m_weapon->fn_801AB650(matrix);
        m_weapon->fn_801AA8E4(field_0xEC);
        m_weapon->fn_801AB4F4(dt);
    }
    if (fn_8017B738() && !fn_8017B760()) {
        fn_8019A954(this, 0x600D, true);
    }
}

/* Fires the weapon on motion event 0x5000 with argument 2, passing the attack flag
 * (field_0x358) and clearing it. */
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

/* Motion events: event 0 plays sound 0x6006 when defeated, 1 sound 0x600B and fn_8017CA2C, 2 a
 * vibration (10) at the enemy and sound 0x600C; every event counts as handled. */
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

/* The remaining EnemyParaFunc overrides (behaviour from their bodies; names are the slots'
 * placeholders). field_0x278 is the weapon type (0 none, 1-6 index s_weaponKinds; see
 * SoldierCommonBase::fn_801989D4), field_0x270 the HaveShield flag (placement with an offset is
 * AppearType 4, field_0x274 == 4) and field_0x344 the attack choice the AI records. */
float GunSoldierBase::fn_8019B4E8() const {
    return EnemyParamCommon::fn_8019B4E8();
}

int GunSoldierBase::fn_8017E14C() const {
    return fn_8018019C();
}

int GunSoldierBase::fn_8017EE98() {
    int result = 3;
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
            result = 5;
        } else {
            result = 4;
        }
        break;
    }
    return result;
}

int GunSoldierBase::fn_8019B4C8() {
    return 15;
}

int GunSoldierBase::fn_8018019C() const {
    int result = 0;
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
            result = 2;
        } else {
            result = 1;
        }
        break;
    }
    return result;
}

int GunSoldierBase::fn_8017FA78() {
    int result = -1;
    switch (field_0x278) {
    case 0:
        if (field_0x344 == 0) {
            result = 19;
        } else {
            result = 20;
        }
        break;
    case 1:
        result = 21;
        break;
    case 2:
        if (field_0x270) {
            result = 24;
        } else if (field_0x344 == 0) {
            result = 22;
        } else {
            result = 23;
        }
        break;
    case 3:
        if (field_0x270) {
            result = 27;
        } else if (field_0x344 == 0) {
            result = 25;
        } else {
            result = 26;
        }
        break;
    case 4:
        if (field_0x270) {
            result = 30;
        } else if (field_0x344 == 0) {
            result = 28;
        } else {
            result = 29;
        }
        break;
    case 5:
        result = 31;
        break;
    case 6:
        result = 32;
        break;
    }
    return result;
}

int GunSoldierBase::fn_8019B4D0() const {
    return field_0x357 ? 7 : 8;
}

int GunSoldierBase::fn_80180C58() const {
    return field_0x357 ? 11 : 12;
}

int GunSoldierBase::fn_8019B4D8() {
    return 33;
}

/* The value for record field_0x288[index] by its field_0x14 (behaviour from the body). */
int GunSoldierBase::fn_8018D6E4(int index) {
    int result = 0;
    switch (field_0x288[index].field_0x14) {
    case 0:
        result = 6;
        break;
    case 1:
        result = m_parameter->fn_8017FA78();
        break;
    case 2:
        result = 34;
        break;
    case 3:
        result = fn_8017E14C();
        break;
    }
    return result;
}

/* AI states 1 to 3 give 1 to 3; states 0, 4 and 5 (defeated) give 0. */
int GunSoldierBase::fn_8018D694() {
    int result = 0;
    switch (field_0x274) {
    case 0:
        break;
    case 1:
        result = 1;
        break;
    case 2:
        result = 2;
        break;
    case 3:
        result = 3;
        break;
    case 4:
    case 5:
        break;
    }
    return result;
}

/* Hit handling while the shield is held, skipped while defeated: an attack with flag 0x40 from
 * within a quarter turn of the enemy's facing is blocked (result 5) before the shield takes any
 * damage; other attacks without flag 0x4 damage the shield, which detaches when its hit points
 * reach zero (fn_801A74E8 then reports it detached). Then records whether the enemy faces away
 * (field_0x357). */
void GunSoldierBase::fn_801A8020(AttackCallbackParam *param) {
    if (field_0x274 == 5) {
        return;
    }
    field_0x356 = false;
    boost::shared_ptr<CharaColliAttack> attack(param->field_0x0);
    if (!m_shield.expired() && attack) {
        if (attack->field_0x40 & 0x40) {
            if (fn_8000A980(fn_8019B184(m_enemy, &param->field_0x34)) < 0.5f * lbl_805FAD38) {
                param->field_0x54 = 5;
                fn_8017B83C()->Set(5);
                fn_8019AA40(this, 0x6074, true);
                return;
            }
        }
        if (!(attack->field_0x40 & 0x4)) {
            m_shield.lock()->fn_801A7508(param);
            param->field_0x54 = 1;
            if (m_shield.lock()->fn_801A74E8()) {
                fn_8019AA40(this, 0x6075, true);
                field_0x75 = 1;
                m_shield.reset();
                field_0x270 = false;
            } else {
                fn_8019AA40(this, 0x6074, true);
                fn_8017B83C()->Set(5);
            }
        }
        EnemyStatusCommon::fn_801A8020(param);
    } else {
        EnemyStatusCommon::fn_801A8020(param);
    }
    if (m_status->fn_8017B780() == 0) {
        field_0x357 = true;
    } else {
        field_0x357 = false;
    }
}

/* Creates the shield from s_shieldParts with the id 0x1C and returns a weak pointer to it. */
boost::weak_ptr<EnemyShield> GunSoldierBase::fn_801972D4() {
    boost::weak_ptr<EnemyShield> shield =
        fn_801A752C(this, Unk801A35ACDescriptor(s_shieldParts, 1), 0x1C);
    return shield;
}

void GunSoldierBase::fn_801972A8() {
    EnemyStatusCommon::field_0x8.fn_801A9578(0x200201);
}

void GunSoldierBase::fn_80197280() {
    EnemyStatusCommon::field_0x8.fn_801A9578(g_unk_805F56D0[0]);
}

/* Saves the AI state with the owner for the next placement read (see fn_8019B360). */
void GunSoldier::fn_80197228() {
    UnkGadgetOwner_800C9CD0 *owner = TEnemySetTask::field_0x2C;
    if (owner == 0) {
        return;
    }
    if (owner->m_adapterState == 0) {
        return;
    }
    STemporaryData *state = static_cast<STemporaryData *>(owner->m_adapterState);
    if (state == 0) {
        return;
    }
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

/* Label callback of the HaveShield to Pos2_MoveSpeedRatio entries. AppearType's own label records
 * its value; the other entries are named for that appear type: HINSHI (5) turns HaveShield into
 * the motion direction and hides the weapon, RANDOM_MOVE renames the position 0 entries and
 * position 1's wait time (Rand_..., RandomMoveRange), OFFSETPOS shows the offset as position 1's
 * X, Z and Y, LINEAR_MOVE and TRIANGLE_MOVE keep the names of the entries they use (position 2's
 * only for TRIANGLE_MOVE), STAND names position 0's wait type Stnd_..., and the entries an appear
 * type does not use get an empty label. */
extern "C" const char *fn_80196EA8(UnkParamCursor_800CBC20 *cursor) {
    static int s_appearType = 0;
    switch (cursor->m_index) {
    case 7:
        if (s_appearType != 5) {
            return cursor->m_params[cursor->m_index].name;
        }
        sprintf(s_label, "MotDir : %s", cursor->m_value != 0 ? "Lower" : "Upper");
        return s_label;
    case 8:
        if (s_appearType == 5) {
            break;
        }
        return s_weaponLabels[cursor->m_value];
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

/* The data file for the current stage (fn_801A2064 indexes the stage names). */
extern "C" void fn_80196B04() {
    char path[0x20];
    sprintf(path, "enemy/GunSoldierData_%s.one", s_stageNames[fn_801A2064()]);
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    resources->Register(RESOURCE_GUN_SOLDIER, new ResourceOneFile(path, false));
}

extern "C" void fn_80196ADC() {
    UnkResourceManager_800122D4::Instance()->Remove(RESOURCE_GUN_SOLDIER);
}

void GunSoldier::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new GunSoldier(UnkTaskManager_8001C4F8::Instance()->GetLayer(14), owner);
}

GadgetParamInfo lbl_805383A0[] = {
    {4, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, fn_800CBC20, 0},
    {4, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {1, "HaveShield", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_80196EA8, 0},
    {1, "WeaponType", 0, 0, 6, 0.0f, 0.0f, 0.0f, fn_80196EA8, 0},
    {1, "AppearType", 0, 0, 5, 0.0f, 0.0f, 0.0f, fn_80196EA8, 0},
    {1, "Pos0_WaitType", 0, 0, 3, 0.0f, 0.0f, 0.0f, fn_80196EA8, 0},
    {4, "Pos0_WaitSec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_80196EA8, 0},
    {4, "Pos0_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_80196EA8, 0},
    {4, "Pos1_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_80196EA8, 0},
    {4, "Pos1_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_80196EA8, 0},
    {1, "Pos1_WaitType", 0, 0, 3, 0.0f, 0.0f, 0.0f, fn_80196EA8, 0},
    {4, "Pos1_WaitSec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_80196EA8, 0},
    {4, "Pos1_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_80196EA8, 0},
    {4, "Pos2_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_80196EA8, 0},
    {4, "Pos2_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, fn_80196EA8, 0},
    {1, "Pos2_WaitType", 0, 0, 3, 0.0f, 0.0f, 0.0f, fn_80196EA8, 0},
    {4, "Pos2_WaitSec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_80196EA8, 0},
    {4, "Pos2_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, fn_80196EA8, 0},
    {0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0},
};

GadgetTypeInfo lbl_80538760 = {
    "GUN_SOLDIER", fn_80196B04, fn_80196ADC, GunSoldier::Create, 0, 0, 0x64, 2, 0, 5, lbl_805383A0,
};

} // namespace GunSoldier
