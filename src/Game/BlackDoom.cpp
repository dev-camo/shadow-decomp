/* BlackDoom (class name from RTTI; the gadget's descriptor is "BLACK_DOOM"): the boss task of the
 * Black Doom battles. Its Init sets up the variables and hands the control units to them; the
 * stage decides the arena's stage objects and the damage threshold of the first-damage check. The
 * descriptor's first hook registers the boss resource file "enemy/boss/BlackDoomOne.one" under key
 * 0x16 and fetches the launcher, the second releases both (behaviour inferred). The linker keeps
 * this file's copies of the inline constructor and destructor of the variables and of the inline
 * constructors of two of the units Init creates. File name inferred from the class. Method names
 * marked "(name inferred)" are not original. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/BlackDoom.h"
#include "Game/BlackDoomCtrlUnit.h"
#include "Game/BlackDoomModeCtrlUnit.h"
#include "Game/BlackDoomVarParam.h"
#include "Game/BossCtrl.h"
#include "Game/BossCtrlUnit.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/PJSLauncher.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSphere_80035CEC.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"

static UnkSphere_80035CEC s_sphere(Fn8040Vector3(0.0f, 0.0f, 0.0f), 10.0f);
static Fn8040Vector3 s_vector(0.0f, 0.0f, 0.0f);

/* The boss parameter tables that Init hands to the variables (placeholder types, see
 * BossVarParam.h). */
static const UnkBossParamRecordData s_recordData[] = {
    {0, &s_sphere, 0x80, 30},
    {0, 0, 0, 0},
};

static UnkBossParamRecord s_records[] = {
    {s_recordData, -1, 4, 1.0f, 1, 1, 0, 1, 1},
    {0, -1, 0, 1.0f, 6, 0, 0, 6, 0},
};

static UnkBossParamRecord2 s_record2[] = {
    {0x2C00, 30, &s_vector},
    {0, 0, 0},
};

static UnkBossParamTable s_paramTable = {3, 4, 5, 1, 2, s_records, s_record2, 0};

static GadgetParamInfo s_paramInfo[] = {
    {0},
};

extern "C" void fn_802838D4(void) {
    UnkResourceManager_800122D4::Instance()->Register(
        0x16, new ResourceOneFile("enemy/boss/BlackDoomOne.one", false));
    lbl_805F0240 = fn_801D2CA4(3);
}

extern "C" void fn_802838A4(void) {
    UnkResourceManager_800122D4::Instance()->Remove(0x16);
    lbl_805F0240.reset();
}

BlackDoom::BlackDoom(Task *parent, UnkGadgetOwner_800C9CD0 *owner, bool flag)
    : BossRootTask(parent, owner, flag, &m_varParam) {}

void BlackDoom::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new BlackDoom(fn_801EB304(fn_8001C4F8(), 14), owner, false);
}

extern "C" void fn_80283514(void) {}

void BlackDoom::Init() {
    ReadOwner();
    m_varParam.field_0x4 = &s_paramTable;
    new BossCtrl(this, &m_varParam);

    /* Two statements: the original stores field_0x8 and loads it back for field_0x24, which a
     * chained assignment does not do. */
    m_varParam.field_0x8 = 100.0f;
    m_varParam.field_0x24 = m_varParam.field_0x8;
    m_varParam.field_0x6C = lbl_805F0240;
    m_varParam.field_0xF0 = m_varParam.m_charInfo->m_position;

    m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_AttackCallback(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_GetStatus(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackDoomModeCtrlUnit(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_Move(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_DispGauge(&m_varParam));
    m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckEvent(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_FixLookCharCamera(&m_varParam));
    for (int i = 0; i < kBlackDoomAlterEgoLimit; i++) {
        m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_AlterEgo(&m_varParam));
    }

    Fn8040Vector3 positions[4] = {
        Fn8040Vector3(176.7f, 0.0f, 176.7f),
        Fn8040Vector3(-176.7f, 0.0f, 176.7f),
        Fn8040Vector3(-176.7f, 0.0f, -176.7f),
        Fn8040Vector3(176.7f, 0.0f, -176.7f),
    };
    /* The stage number selects the arena: its first-damage threshold and its stage objects. */
    switch (lbl_8057D6A0.field_0xA8.field_0x0) {
    case 610:
        m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckFirstDamage(&m_varParam, 252, 0));
        for (int i = 0; i < 4; i++) {
            m_varParam.AddCtrlUnit(new BossCtrlUnit_StageObject(
                &m_varParam, &positions[i], &lbl_805E07A0, 70.0f, 8, -1, "S0610_ZN036.ADB"));
        }
        break;
    case 616:
        m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckFirstDamage(&m_varParam, 370, 0));
        for (int i = 0; i < 4; i++) {
            m_varParam.AddCtrlUnit(new BossCtrlUnit_StageObject(&m_varParam, &positions[i],
                                                                &lbl_805E07A0, 70.0f, 9, 10, 0));
        }
        break;
    case 617:
        m_varParam.AddCtrlUnit(new BossCtrlUnit_CheckFirstDamage(&m_varParam, 384, 0));
        for (int i = 0; i < 4; i++) {
            m_varParam.AddCtrlUnit(new BossCtrlUnit_StageObject(
                &m_varParam, &positions[i], &lbl_805E07A0, 70.0f, 11, -1, "S0617_ZN061.ADB"));
        }
        break;
    }

    m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_CheckMotionAttribute(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_DispEye(&m_varParam));
    m_varParam.AddCtrlUnit(new BlackDoomCtrlUnit_DispAura(&m_varParam));

    if (field_0x31) {
        m_varParam.field_0x14 = 2;
    } else {
        m_varParam.field_0x14 = 9;
    }
}

BlackDoom::~BlackDoom() {}

/* Defined after Init: Init loads the count from memory (0x80283040), which it does only when the
 * definition comes after it. Not matching: the original places this object after the RTTI name
 * "Task" in .sdata2 (0x805F81E8, the name at 0x805F81E0), while this definition is emitted before
 * the compiler-generated name, swapping the first two objects of .sdata2 (12 bytes). Revisit when
 * the original declaration is known. */
const int kBlackDoomAlterEgoLimit = 10;

GadgetTypeInfo lbl_8054E2F8 = {
    "BLACK_DOOM", fn_802838D4, fn_802838A4, BlackDoom::Create, fn_80283514, 0, 0xB8, 2, 0,
    10,           s_paramInfo,
};
