/* Vehicle::TVehicleCarMove, the object that moves a car (class name from the type names of the
 * shared pointer that Vehicle::TVehicleCar keeps it in; the file name is inferred from it).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first,
 * as in Game/fn_8026EE9C.cpp). */
/* Matching workaround: the unit's .rodata starts with the type names that TNumEdit.h and
 * CharaColliBaseCharInfo.h produce through their stand-in inline functions (see TNumEdit.h). The
 * headers come first, in the order of what they put in the unit's .rodata: the TNumEdit names,
 * the axes (USA (GUPE8P) 0x804CE3C4), the template that ToRwV3d copies (ToRwV3d.h, at 0x804CE3E8,
 * where the original has it), then the CharaColliBase names, as in HintRing.cpp. The 0x10 zero
 * bytes after the template are not reproduced: they come from a header object not identified
 * (HintRing has the same 0x1C zero bytes after its axes). Revisit when the original inline
 * functions, their real callers or the header with the conversion are recovered. */
/* Not matching, in the data: besides the .rodata offsets above, the original's .rodata, .data and
 * .sdata end with the type names, type records and tables of
 * Sonicteam::Gindows::Utility::VariableEditor::VariableBasic<float>, Sonicteam::Gindows::Object,
 * Sonicteam::Gindows::Utility::VariableEditor::Variable and boost::bad_function_call (USA (GUPE8P)
 * .rodata 0x804CE708-0x804CE840, .data 0x8053BE84-0x8053BF10, .sdata 0x805E85F0-0x805E8610), whose
 * code is not in the game: this file does not produce them. The tables of the shared-pointer
 * counters and exceptions before them hold zeros in the game where this build has the entries,
 * as for other files' copies the linker did not keep. */
#include "Game/TNumEdit.h"
#include "Game/FrameRotationAxes.h"
#include "Game/ToRwV3d.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/TVehicleCarMove.h"
#include "Game/CharaColliBase.h"
#include "Game/WrapAngle.h"
#include "Game/CollisionEffect.h"
#include "Game/PlayerCommands.h"
#include "Game/SharedConstants.h"
#include "Game/TVehicleCamera.h"
#include "Game/TVehicleCar.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/TBlockManage.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/VehicleAttack.h"
#include "Game/VehicleEffect.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_8003B8F4.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_801BFC28.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/VehicleResource.h"
#include "rw/rpworld.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include <cmath>
#include <cstdint>
#include <cstring>

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;

namespace Vehicle {

/* The movement parameters of one car type (placeholder name and field names; the four records,
 * one per type, are indexed by TVehicleCarMove::m_index). */
struct UnkCarMoveParam_8053BAF0 {
    /* The car type's name. */
    /* 0x00 */ const char *name;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
    /* 0x18 */ float field_0x18;
    /* 0x1C */ float field_0x1C;
    /* 0x20 */ float field_0x20;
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
    /* 0x68 */ float field_0x68;
    /* 0x6C */ float field_0x6C;
    /* 0x70 */ float field_0x70;
    /* 0x74 */ float field_0x74;
    /* 0x78 */ float field_0x78;
    /* 0x7C */ float field_0x7C;
    /* 0x80 */ const Fn8040Vector3 *field_0x80;
    /* 0x84 */ const Fn8040Vector3 *field_0x84;
    /* 0x88 */ const Fn8040Vector3 *field_0x88;
    /* 0x8C */ float field_0x8C;
    /* 0x90 */ float field_0x90;
    /* 0x94 */ float field_0x94;
    /* 0x98 */ float field_0x98;
    /* 0x9C */ float field_0x9C;
    /* 0xA0 */ float field_0xA0;
    /* The steepest ground, as an angle in radians: fn_801B9B18 compares a wheel's ground vector
     * with the body's up vector against its cosine. */
    /* 0xA4 */ float m_maxSlope;
    /* 0xA8 */ float field_0xA8;
};
CHECK_SIZEOF(UnkCarMoveParam_8053BAF0, 0xAC);

/* The probe context that fn_801B995C passes to IsProbeTarget (placeholder name, as
 * UnkProbeContext_801BFF9C in Game/fn_801BFB70.cpp): the flag mask that a hit must match and the
 * car's two collision objects, which the test skips. The constructor and the destructor are the
 * implicit ones (USA (GUPE8P) 0x801B9ADC and 0x801B9A80). */
struct UnkProbeContext_801B9ADC {
    /* 0x00 */ u32 mask;
    /* 0x04 */ boost::shared_ptr<CharaColliBase> ignored1; /* TVehicleBase::fn_801B6350 */
    /* 0x0C */ boost::shared_ptr<CharaColliBase> ignored2; /* TVehicleBase::fn_801B6380 */
    /* The vehicle that tests (name inferred): fn_801B9CA8 stores its vehicle argument here and
     * fn_801B995C stores 0. IsProbeTarget does not read it. */
    /* 0x14 */ TVehicleBase *vehicle;
};
CHECK_SIZEOF(UnkProbeContext_801B9ADC, 0x18);

static bool IsProbeTarget(const UnkProbeFilterRecord *record);
static bool fn_801B9CA8(TVehicleBase *vehicle, u32 mask, Fn8040Vector3 *position,
                        Fn8040Vector3 *movement, bool slide, boost::weak_ptr<CharInfo> *hitOwner,
                        int maxHits, UnkBitFlags_80014E04 *flags, float radius,
                        Fn8040Vector3 *ground, Fn8040Vector3 *hitPoint);

/* The attack list pool's destructor record precedes this unreferenced vector
 * (placeholder name and type). */
static Fn8040Vector3 lbl_80581074;

/* The three vectors of each car type's parameter record (placeholder names). */
static Fn8040Vector3 s_vector_80581080(0.0f, 16.0f, 0.0f);
static Fn8040Vector3 s_vector_8058108C(6.0f, 5.0f, 15.0f);
static Fn8040Vector3 s_vector_80581098(0.0f, 2.0f, 65.0f);
static Fn8040Vector3 s_vector_805810A4(0.0f, 16.0f, 0.0f);
static Fn8040Vector3 s_vector_805810B0(6.0f, 5.0f, 15.0f);
static Fn8040Vector3 s_vector_805810BC(0.0f, 2.0f, 60.0f);
static Fn8040Vector3 s_vector_805810C8(0.0f, 18.0f, 0.0f);
static Fn8040Vector3 s_vector_805810D4(8.0f, 8.0f, 22.0f);
static Fn8040Vector3 s_vector_805810E0(0.0f, 10.0f, 75.0f);
static Fn8040Vector3 s_vector_805810EC(0.0f, 16.0f, 0.0f);
static Fn8040Vector3 s_vector_805810F8(3.0f, 5.0f, 15.0f);
static Fn8040Vector3 s_vector_80581104(0.0f, 2.0f, 45.0f);

// clang-format off
/* The parameter records of the four car types (placeholder name). */
static UnkCarMoveParam_8053BAF0 s_params[4] = {
    {"Jeep", 6, 70, 3.0f, 24.0f, -0.1f, 450.0f, 180.0f, 360.0f, 180.0f, 1.0f, 1.5f, 9.0f,
     -127.0f, -9.0f, -0.1f, 3.0f, 14.0f, 0.97f, 0.011f, 2.6f, 1.0f, 1.52f, 360.0f, 1.3f, 150.0f,
     0.2f, 60.0f, 1.0f, 0.03f, 0.075f, 1.75f, &s_vector_80581080, &s_vector_8058108C,
     &s_vector_80581098, 13.0f, 12.0f, 9.5f, -1.5f, -0.0003f, 0.1f,
     45.0f * (lbl_805FAD38 / 180.0f), 0.007f},
    {"Open", 6, 50, 2.4f, 19.2f, -0.1f, 600.0f, 180.0f, 450.0f, 225.0f, 1.0f, 1.5f, 9.0f,
     -127.0f, -9.0f, -0.1f, 3.0f, 14.0f, 0.97f, 0.011f, 2.6f, 1.0f, 1.3f, 360.0f, 1.3f, 180.0f,
     0.2f, 60.0f, 1.0f, 0.03f, 0.075f, 1.75f, &s_vector_805810A4, &s_vector_805810B0,
     &s_vector_805810BC, 13.0f, 12.0f, 9.5f, -1.5f, -0.0003f, 0.1f,
     45.0f * (lbl_805FAD38 / 180.0f), 0.007f},
    {"GUN", 10, 200, 3.0f, 24.0f, -0.1f, 450.0f, 135.0f, 230.0f, 115.0f, 1.0f, 1.5f, 9.0f,
     -127.0f, -9.0f, -0.1f, 3.0f, 14.0f, 0.97f, 0.011f, 2.6f, 1.0f, 1.52f, 360.0f, 1.3f, 200.0f,
     0.2f, 60.0f, 1.0f, 0.03f, 0.075f, 1.75f, &s_vector_805810C8, &s_vector_805810D4,
     &s_vector_805810E0, 20.0f, 12.0f, 10.5f, -1.5f, -0.0003f, 0.1f,
     45.0f * (lbl_805FAD38 / 180.0f), 0.007f},
    {"BIKE", 4, 40, 1.5f, 14.0f, -0.1f, 700.0f, 150.0f, 350.0f, 200.0f, 1.0f, 1.3f, 9.0f,
     -127.0f, -9.0f, -0.1f, 3.0f, 14.0f, 0.97f, 0.011f, 2.6f, 1.0f, 1.52f, 12.0f, 0.3f, 150.0f,
     0.2f, 60.0f, 0.5f, 0.04f, 0.1f, 1.75f, &s_vector_805810EC, &s_vector_805810F8,
     &s_vector_80581104, 13.0f, 8.0f, 5.5f, 7.0f, 0.0f, 0.6f, 60.0f * (lbl_805FAD38 / 180.0f),
     0.01f},
};
// clang-format on

/* How far each hit pushes the sphere out along the hit's vector (name inferred, as in
 * Game/fn_801BFB70.cpp).
 * Matching workaround: as in Game/fn_801BFB70.cpp, the original stores this float in the file's
 * start-up function (USA (GUPE8P) 0x801BF9E4) from the constant 0x3CA3D70B at 0x805F5B18, one
 * unit in the last place above 0.02f; the stand-in of UnkStartupFloat_800E2570.h holds the exact
 * value. Revisit when the original initialiser is found. */
static const float s_hitSeparation = UnkStartupFloat_800E2570(0.020000001f).value;

/* Writable floats of the file (.sdata, USA (GUPE8P) 0x805E8578-0x805E85B8; meanings unknown). */
static float lbl_805E8578 = 0.006667f;
static float lbl_805E857C = 1.5f;
static float lbl_805E8580 = 0.8f;
static float lbl_805E8584 = 0.1f;
static float lbl_805E8588 = 0.25f;
static float lbl_805E858C = 25.0f;
static float lbl_805E8590 = 1.5f;
static float lbl_805E8594 = 0.1f;
static float lbl_805E8598 = 0.5f;
static float lbl_805E859C = 8.0f;
static float lbl_805E85A0 = 18.0f;
static float lbl_805E85A4 = 6.0f;
static float lbl_805E85A8 = 18.0f;
static float lbl_805E85AC = 6.0f;
static float lbl_805E85B0 = 18.0f;
static float lbl_805E85B4 = 6.0f;

void TVehicleCarMove::fn_801BF7C0(int type) {}

TVehicleCarMove::TVehicleCarMove(TVehicleCar *car, int index) : m_index(index), m_car(car) {
    memset(m_bodies, 0, sizeof(m_bodies));
    memset(&field_0x23C, 0, sizeof(field_0x23C));
    field_0x2A4 = 0;
    field_0x2A0 = 0;
}

TVehicleCarMove::~TVehicleCarMove() {
    fn_801BF4E8();
}

void TVehicleCarMove::fn_801BF52C() {
    fn_801BEE58(1, 0);
    fn_801BAA4C();
    fn_801BC284();
    fn_801BABF8(0, 0);
}

void TVehicleCarMove::fn_801BF4E8() {
    field_0x280->fn_801B4CF4();
    field_0x280->fn_801B4D60();
    delete field_0x280;
}

void TVehicleCarMove::fn_801BEE58(int state, int arg) {
    if (state == m_bodies[0].field_0x0) {
        return;
    }

    switch (state) {
    case 1:
        field_0x268.reset();
        break;
    case 2: {
        UnkObject_80051734 *object = UnkObjectSingleton_80051734::Instance();
        field_0x260 = object->field_0x11C[arg];
        field_0x268 = boost::shared_ptr<TVehicleCamera>(new TVehicleCamera(
            &field_0x2A8.field_0x0, &m_bodies[0].m_rotation, s_params[m_index].field_0x88));
        if (m_bodies[0].field_0x0 == 2 && field_0x29C != 5) {
            field_0x29C = 6;
        }
        const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
        fn_801BA854(0x200, 2, 1.25f, 1.25f, param->field_0x7C);
        field_0x280->fn_801B4DAC(field_0x278);
        field_0x280->fn_801B4D18(boost::bind(&TVehicleCarMove::fn_801BB5F4, this, _1));
        field_0x280->fn_801B4D3C(boost::bind(&TVehicleCarMove::fn_801BB554, this, _1),
                                 boost::bind(&TVehicleCarMove::fn_801BB4B8, this, _1));
        field_0x2A8.field_0xD = 1;
        break;
    }
    case 3:
        field_0x268.reset();
        break;
    }
    m_bodies[0].field_0x0 = state;
}

void TVehicleCarMove::fn_801BE8B0(float dt) {
    if (lbl_8057D6A0.field_0xA8.field_0x20) {
        return;
    }

    if (m_bodies[0].field_0x0 == 1 && field_0x2A8.field_0xE == 0 &&
        m_bodies[0].m_wheels[1].field_0x30 >= 0.1f) {
        boost::shared_ptr<TBlockManage::forBlockCheck> list(fn_8003A154(&field_0x2A8.field_0x10));
        if (fn_80039EDC(list)) {
            return;
        }
    }

    fn_801BB3A8();
    switch (m_bodies[0].field_0x0) {
    case 1:
        memset(&m_bodies[0].field_0x54, 0, sizeof(m_bodies[0].field_0x54));
        fn_801BC90C(dt);
        fn_801BB834(dt);
        fn_801BB3F0(dt);
        fn_801BC484(dt);
        fn_801BDA84();
        break;
    case 2:
        fn_801BD800(dt);
        fn_801BC90C(dt);
        fn_801BB834(dt);
        fn_801BB3F0(dt);
        fn_801C067C(m_car, m_car->fn_801B6380());
        fn_801BC484(dt);
        fn_801BDA84();
        break;
    }
    fn_801BB01C();
    if (m_bodies[0].field_0x0 == 2) {
        fn_801BC3F8();
    }

    if (m_car->fn_801B64F8() <= 0.0f) {
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x202E, 0, 0);
        if (m_car->field_0x74 != 0) {
            Fn8040Matrix34 matrix = fn_8040B034(m_bodies[0].m_position);
            fn_8040B80C(&matrix, m_bodies[0].m_rotation.z);
            fn_8040B884(&matrix, m_bodies[0].m_rotation.x);
            fn_8040B848(&matrix, m_bodies[0].m_rotation.y);
            /* The vehicle's field_0x74 always holds its Vehicle::Effect task (see TVehicleBase). */
            static_cast<Effect *>(m_car->field_0x74)->fn_8034F1D0(&matrix);
        }
        m_car->fn_801B6030(0);
        m_car->fn_801B6944();
    }
    field_0x0++;
}

/* Moves current towards target by 1 / (rate + 1) of the difference (name inferred). */
static inline float Smooth(float current, float target, float rate) {
    float difference = current - target;
    return target + difference * rate / (rate + 1.0f);
}

/* Not matching (142 of the 482 instruction words differ in USA (GUPE8P)), for three reasons:
 * - the general registers of the body pointer and the two matrices are given in another order
 *   (an order change of the allocator fixes 8 of the 9 values that differ);
 * - the original passes the result of RwFrameGetLTM through r0 and sets up the frame argument
 *   before the null test in the body-model loop; this build moves it directly;
 * - the .rodata offsets after 0x64 differ by 0x10: the last 0x10 of the 0x1C zero bytes after the
 *   axes are not reproduced (see the include comment at the top of the file).
 * Locals for the LTM, the clump, the frame and the matrix, a model pointer and other declaration
 * orders did not change the first two. */
void TVehicleCarMove::fn_801BDFA8() {
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];

    RwMatrix *bodyMatrix = fn_8047F994();
    RwV3d position = ToRwV3d(body->m_position);
    fn_8047F59C(bodyMatrix, &position, rwCOMBINEREPLACE);
    fn_801BE830(bodyMatrix, rwCOMBINEPRECONCAT, body->m_rotation.z);
    fn_801BE7B0(bodyMatrix, rwCOMBINEPRECONCAT, body->m_rotation.x);
    fn_801BE730(bodyMatrix, rwCOMBINEPRECONCAT, body->m_rotation.y);
    if (m_index == 3) {
        fn_801BE830(bodyMatrix, rwCOMBINEPRECONCAT, body->field_0x48);
    }

    RwMatrix *partMatrix = fn_8047F994();
    RwV3d pivot = ToRwV3d(body->field_0x8C.field_0x10);
    RwV3d lift = {0.0f, body->field_0x4C, 0.0f};
    fn_801BE7B0(partMatrix, rwCOMBINEREPLACE, -body->field_0x6C.field_0xC);
    fn_801BE830(partMatrix, rwCOMBINEPOSTCONCAT, body->field_0x48);
    fn_801BE7B0(partMatrix, rwCOMBINEPOSTCONCAT, body->field_0x44);
    fn_8047F59C(partMatrix, &lift, rwCOMBINEPOSTCONCAT);
    fn_801BE730(partMatrix, rwCOMBINEPOSTCONCAT, body->field_0x8C.field_0x1C.y);
    fn_801BE7B0(partMatrix, rwCOMBINEPOSTCONCAT, body->field_0x8C.field_0x1C.x);
    fn_801BE830(partMatrix, rwCOMBINEPOSTCONCAT, body->field_0x8C.field_0x1C.z);
    fn_8047F59C(partMatrix, &pivot, rwCOMBINEPOSTCONCAT);

    for (int i = 0; i < 3; i++) {
        if (m_car->m_models.m_body[i].m_clump != 0) {
            fn_801BC224(m_car->m_models.m_body[i].m_clump);
            RwFrame *frame =
                static_cast<RwFrame *>(m_car->m_models.m_body[i].m_clump->object.parent);
            if (i == 1) {
                fn_804876E8(frame, bodyMatrix, rwCOMBINEREPLACE);
            } else if (i == 2 && m_index == 3) {
                fn_804876E8(frame, RwFrameGetLTM(fn_801BA6D4(11)), rwCOMBINEREPLACE);
            } else {
                fn_804876E8(frame, partMatrix, rwCOMBINEREPLACE);
            }
        }
    }

    if (body->field_0x38 != m_bodies[1].field_0x38) {
        m_car->fn_801B8AFC(m_bodies[1].field_0x38);
        m_car->fn_801B8C68(body->field_0x38);
        fn_801BA618(body->field_0x54.field_0x8);
        if (m_index == 3) {
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x202E, 0, 0);
        } else {
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x203C, 0, 0);
        }
    }

    for (int i = 0; i < 3; i++) {
        int row = body->field_0x38;
        if (m_car->m_models.m_parts[row][i].m_clump != 0) {
            fn_801BC224(m_car->m_models.m_parts[row][i].m_clump);
            if (m_car->m_models.m_parts[row][i].m_motion != 0) {
                Fn8040Vector3 partPosition;
                Fn8040Vector3 partRotation;
                partPosition.x = body->field_0x8C.field_0x10.x;
                partPosition.y = body->field_0x8C.field_0x10.y;
                partPosition.z = body->field_0x8C.field_0x10.z;
                UnkRotation3 angles(0.0f, 0.0f, 0.0f);
                Fn8040Matrix34 matrix = fn_8040B0C0(body->field_0x8C.field_0x1C.z);
                fn_8040B884(&matrix, body->field_0x8C.field_0x1C.x);
                fn_8040B848(&matrix, body->field_0x8C.field_0x1C.y);
                fn_8040B59C(&matrix, Fn8040Vector3(0.0f, body->field_0x4C, 0.0f));
                fn_8040B884(&matrix, body->field_0x44);
                fn_8040B80C(&matrix, body->field_0x48);
                fn_8040B884(&matrix, -body->field_0x6C.field_0xC);
                fn_800494F8(&angles, &matrix);
                partRotation.x = angles.x;
                partRotation.y = angles.y;
                partRotation.z = angles.z;
                fn_804173A8(m_car->m_models.m_parts[row][i].m_motion, &partPosition, &partRotation,
                            1);
                stMtnRequestCurrentFrame(m_car->m_models.m_parts[row][i].m_motion, 0,
                                         body->field_0x3C);
                fn_80415EA4(m_car->m_models.m_parts[row][i].m_motion);
                m_car->m_models.m_parts[row][i].m_animator->fn_800159AC();
            } else {
                fn_804876E8(
                    static_cast<RwFrame *>(
                        m_car->m_models.m_parts[body->field_0x38][i].m_clump->object.parent),
                    partMatrix, rwCOMBINEREPLACE);
            }
        }
    }

    if (body->field_0x54.field_0x8 != m_bodies[1].field_0x54.field_0x8) {
        fn_801BA618(body->field_0x54.field_0x8);
    }

    for (int i = 0; i < 4; i++) {
        switch (i) {
        case 0: {
            RwFrame *frame = fn_801BA6D4(1);
            if (frame != 0) {
                RwV3d position = frame->modelling.pos;
                fn_80487784(frame, &s_xAxis,
                            body->field_0x8C.field_0x0[i] * (180.0f / lbl_805FAD38),
                            rwCOMBINEREPLACE);
                fn_80487784(frame, &s_yAxis, field_0x23C.field_0x4 * (180.0f / lbl_805FAD38),
                            rwCOMBINEPOSTCONCAT);
                fn_804875B0(frame, &position, rwCOMBINEPOSTCONCAT);
            }
            break;
        }
        case 1: {
            RwFrame *frame = fn_801BA6D4(0);
            if (frame != 0) {
                RwV3d position = frame->modelling.pos;
                fn_80487784(frame, &s_xAxis,
                            body->field_0x8C.field_0x0[i] * (180.0f / lbl_805FAD38),
                            rwCOMBINEREPLACE);
                fn_80487784(frame, &s_yAxis, field_0x23C.field_0x4 * (180.0f / lbl_805FAD38),
                            rwCOMBINEPOSTCONCAT);
                fn_804875B0(frame, &position, rwCOMBINEPOSTCONCAT);
            }
            break;
        }
        case 2: {
            RwFrame *frame = fn_801BA6D4(3);
            if (frame != 0) {
                RwV3d position = frame->modelling.pos;
                fn_80487784(frame, &s_xAxis,
                            body->field_0x8C.field_0x0[i] * (180.0f / lbl_805FAD38),
                            rwCOMBINEREPLACE);
                fn_804875B0(frame, &position, rwCOMBINEPOSTCONCAT);
            }
            break;
        }
        case 3: {
            RwFrame *frame = fn_801BA6D4(2);
            if (frame != 0) {
                RwV3d position = frame->modelling.pos;
                fn_80487784(frame, &s_xAxis,
                            body->field_0x8C.field_0x0[i] * (180.0f / lbl_805FAD38),
                            rwCOMBINEREPLACE);
                fn_804875B0(frame, &position, rwCOMBINEPOSTCONCAT);
            }
            break;
        }
        }
    }

    fn_8047F958(bodyMatrix);
    fn_8047F958(partMatrix);

    RwFrame *cameraFrame = fn_801BA6D4(8);
    if (cameraFrame != 0) {
        RwMatrix *ltm = RwFrameGetLTM(cameraFrame);
        field_0x284.m_position.x = ltm->pos.x;
        field_0x284.m_position.y = ltm->pos.y;
        field_0x284.m_position.z = ltm->pos.z;
    }

    Fn8040Matrix34 matrix = fn_8040B0C0(body->field_0x8C.field_0x1C.z);
    fn_8040B884(&matrix, body->field_0x8C.field_0x1C.x);
    fn_8040B848(&matrix, body->field_0x8C.field_0x1C.y);
    fn_8040B884(&matrix, body->field_0x44);
    fn_8040B80C(&matrix, body->field_0x48);
    fn_8040B884(&matrix, -body->field_0x6C.field_0xC);
    fn_800494F8(&field_0x284.m_rotation, &matrix);

    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    field_0x2A8.field_0x0.x = body->m_position.x;
    field_0x2A8.field_0x0.z = body->m_position.z;
    field_0x2A8.field_0x0.y = body->m_position.y + param->field_0x8C;
}

/* The car's command handler (behaviour inferred): SetAngleCommand (id 3) sets the yaw,
 * ClrVelocityCommand (id 4) zeroes the body's velocity, speed and the wheels' velocities,
 * SetVelocityCommand (id 5) sets them from half its velocity and turns the body to face it; each
 * of them sets bit 1 of the command's flags (id 7 is ignored). A command whose bit 1 is still clear
 * goes on to TVehicleBase::fn_801B6860. The casts are tested. */
void TVehicleCarMove::fn_801BDD84(CharCommand *command) {
    switch (command->m_type) {
    case 3: {
        SetAngleCommand *angle = dynamic_cast<SetAngleCommand *>(command);
        if (angle != 0) {
            m_bodies[0].m_rotation.y = angle->m_angles.y;
        }
        command->m_flags |= 2;
        break;
    }
    case 4:
        m_bodies[0].field_0x34 = 0.0f;
        m_bodies[0].field_0x28 = Fn8040Vector3(0.0f, 0.0f, 0.0f);
        m_bodies[0].m_wheels[0].field_0xC = Fn8040Vector3(0.0f, 0.0f, 0.0f);
        m_bodies[0].m_wheels[1].field_0xC = Fn8040Vector3(0.0f, 0.0f, 0.0f);
        command->m_flags |= 2;
        break;
    case 5: {
        SetVelocityCommand *velocity = dynamic_cast<SetVelocityCommand *>(command);
        if (velocity != 0) {
            m_bodies[0].field_0x28 = velocity->m_velocity * lbl_805E8598;
            m_bodies[0].field_0x34 = fn_8040CF50(m_bodies[0].field_0x28);
            m_bodies[0].m_wheels[0].field_0xC = velocity->m_velocity * lbl_805E8598;
            m_bodies[0].m_wheels[1].field_0xC = velocity->m_velocity * lbl_805E8598;

            Fn8040Matrix34 matrix = fn_8040B1B0(-m_bodies[0].m_rotation.x);
            fn_8040B80C(&matrix, -m_bodies[0].m_rotation.z);
            Fn8040Vector3 local(fn_8040B618(matrix, velocity->m_velocity));
            UnkRotation3 angles(0.0f, 0.0f, 0.0f);
            /* Original form: the address of fn_80016284's result temporary is passed directly
             * (built at sp+0x8 by the call at USA (GUPE8P) 0x801BDF4C and passed at 0x801BDF54),
             * with the pointer to angles.y computed before that call. This compiler accepts the
             * address of a class rvalue, which ISO C++ does not; a named copy adds a copy, and a
             * reference-bound result moves the pointer's copy into r5 (measured). */
            fn_8003B9E8(&fn_80016284(local), &angles.x, &angles.y);
            m_bodies[0].m_rotation.y = angles.y;
            fn_801BA770();
        }
        command->m_flags |= 2;
        break;
    }
    case 7:
        break;
    }

    if ((command->m_flags & 2) == 0) {
        m_car->fn_801B6860(command);
    }
}

/* Not matching (49 of the 192 instruction words differ in USA (GUPE8P); one relocation is on a
 * different instruction): the original keeps this in r30 and the volume in r31, the other way
 * round from this build; it also sign-extends the volume at another place and loads the timer
 * and 0.0f in the other order. One volume variable for all the sounds, the comparisons swapped
 * and an inline sound helper did not change it.
 *
 * Each looped sound's owner key is this car's address plus the sound id (USA (GUPE8P) 0x801BDAB4
 * adds 0x202C to this), so each car keeps its own slot for an id. The sound manager
 * only stores and compares the key (see fn_801D53C4), and the sums lie past the end of the 0x2F0
 * byte object, so they are formed as std::uintptr_t integers and never as object pointers. */
void TVehicleCarMove::fn_801BDA84() {
    if (m_bodies[0].field_0x0 == 2 && m_bodies[0].field_0x54.field_0x8 != 0) {
        fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x202C, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) + 0x202C),
                    2, 0, 5);
    }
    if (m_bodies[0].field_0x6C.field_0x0 != 0.0f && m_bodies[0].field_0x0 == 2) {
        int volume = 80.0f * (m_bodies[0].field_0x6C.field_0x0 / 60.0f) + 47.0f;
        if (volume > 127) {
            volume = 127;
        }
        fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x203B, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) + 0x203B),
                    2, static_cast<s8>(volume), 3);
    }
    if (field_0x23C.field_0x14 != 0) {
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x2030, 0, 0);
        field_0x23C.field_0x14 = 0;
    }
    if (m_bodies[0].field_0x0 == 2) {
        if (field_0x2A8.field_0xD != 0) {
            int volume = -127.0f * (fn_8000A980(m_bodies[0].field_0x34) * 0.5f);
            if (volume > 0) {
                volume = 0;
            }
            if (volume < -127) {
                volume = -127;
            }
            switch (m_index) {
            case 0:
                fn_801D53C4(
                    UnkSoundManagerSingleton_80053164::Instance(), 0x2034, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) + 0x2034),
                    2, static_cast<s8>(volume), 3);
                break;
            case 1:
                fn_801D53C4(
                    UnkSoundManagerSingleton_80053164::Instance(), 0x2031, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) + 0x2031),
                    2, static_cast<s8>(volume), 3);
                break;
            case 2:
                fn_801D53C4(
                    UnkSoundManagerSingleton_80053164::Instance(), 0x2037, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) + 0x2037),
                    2, static_cast<s8>(volume), 3);
                break;
            case 3:
                fn_801D53C4(
                    UnkSoundManagerSingleton_80053164::Instance(), 0x203F, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) + 0x203F),
                    2, static_cast<s8>(volume), 3);
                break;
            }
        }
        if (field_0x2A8.field_0xD == 0) {
            int volume = 127.0f * (fn_8000A980(m_bodies[0].field_0x34) * 0.5f) + -127.0f;
            if (volume > 0) {
                volume = 0;
            }
            if (volume < -127) {
                volume = -127;
            }
            switch (m_index) {
            case 0:
                fn_801D53C4(
                    UnkSoundManagerSingleton_80053164::Instance(), 0x2036, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) + 0x2036),
                    2, static_cast<s8>(volume), 3);
                break;
            case 1:
                fn_801D53C4(
                    UnkSoundManagerSingleton_80053164::Instance(), 0x2033, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) + 0x2033),
                    2, static_cast<s8>(volume), 3);
                break;
            case 2:
                fn_801D53C4(
                    UnkSoundManagerSingleton_80053164::Instance(), 0x2039, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) + 0x2039),
                    2, static_cast<s8>(volume), 3);
                break;
            case 3:
                fn_801D53C4(
                    UnkSoundManagerSingleton_80053164::Instance(), 0x2041, 0,
                    reinterpret_cast<const void *>(reinterpret_cast<std::uintptr_t>(this) + 0x2041),
                    2, static_cast<s8>(volume), 3);
                break;
            }
        }
    }
}

/* The element of fn_80051734's singleton for a pad index (name inferred). */
static inline const UnkElement_8040DD24 &GetPadElement(u32 pad) {
    UnkObject_80051734 *object = UnkObjectSingleton_80051734::Instance();
    return object->field_0x28[pad];
}

/* Not matching (29 of the 161 instruction words differ in USA (GUPE8P); every relocation matches),
 * for two reasons:
 * - the original builds the address of the pad's input element once per block (add of the scaled
 *   index, then loads at fixed offsets); this build folds the offsets into indexed loads. A member
 *   function of UnkObject_80051734 that returns one input value gives the original's form for the
 *   first block (measured), so the original probably read the input through such getters, which
 *   are not known;
 * - in seven sums of a constant and 1.0f the original adds the operands in the other order.
 * Locals for the difference, the divisor and the product moved only the products. */
void TVehicleCarMove::fn_801BD800(float dt) {
    float moveX = GetPadElement(field_0x260).field_0x10;
    m_bodies[0].field_0x54.field_0x0 =
        Smooth(m_bodies[0].field_0x54.field_0x0, moveX, lbl_805E859C);

    if ((GetPadElement(field_0x260).field_0x0 & 1) == 1) {
        m_bodies[0].field_0x54.field_0x6 = 1;
        m_bodies[0].field_0x54.field_0xC =
            Smooth(m_bodies[0].field_0x54.field_0xC, 1.0f, lbl_805E85A0);
    } else {
        m_bodies[0].field_0x54.field_0x6 = 0;
        m_bodies[0].field_0x54.field_0xC =
            Smooth(m_bodies[0].field_0x54.field_0xC, 0.0f, lbl_805E85A4);
    }

    if ((GetPadElement(field_0x260).field_0x8 & 1) == 1) {
        m_bodies[0].field_0x54.field_0x4 = 1;
        if (field_0x2A8.field_0xD != 0) {
            field_0x2A8.field_0xD = 0;
        }
    } else {
        m_bodies[0].field_0x54.field_0x4 = 0;
    }

    if ((GetPadElement(field_0x260).field_0x0 & 8) == 8) {
        m_bodies[0].field_0x54.field_0x8 = 1;
        m_bodies[0].field_0x54.field_0x14 =
            Smooth(m_bodies[0].field_0x54.field_0x14, 1.0f, lbl_805E85A8);
    } else {
        m_bodies[0].field_0x54.field_0x8 = 0;
        m_bodies[0].field_0x54.field_0x14 =
            Smooth(m_bodies[0].field_0x54.field_0x14, 0.0f, lbl_805E85AC);
    }

    if (GetPadElement(field_0x260).field_0x14 > 0.45f) {
        m_bodies[0].field_0x54.field_0x7 = 1;
        m_bodies[0].field_0x54.field_0x10 =
            Smooth(m_bodies[0].field_0x54.field_0x10, 1.0f, lbl_805E85B0);
        if (field_0x2A8.field_0xD != 0) {
            field_0x2A8.field_0xD = 0;
        }
    } else {
        m_bodies[0].field_0x54.field_0x7 = 0;
        m_bodies[0].field_0x54.field_0x10 =
            Smooth(m_bodies[0].field_0x54.field_0x10, 0.0f, lbl_805E85B4);
    }

    if ((GetPadElement(field_0x260).field_0x8 & 8) == 8 &&
        fn_8000A980(m_bodies[0].field_0x34) < lbl_805E858C) {
        m_bodies[0].field_0x54.field_0x5 = 1;
    } else {
        m_bodies[0].field_0x54.field_0x5 = 0;
    }
}

/* Updates the timers at 0x0, 0x4 and 0x8 and the value at 0xC of the first body's object at 0x6C
 * (behaviour inferred). "Clears" below means the three timers are set to 0.0f.
 * - No wheel on the ground: clears.
 * - Timer 0x0 running (above 0): it runs on and the value falls. The block's byte at
 *   0x4 clears and sets field_0x2A8.field_0xC. Timer 0x8 runs while |x| of the vector at 0x14 is
 *   below param's 0x6C or the body's float at 0x34 is below lbl_805E858C; when it reaches param's
 *   0x70 it clears and sets field_0x2A8.field_0xC.
 * - Timer 0x4 at param's 0x68 or above: the value rises. With the float at 0x34 below
 *   param's 0x64 it clears; otherwise, when the block's byte at 0x6 is set, timer 0x0 starts while
 *   |moveX| (the float at 0x10 of the pad's element) is above 0.4 and it clears when not.
 * - Otherwise the value falls, and timer 0x4 runs while the float at 0x34 is at param's 0x64 or
 *   above and the byte at 0x6 is clear; when not, it clears. */
void TVehicleCarMove::fn_801BD55C(float dt) {
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    if (!fn_801B9B18(body, &body->m_wheels[0]) && !fn_801B9B18(body, &body->m_wheels[1])) {
        body->field_0x6C.field_0x0 = 0.0f;
        body->field_0x6C.field_0x4 = 0.0f;
        body->field_0x6C.field_0x8 = 0.0f;
        return;
    }

    if (body->field_0x6C.field_0x0 > 0.0f) {
        body->field_0x6C.field_0x0 += dt;
        /* The level at 0x6C + 0xC falls at param's rate at 0x78 per unit of dt, down to 0.
         * Matching workaround: this block and the two below look the parameter record up again
         * and address the level through this, although param and body are live. The original
         * does both at each of the three sites (USA (GUPE8P) 0x801BD5F4, 0x801BD6B8 and
         * 0x801BD770): it loads m_index again after the preceding store and addresses the level
         * at this + 0x7C. Writing the operations with param and body gives different code and size
         * (measured). Revisit if the original form of these updates is found. */
        {
            const UnkCarMoveParam_8053BAF0 *levelParam = &s_params[m_index];
            m_bodies[0].field_0x6C.field_0xC -= levelParam->field_0x78 * dt;
            if (m_bodies[0].field_0x6C.field_0xC < 0.0f) {
                m_bodies[0].field_0x6C.field_0xC = 0.0f;
            }
        }
        if (body->field_0x54.field_0x4 != 0) {
            body->field_0x6C.field_0x0 = 0.0f;
            body->field_0x6C.field_0x4 = 0.0f;
            body->field_0x6C.field_0x8 = 0.0f;
            field_0x2A8.field_0xC = 1;
        }
        if (fn_8000A980(body->field_0x6C.field_0x14.x) < param->field_0x6C ||
            body->field_0x34 < lbl_805E858C) {
            body->field_0x6C.field_0x8 += dt;
            if (body->field_0x6C.field_0x8 >= param->field_0x70) {
                body->field_0x6C.field_0x0 = 0.0f;
                body->field_0x6C.field_0x4 = 0.0f;
                body->field_0x6C.field_0x8 = 0.0f;
                field_0x2A8.field_0xC = 1;
            }
        }
    } else if (body->field_0x6C.field_0x4 >= param->field_0x68) {
        /* The level rises at the same rate, up to param's 0x74 (see the first block). */
        {
            const UnkCarMoveParam_8053BAF0 *levelParam = &s_params[m_index];
            m_bodies[0].field_0x6C.field_0xC += levelParam->field_0x78 * dt;
            if (m_bodies[0].field_0x6C.field_0xC >= levelParam->field_0x74) {
                m_bodies[0].field_0x6C.field_0xC = levelParam->field_0x74;
            }
        }
        if (body->field_0x34 >= param->field_0x64) {
            if (body->field_0x54.field_0x6 != 0) {
                /* The pad index from fn_801BEE58 indexes the six elements unchecked. */
                u32 pad = field_0x260;
                UnkObject_80051734 *object = UnkObjectSingleton_80051734::Instance();
                if (fn_8000A980(object->field_0x28[pad].field_0x10) > 0.4f) {
                    body->field_0x6C.field_0x0 += dt;
                } else {
                    body->field_0x6C.field_0x0 = 0.0f;
                    body->field_0x6C.field_0x4 = 0.0f;
                    body->field_0x6C.field_0x8 = 0.0f;
                }
            }
        } else {
            body->field_0x6C.field_0x0 = 0.0f;
            body->field_0x6C.field_0x4 = 0.0f;
            body->field_0x6C.field_0x8 = 0.0f;
        }
    } else {
        /* The level falls as in the first block. */
        {
            const UnkCarMoveParam_8053BAF0 *levelParam = &s_params[m_index];
            m_bodies[0].field_0x6C.field_0xC -= levelParam->field_0x78 * dt;
            if (m_bodies[0].field_0x6C.field_0xC < 0.0f) {
                m_bodies[0].field_0x6C.field_0xC = 0.0f;
            }
        }
        if (body->field_0x34 >= param->field_0x64 && body->field_0x54.field_0x6 == 0) {
            body->field_0x6C.field_0x4 += dt;
        } else {
            body->field_0x6C.field_0x0 = 0.0f;
            body->field_0x6C.field_0x4 = 0.0f;
            body->field_0x6C.field_0x8 = 0.0f;
        }
    }
}

Fn8040Vector3 TVehicleCarMove::fn_801BD2F4(UnkCarMoveWheel_801BF774 *wheel,
                                           const Fn8040Matrix34 *matrix) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    float previous = m_bodies[1].field_0x34;
    Fn8040Vector3 forward(fn_8040B618(*matrix, Fn8040Vector3(0.0f, 0.0f, -1.0f)));
    Fn8040Vector3 up(fn_8040B618(*matrix, Fn8040Vector3(0.0f, 1.0f, 0.0f)));
    Fn8040Vector3 right(fn_8040B618(*matrix, Fn8040Vector3(1.0f, 0.0f, 0.0f)));
    Fn8040Vector3 push(lbl_805E07A0);

    if (fn_801B9B18(body, wheel)) {
        if (body->field_0x54.field_0x7 != 0 && previous < lbl_805E858C) {
            push = forward * -param->field_0x24 * body->field_0x54.field_0x10;
        }
        if (body->field_0x54.field_0x6 != 0 && previous > -lbl_805E858C &&
            previous < param->field_0x18) {
            push = forward * param->field_0x20 * body->field_0x54.field_0xC;
        }
    }

    if (fn_801B9B18(body, wheel)) {
        AddVector(&push, Fn8040Vector3(0.0f, param->field_0x34, 0.0f));
        if (!wheel->field_0x24.Test(2) && field_0x2A8.field_0xC == 0) {
            fn_8040F990(0, &wheel->field_0xC, wheel->field_0xC, right);
        }
    } else {
        AddVector(&push, Fn8040Vector3(0.0f, param->field_0x34, 0.0f));
    }
    return push;
}

void TVehicleCarMove::fn_801BD0C8(UnkCarMoveWheel_801BF774 *wheel,
                                  const Fn8040Vector3 *acceleration, const Fn8040Vector3 *normal,
                                  float dt) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    if (wheel->field_0x24.Test(0)) {
        if (m_bodies[0].field_0x0 == 2) {
            if (fn_801B9B18(body, wheel) && body->field_0x54.field_0x8 == 0) {
                if (field_0x2A8.field_0xC != 0) {
                    Fn8040Vector3 velocityAlong;
                    Fn8040Vector3 velocityAcross;
                    fn_8040F990(&velocityAlong, &velocityAcross, wheel->field_0xC, *normal);
                    Fn8040Vector3 accelerationAlong;
                    Fn8040Vector3 accelerationAcross;
                    fn_8040F990(&accelerationAlong, &accelerationAcross, *acceleration, *normal);
                    fn_804103E8(&wheel->field_0x0, &velocityAlong, &accelerationAlong,
                                param->field_0x30, dt);
                    fn_804103E8(&wheel->field_0x0, &velocityAcross, &accelerationAcross,
                                param->field_0x28, dt);
                    wheel->field_0xC = velocityAlong + velocityAcross;
                } else {
                    fn_804103E8(&wheel->field_0x0, &wheel->field_0xC, acceleration,
                                param->field_0x28, dt);
                }
            } else {
                fn_804103E8(&wheel->field_0x0, &wheel->field_0xC, acceleration,
                            param->field_0x30 * body->field_0x54.field_0x14 + param->field_0x2C,
                            dt);
            }
        } else {
            fn_804103E8(&wheel->field_0x0, &wheel->field_0xC, acceleration,
                        5.0f * param->field_0x30, dt);
        }
    } else {
        Fn8040Vector3 velocityAcross;
        Fn8040Vector3 velocityAlong;
        fn_8040F990(&velocityAlong, &velocityAcross, wheel->field_0xC,
                    Fn8040Vector3(0.0f, -1.0f, 0.0f));
        Fn8040Vector3 accelerationAcross;
        Fn8040Vector3 accelerationAlong;
        fn_8040F990(&accelerationAlong, &accelerationAcross, *acceleration,
                    Fn8040Vector3(0.0f, -1.0f, 0.0f));
        fn_804103E8(&wheel->field_0x0, &velocityAcross, &accelerationAcross, 3.75f, dt);
        fn_804103E8(&wheel->field_0x0, &velocityAlong, &accelerationAlong, 0.6667f, dt);
        wheel->field_0xC = velocityAcross + velocityAlong;
    }
}

void TVehicleCarMove::fn_801BCEF4(UnkCarMoveWheel_801BF774 *wheel,
                                  const Fn8040Vector3 *acceleration, const Fn8040Vector3 *normal,
                                  float dt) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    if (wheel->field_0x24.Test(0)) {
        if (fn_801B9B18(body, wheel) && body->field_0x54.field_0x8 == 0) {
            Fn8040Vector3 velocityAlong;
            Fn8040Vector3 velocityAcross;
            fn_8040F990(&velocityAlong, &velocityAcross, wheel->field_0xC, *normal);
            Fn8040Vector3 accelerationAlong;
            Fn8040Vector3 accelerationAcross;
            fn_8040F990(&accelerationAlong, &accelerationAcross, *acceleration, *normal);
            fn_804103E8(&wheel->field_0x0, &velocityAlong, &accelerationAlong, param->field_0x2C,
                        dt);
            fn_804103E8(&wheel->field_0x0, &velocityAcross, &accelerationAcross, param->field_0x28,
                        dt);
            wheel->field_0xC = velocityAlong + velocityAcross;
        } else {
            fn_804103E8(&wheel->field_0x0, &wheel->field_0xC, acceleration,
                        param->field_0x30 * body->field_0x54.field_0x14 + param->field_0x2C, dt);
        }
    } else {
        Fn8040Vector3 velocityAcross;
        Fn8040Vector3 velocityAlong;
        fn_8040F990(&velocityAlong, &velocityAcross, wheel->field_0xC,
                    Fn8040Vector3(0.0f, -1.0f, 0.0f));
        Fn8040Vector3 accelerationAcross;
        Fn8040Vector3 accelerationAlong;
        fn_8040F990(&accelerationAlong, &accelerationAcross, *acceleration,
                    Fn8040Vector3(0.0f, -1.0f, 0.0f));
        fn_804103E8(&wheel->field_0x0, &velocityAcross, &accelerationAcross, 3.75f, dt);
        fn_804103E8(&wheel->field_0x0, &velocityAlong, &accelerationAlong, 0.6667f, dt);
        wheel->field_0xC = velocityAcross + velocityAlong;
    }
}

float TVehicleCarMove::fn_801BCE58() {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    float speed = fn_8000A980(m_bodies[0].field_0x34);
    if (speed < param->field_0x1C) {
        float t = speed / param->field_0x1C;
        return 0.033333f *
               (-m_bodies[0].field_0x54.field_0x0 *
                ((1.0f - t) * (param->field_0x10 - param->field_0xC) + param->field_0xC));
    }
    return 0.033333f * (-m_bodies[0].field_0x54.field_0x0 * param->field_0xC);
}

/* The drive step for one frame (behaviour inferred). It takes the body's forward, up and side
 * axes from its rotation, runs the input step fn_801BD55C and stores the velocity in the body's
 * own frame at field_0x6C.field_0x14. Then:
 * - while the previous body's value at field_0x6C.field_0x0 is positive, it turns the yaw by the
 *   steering (field_0x54.field_0x0, scaled by the parameters at 0xC, 0x58 and 0xA8 and by dt),
 *   stores fn_801BCE58's angle and steps both wheels with fn_801BCEF4 under forward * parameter
 *   0x5C * field_0x54.field_0xC + up * parameter 0x34 when field_0x54's byte 6 is set, or under no
 *   acceleration;
 * - otherwise it clears field_0x2A8's flag at 0xC once the sideways speed is below 0.1, takes
 *   each wheel's push from fn_801BD2F4 (the front wheel's in the frame turned by fn_801BCE58's
 *   angle), adds the push of the wheel on the ground to the other one's when only one is on the
 *   ground (fn_801B9B18), and steps the wheels with fn_801BD0C8.
 * In both cases it then updates the speed (negative when moving backwards) and, in state 2 unless
 * field_0x29C is 5, sets field_0x29C: 4 or 3 by the sign of the sideways velocity in the first
 * case; 2 below a speed of -60, 1 above a quarter of the parameter at 0x18 and 6 otherwise in the
 * second. It copies the velocity and the speed to field_0x23C. */
void TVehicleCarMove::fn_801BC90C(float dt) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];

    if (body->field_0x54.field_0x5 != 0) {
        fn_801BA5A8();
    }

    Fn8040Matrix34 rotation = fn_8040B0C0(body->m_rotation.z);
    fn_8040B884(&rotation, body->m_rotation.x);
    fn_8040B848(&rotation, body->m_rotation.y);
    Fn8040Vector3 forward = fn_8040B618(rotation, Fn8040Vector3(0.0f, 0.0f, -1.0f));
    Fn8040Vector3 up = fn_8040B618(rotation, Fn8040Vector3(0.0f, 1.0f, 0.0f));
    Fn8040Vector3 side = fn_8040B618(rotation, Fn8040Vector3(1.0f, 0.0f, 0.0f));
    fn_801BD55C(dt);

    Fn8040Matrix34 inverse = fn_8040B138(-body->m_rotation.y);
    fn_8040B884(&inverse, -body->m_rotation.x);
    fn_8040B80C(&inverse, -body->m_rotation.z);
    body->field_0x6C.field_0x14 = fn_8040B618(inverse, body->field_0x28);

    if (m_bodies[1].field_0x6C.field_0x0 > 0.0f) {
        Fn8040Vector3 acceleration(lbl_805E07A0);
        float turn = -body->field_0x54.field_0x0 * param->field_0xC * param->field_0x58 * dt *
                     param->field_0xA8;
        body->m_rotation.y += turn;
        fn_801BA770();
        field_0x23C.field_0x4 = fn_801BCE58();
        if (body->field_0x54.field_0x6 != 0) {
            acceleration =
                forward * param->field_0x5C * body->field_0x54.field_0xC + up * param->field_0x34;
        }
        fn_801BCEF4(&body->m_wheels[0], &acceleration, &side, dt);
        fn_801BCEF4(&body->m_wheels[1], &acceleration, &side, dt);
        body->field_0x34 = fn_8040CF50(body->field_0x28);
        if (fn_8040CF90(body->field_0x28, forward) < 0.0f) {
            body->field_0x34 *= -1.0f;
        }
        if (body->field_0x6C.field_0x14.x > 0.0f) {
            if (m_bodies[0].field_0x0 == 2 && field_0x29C != 5) {
                field_0x29C = 4;
            }
        } else {
            if (m_bodies[0].field_0x0 == 2 && field_0x29C != 5) {
                field_0x29C = 3;
            }
        }
        field_0x23C.field_0x8 = body->field_0x28;
        field_0x23C.field_0x0 = body->field_0x34;
    } else {
        if (field_0x2A8.field_0xC != 0 && fn_8000A980(body->field_0x6C.field_0x14.x) < 0.1f) {
            field_0x2A8.field_0xC = 0;
        }
        Fn8040Vector3 pushes[2];
        pushes[1] = fn_801BD2F4(&body->m_wheels[1], &rotation);
        /* The result is not used, as in the original (USA (GUPE8P) 0x801BCC60). */
        fn_8000A980(body->field_0x34);
        float steering = fn_801BCE58();
        field_0x23C.field_0x4 = steering;
        Fn8040Matrix34 steered = fn_8001E044(rotation, fn_8040B138(steering));
        pushes[0] = fn_801BD2F4(&body->m_wheels[0], &steered);
        if (!fn_801B9B18(body, &body->m_wheels[1]) && fn_801B9B18(body, &body->m_wheels[0])) {
            AddVector(&pushes[1], pushes[0]);
        } else if (!fn_801B9B18(body, &body->m_wheels[0]) &&
                   fn_801B9B18(body, &body->m_wheels[1])) {
            AddVector(&pushes[0], pushes[1]);
        }
        fn_801BD0C8(&body->m_wheels[0], &pushes[0], &side, dt);
        fn_801BD0C8(&body->m_wheels[1], &pushes[1], &side, dt);
        body->field_0x34 = fn_8040CF50(body->field_0x28);
        if (fn_8040CF90(body->field_0x28, forward) < 0.0f) {
            body->field_0x34 *= -1.0f;
        }
        if (body->field_0x34 < -60.0f) {
            if (m_bodies[0].field_0x0 == 2 && field_0x29C != 5) {
                field_0x29C = 2;
            }
        } else if (body->field_0x34 > param->field_0x18 / 4.0f) {
            if (m_bodies[0].field_0x0 == 2 && field_0x29C != 5) {
                field_0x29C = 1;
            }
        } else {
            if (m_bodies[0].field_0x0 == 2 && field_0x29C != 5) {
                field_0x29C = 6;
            }
        }
        field_0x23C.field_0x8 = body->field_0x28;
        field_0x23C.field_0x0 = body->field_0x34;
    }
}

/* The animation step for one frame (behaviour inferred). It turns the four parts' angles
 * (field_0x8C.field_0x0) by the speed times dt times the parameter at 0x14. For a part row other
 * than 0, it advances the body's motion frame (field_0x3C) once for each of the row's three parts
 * that has a motion with a positive end frame, by the speed divided by the parameter at 0x18,
 * times the parameter at 0x54, and wraps it to that motion's start frame at its end. It counts the
 * timer at field_0x2A4 down and clears field_0x2A0 when it runs out. In state 2, with the timer
 * out and a new value in field_0x29C, it sends the rider (fn_801B67C4) a
 * Player::SetExternalMotionCommand with the car's motions for slot field_0x29C - 1 (values 1 to
 * 6; for value 5 it also restarts the timer at 60), then records the value in field_0x2A0 and
 * clears field_0x29C. When the rider is gone nothing is sent and the timer is not restarted, but
 * the value is still recorded and cleared.
 * Unchecked contracts: m_car must be valid, the part row in range (0 to 2) and the parameter at
 * 0x18 not zero. */
void TVehicleCarMove::fn_801BC484(float dt) {
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];

    for (int i = 0; i < 4; i++) {
        body->field_0x8C.field_0x0[i] += param->field_0x14 * (field_0x23C.field_0x0 * dt);
    }

    if (body->field_0x38 != 0) {
        for (int i = 0; i < 3; i++) {
            if (m_car->m_models.m_parts[body->field_0x38][i].m_motion != 0) {
                MotionRange range;
                fn_80415D40(m_car->m_models.m_parts[body->field_0x38][i].m_motion, 0, &range);
                if (range.endFrame > 0.0f) {
                    body->field_0x3C +=
                        param->field_0x54 * (field_0x23C.field_0x0 / param->field_0x18);
                    if (body->field_0x3C >= range.endFrame) {
                        body->field_0x3C = range.startFrame;
                    }
                }
            }
        }
    }

    if (field_0x2A4 != 0) {
        field_0x2A4--;
        if (field_0x2A4 == 0) {
            field_0x2A0 = 0;
        }
    }

    if (m_bodies[0].field_0x0 == 2 && field_0x2A4 == 0 && field_0x29C != field_0x2A0) {
        boost::shared_ptr<CharInfo> rider = m_car->fn_801B67C4().lock();
        switch (field_0x29C) {
        case 1:
            if (rider) {
                rider->fn_801DC980(new Player::SetExternalMotionCommand(
                    *UnkCarResources::Instance()->fn_801B982C(m_index, 0), 0.0f, 4));
            }
            break;
        case 2:
            if (rider) {
                rider->fn_801DC980(new Player::SetExternalMotionCommand(
                    *UnkCarResources::Instance()->fn_801B982C(m_index, 1), 0.0f, 4));
            }
            break;
        case 3:
            if (rider) {
                rider->fn_801DC980(new Player::SetExternalMotionCommand(
                    *UnkCarResources::Instance()->fn_801B982C(m_index, 2), 0.0f, 4));
            }
            break;
        case 4:
            if (rider) {
                rider->fn_801DC980(new Player::SetExternalMotionCommand(
                    *UnkCarResources::Instance()->fn_801B982C(m_index, 3), 0.0f, 4));
            }
            break;
        case 5:
            if (rider) {
                field_0x2A4 = 60;
                rider->fn_801DC980(new Player::SetExternalMotionCommand(
                    *UnkCarResources::Instance()->fn_801B982C(m_index, 4), 0.0f, 4));
            }
            break;
        case 6:
            if (rider) {
                rider->fn_801DC980(new Player::SetExternalMotionCommand(
                    *UnkCarResources::Instance()->fn_801B982C(m_index, 5), 0.0f, 4));
            }
            break;
        }
        field_0x2A0 = field_0x29C;
        field_0x29C = 0;
    }
}

void TVehicleCarMove::fn_801BC3F8() {
    UnkSegment_80020A20 segment;
    segment.start = m_bodies[1].m_position;
    segment.end = m_bodies[0].m_position;
    if (fn_801BFB70(&segment)) {
        field_0x280->fn_801B4CF4();
        field_0x280->fn_801B4D60();
        fn_801BA854(0x203, 10, 1.0f, 1.0f, 1.0f);
        m_car->fn_801B5FA4();
    }
}

void TVehicleCarMove::fn_801BC284() {
    for (int i = 0; i <= 3; i++) {
        field_0x2C4[i] = boost::shared_ptr<CollisionEffect>(new CollisionEffect);
    }
}

/* Clips motion so that sphere, moved by it, stops where it touches other, then moves sphere by the
 * clipped motion (behaviour inferred; see fn_800245C8). */
void TVehicleCarMove::fn_801BBFB0(UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                                  const UnkSphere_80021C04 *other) {
    float radius = sphere->m_radius + other->m_radius;
    Fn8040Vector3 offset(sphere->m_center - other->m_center);
    RwV3d collisionMotion = ToRwV3d(*motion);
    RwV3d collisionOffset = ToRwV3d(offset);
    fn_800245C8(&collisionOffset, &collisionMotion, 0, radius);
    *motion = fn_800169F8(&collisionMotion);
    AddVector(&sphere->m_center, *motion);
}

void TVehicleCarMove::fn_801BC0E0(UnkCarMoveWheel_801BF774 *wheel, Fn8040Vector3 *position,
                                  float dt) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    Fn8040Vector3 movement = wheel->field_0x0 - *position;
    if (fn_801B9B18(&m_bodies[0], wheel)) {
        float along = fn_8040CF90(movement, wheel->field_0x18);
        SubtractVector(&movement, wheel->field_0x18 * along);
        AddVector(&movement, wheel->field_0x18 * param->field_0x38 * dt);
    } else {
        movement.y += param->field_0x38 * dt;
    }

    Fn8040Vector3 hitPoint;
    fn_801B9BAC(&hitPoint, &wheel->field_0x18, m_car, position, &movement, &wheel->field_0x24, 0,
                param->field_0x90);
    if (fn_8040CF50(movement) != 0.0f) {
        fn_8040F990(&wheel->field_0xC, 0, wheel->field_0xC, fn_8040CEE8(movement));
    }
}

void TVehicleCarMove::fn_801BC224(RpClump *clump) {
    if (m_bodies[0].field_0x40 != m_bodies[1].field_0x40) {
        if (m_bodies[0].field_0x40 & 1) {
            fn_80038FC0(clump);
        } else {
            fn_80038F94(clump);
            fn_801BA618(m_bodies[0].field_0x54.field_0x8);
        }
    }
}

/* The body's step for one frame (behaviour inferred). It sweeps the wheel in the direction of
 * travel (the front one when the speed is positive) from its previous position towards its target
 * (fn_801BC0E0), clips the other wheel's move against it (fn_801BBFB0) and sweeps that one too. The
 * line between the two wheels gives the yaw and pitch, and the ground normals of the wheels on the
 * ground (fn_801B9B18), or the body's up vector when neither is, give the roll, which is eased
 * back to level in the air. From these it rebuilds the rotation, the up vector, the position (the
 * wheels' midpoint raised by the parameter at 0x90 along the up vector) and, for a step longer
 * than 0, the velocity, the speed (negative when moving backwards) and the wheels' velocities. It
 * then eases the parts' angles (0x8C) towards the body's, leans the body into the turn, updates
 * each wheel's time in the air and sets field_0x23C's flag on landing after at least
 * lbl_805E8588 seconds. While that flag is set and neither wheel is on the ground, it passes -5 to
 * the car's fn_801B6510 (as the attack callback fn_801BB5F4 passes the negated damage), restarts
 * the body's timer at 0x40 at 60, plays sound 0x202F and clamps the car's fn_801B64F8 value at 0.
 * The pitch that fn_8003B8F4 returns is not used. */
void TVehicleCarMove::fn_801BB834(float dt) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    UnkCarMoveBody_801BF70C *previous = &m_bodies[1];

    if (body->field_0x40 != 0) {
        body->field_0x40--;
    }

    float radius;
    if (param->field_0x90 > param->field_0x94) {
        radius = param->field_0x94 - lbl_805E8594;
    } else {
        radius = param->field_0x90;
    }

    Fn8040Vector3 wheelPositions[2];
    if (body->field_0x34 > 0.0f) {
        wheelPositions[0] = previous->m_wheels[0].field_0x0;
        fn_801BC0E0(&body->m_wheels[0], &wheelPositions[0], dt);
        UnkSphere_80021C04 frontSphere(&wheelPositions[0], radius);
        UnkSphere_80021C04 rearSphere(&previous->m_wheels[1].field_0x0, radius);
        Fn8040Vector3 motion = body->m_wheels[1].field_0x0 - previous->m_wheels[1].field_0x0;
        fn_801BBFB0(&rearSphere, &motion, &frontSphere);
        body->m_wheels[1].field_0x0 = rearSphere.m_center;
        wheelPositions[1] = previous->m_wheels[1].field_0x0;
        fn_801BC0E0(&body->m_wheels[1], &wheelPositions[1], dt);
    } else {
        wheelPositions[1] = previous->m_wheels[1].field_0x0;
        fn_801BC0E0(&body->m_wheels[1], &wheelPositions[1], dt);
        UnkSphere_80021C04 rearSphere(&wheelPositions[1], radius);
        UnkSphere_80021C04 frontSphere(&previous->m_wheels[0].field_0x0, radius);
        Fn8040Vector3 motion = body->m_wheels[0].field_0x0 - previous->m_wheels[0].field_0x0;
        fn_801BBFB0(&frontSphere, &motion, &rearSphere);
        body->m_wheels[0].field_0x0 = frontSphere.m_center;
        wheelPositions[0] = previous->m_wheels[0].field_0x0;
        fn_801BC0E0(&body->m_wheels[0], &wheelPositions[0], dt);
    }

    UnkRotation3 angles(0.0f, 0.0f, 0.0f);
    Fn8040Vector3 axis = wheelPositions[0] - wheelPositions[1];
    fn_8003B9E8(&fn_80016284(axis), &angles.x, &angles.y);

    Fn8040Vector3 up(lbl_805E07A0);
    if (fn_801B9B18(body, &body->m_wheels[0]) || fn_801B9B18(body, &body->m_wheels[1])) {
        if (fn_801B9B18(body, &body->m_wheels[0])) {
            AddVector(&up, body->m_wheels[0].field_0x18);
        } else if (fn_801B9B18(body, &body->m_wheels[1])) {
            AddVector(&up, body->m_wheels[1].field_0x18);
        }
        fn_8040CE74(&up);
    } else {
        up = body->field_0x1C;
    }

    Fn8040Matrix34 inverse = fn_8040B1B0(-angles.x);
    fn_8040B848(&inverse, -angles.y);
    up = fn_8040B618(inverse, up);
    float pitch;
    fn_8003B8F4(&up, &pitch, &angles.z);
    if (!fn_801B9B18(body, &body->m_wheels[0]) && !fn_801B9B18(body, &body->m_wheels[1])) {
        angles.z = fn_8004924C(0.0f, angles.z, 16.0f, 1.0f);
    }

    Fn8040Matrix34 rotation = fn_8040B138(angles.y);
    fn_8040B884(&rotation, angles.x);
    fn_8040B80C(&rotation, angles.z);
    fn_800493C4(&body->m_rotation, &rotation);
    body->field_0x1C = fn_8040B618(rotation, Fn8040Vector3(0.0f, 1.0f, 0.0f));
    Fn8040Vector3 forward = fn_8040B618(rotation, Fn8040Vector3(0.0f, 0.0f, -1.0f));
    body->m_position = (wheelPositions[0] + wheelPositions[1]) * 0.5f;
    AddVector(&body->m_position, fn_80016284(body->field_0x1C) * param->field_0x90);
    fn_801BA770();

    if (dt != 0.0f) {
        body->field_0x28 = (body->m_position - previous->m_position) * (1.0f / dt);
        body->field_0x34 = fn_8040CF50(body->field_0x28);
        if (fn_8040CF90(body->field_0x28, forward) < 0.0f) {
            body->field_0x34 *= -1.0f;
        }
        body->m_wheels[0].field_0xC =
            (body->m_wheels[0].field_0xC +
             (body->m_wheels[0].field_0x0 - previous->m_wheels[0].field_0x0) * (1.0f / dt)) *
            0.5f;
        body->m_wheels[1].field_0xC =
            (body->m_wheels[1].field_0xC +
             (body->m_wheels[1].field_0x0 - previous->m_wheels[1].field_0x0) * (1.0f / dt)) *
            0.5f;
    }

    body->field_0x8C.field_0x10 = body->m_position;
    body->field_0x8C.field_0x1C.x =
        fn_8004924C(body->field_0x8C.field_0x1C.x, body->m_rotation.x, 2.0f, 1.0f);
    body->field_0x8C.field_0x1C.y = body->m_rotation.y;
    body->field_0x8C.field_0x1C.z =
        fn_8004924C(body->field_0x8C.field_0x1C.z, body->m_rotation.z, 2.0f, 1.0f);

    float turn = WrapAngle(body->m_rotation.y - previous->m_rotation.y);
    float lean = param->field_0x98 * turn;
    if (previous->field_0x6C.field_0x0 > 0.0f) {
        float extra = body->field_0x6C.field_0x14.x * param->field_0x9C;
        lean += extra;
    }
    if (lean < -param->field_0xA0) {
        lean = -param->field_0xA0;
    } else if (lean > param->field_0xA0) {
        lean = param->field_0xA0;
    }
    body->field_0x48 = fn_8004924C(lean, body->field_0x48, 16.0f, 1.0f);

    for (int i = 0; i <= 1; i++) {
        if (body->m_wheels[i].field_0x24.Test(0)) {
            if (body->m_wheels[i].field_0x30 >= lbl_805E8588) {
                field_0x23C.field_0x14 = 1;
                body->m_wheels[i].field_0x28 = previous->m_wheels[i].field_0xC.y * lbl_805E8578;
                if (body->m_wheels[i].field_0x28 < -lbl_805E857C) {
                    body->m_wheels[i].field_0x28 = -lbl_805E857C;
                }
            }
            body->m_wheels[i].field_0x30 = 0.0f;
        } else {
            body->m_wheels[i].field_0x30 += dt;
        }
    }

    if (field_0x23C.field_0x14 != 0 && !fn_801B9B18(body, &body->m_wheels[0]) &&
        !fn_801B9B18(body, &body->m_wheels[1])) {
        m_car->fn_801B6510(-5.0f);
        body->field_0x40 = 60;
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x202F, 0, 0);
        if (m_car->fn_801B64F8() < 0.0f) {
            m_car->fn_801B6504(0.0f);
        }
    }
}

/* Not matching: two float registers are swapped in the loop. The original gives f3 to the wheel's
 * value at 0x2C and f2 to the constant lbl_805E8580; this build gives them the other way round
 * (3 of the 57 instruction words differ in USA (GUPE8P) with the original compiler; every
 * relocation matches). Writing next in other forms and other declaration orders did not swap
 * them. */
void TVehicleCarMove::fn_801BB750() {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    for (int i = 0; i < 2; i++) {
        float current = body->m_wheels[i].field_0x28;
        float next =
            (current - body->m_wheels[i].field_0x2C) * lbl_805E8580 + -current * lbl_805E8584;
        body->m_wheels[i].field_0x2C = current;
        body->m_wheels[i].field_0x28 = next;
    }
    body->field_0x4C = 0.5f * (body->m_wheels[0].field_0x28 + body->m_wheels[1].field_0x28);

    Fn8040Vector3 direction(0.0f, body->m_wheels[0].field_0x28 - body->m_wheels[1].field_0x28,
                            2.0f * -param->field_0x94);
    UnkRotation3 angles(0.0f, 0.0f, 0.0f);
    fn_8003B9E8(&direction, &angles.x, &angles.y);
    body->field_0x44 = angles.x;
}

/* Not matching: the original loads m_index and the body's state (field_0x0) among the
 * instructions that build the parameter record's address and sets damage to 0 after them; this
 * build sets damage first and loads both later (6 of the 46 instruction words differ in USA
 * (GUPE8P), as in fn_801BA618; every relocation matches).
 * Standard rewrites of the record pointer, the order of the declarations and the test did not
 * change it. */
int TVehicleCarMove::fn_801BB698() {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    int damage = 0;
    if (m_bodies[0].field_0x0 == 2) {
        damage =
            param->field_0x4 * (2.0f * fn_8000A980(m_bodies[0].field_0x34)) / param->field_0x18;
        if (fn_8000A980(m_bodies[0].field_0x34) > 0.2f * lbl_805E858C) {
            damage++;
        }
    }
    return damage;
}

void TVehicleCarMove::fn_801BB5F4(AttackCallbackParam &param) {
    if (m_bodies[0].field_0x40 == 0) {
        m_car->fn_801B6510(-param.field_0x50);
        if (m_car->fn_801B64F8() > 0.0f) {
            param.field_0x54 = 1;
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x202F, 0, 0);
        } else {
            param.field_0x54 = 3;
            m_car->fn_801B6504(0.0f);
        }
        m_bodies[0].field_0x40 = 60;
    } else {
        param.field_0x54 = 5;
    }
}

void TVehicleCarMove::fn_801BB554(AttackCallbackParam &param) {
    if (!param.field_0x8.expired()) {
        if (field_0x2E4.fn_803553E8(param.field_0x8)) {
            param.field_0x30 = 1;
        }
        field_0x2E4.fn_803552DC(param.field_0x8);
        if (param.field_0x30) {
            return;
        }
    }
    field_0x23C.field_0x18 = fn_801BB698();
    param.field_0x50 = field_0x23C.field_0x18;
}

void TVehicleCarMove::fn_801BB4B8(AttackCallbackParam &param) {
    field_0x23C.field_0x1C = 1;
    switch (param.field_0x54) {
    case 1:
        m_car->fn_801B6510(-field_0x23C.field_0x18);
        if (m_car->fn_801B64F8() < 0.0f) {
            m_car->fn_801B6504(0.0f);
        }
        field_0x23C.field_0x1C = 0;
        break;
    default:
        field_0x23C.field_0x1C = 1;
        break;
    }
}

void TVehicleCarMove::fn_801BB3F0(float dt) {
    fn_801BB750();
    UnkCarMoveBody_801BF70C *body = &m_bodies[0];
    if (body->m_wheels[0].field_0x24.Test(0) && body->m_wheels[1].field_0x24.Test(0) &&
        !fn_801B9B18(body, &body->m_wheels[0]) && !fn_801B9B18(body, &body->m_wheels[1])) {
        body->field_0x50 += dt;
        if (body->field_0x50 >= lbl_805E8590) {
            m_car->fn_801B6504(0.0f);
        }
    }
}

void TVehicleCarMove::fn_801BB3A8() {
    m_bodies[1] = m_bodies[0];
    field_0x2E4.fn_80355260(1);
    field_0x2E4.fn_8035511C();
}

/* The end-of-update step (behaviour inferred). For the first two updates (field_0x0 below 2) it
 * clears the body's velocity. In state 2 unless field_0x29C is 5, it sets field_0x29C to 5 when
 * the speed has dropped by more than 100 since the previous body. It picks the part row from the
 * car's health (fn_801B64F8) in thirds of the parameter at 0x8: row 0 from two thirds up, 1 from
 * one third and 2 below. Then it probes one corner per frame, chosen by the frame counter of
 * lbl_8057D6A0: the four corners at the parameter's vector at 0x84 with x and z mirrored, or for
 * type 3 the two points at x 0 with z mirrored. It places the corner the vector's y below the
 * body, probes from the corner raised back along the body's up vector to one unit below it
 * (fn_801B995C) and records the result in field_0x2A8. The corner's collision effect, if there is
 * one, plays at the hit point when there was a hit and the speed is above lbl_805E858C; otherwise
 * it is stopped (fn_803444BC).
 * Unchecked contracts: m_car must be valid and the parameter at 0x8 not zero. The health is
 * truncated to whole thirds; a health below minus a third of the parameter at 0x8 would give a
 * row above 2, which fn_801BC484 uses as an index (this file only stores values from 0 to the
 * maximum: fn_801B6504 with 0 or the maximum, fn_801B6510, which clamps). */
void TVehicleCarMove::fn_801BB01C() {
    if (field_0x0 < 2) {
        m_bodies[0].field_0x28 = Fn8040Vector3(0.0f, 0.0f, 0.0f);
    }
    if (fn_8000A980(m_bodies[1].field_0x34) - fn_8000A980(m_bodies[0].field_0x34) > 100.0f &&
        m_bodies[0].field_0x0 == 2 && field_0x29C != 5) {
        field_0x29C = 5;
    }

    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    int thirds = m_car->fn_801B64F8() / param->field_0x8 / (1.0f / 3.0f);
    if (thirds >= 3) {
        thirds = 2;
    }
    m_bodies[0].field_0x38 = 2 - thirds;

    int slot;
    Fn8040Vector3 offset;
    if (m_index == 3) {
        slot = lbl_8057D6A0.field_0x90 & 1;
        switch (slot) {
        case 0:
            offset.x = 0.0f;
            offset.y = -param->field_0x84->y;
            offset.z = -param->field_0x84->z;
            break;
        case 1:
            offset.x = 0.0f;
            offset.y = -param->field_0x84->y;
            offset.z = param->field_0x84->z;
            break;
        }
    } else {
        slot = lbl_8057D6A0.field_0x90 & 3;
        switch (slot) {
        case 0:
            offset.x = -param->field_0x84->x;
            offset.y = -param->field_0x84->y;
            offset.z = -param->field_0x84->z;
            break;
        case 1:
            offset.x = param->field_0x84->x;
            offset.y = -param->field_0x84->y;
            offset.z = -param->field_0x84->z;
            break;
        case 2:
            offset.x = -param->field_0x84->x;
            offset.y = -param->field_0x84->y;
            offset.z = param->field_0x84->z;
            break;
        case 3:
            offset.x = param->field_0x84->x;
            offset.y = -param->field_0x84->y;
            offset.z = param->field_0x84->z;
            break;
        }
    }

    Fn8040Matrix34 matrix = fn_8040B034(m_bodies[0].m_position);
    fn_8040B80C(&matrix, m_bodies[0].m_rotation.z);
    fn_8040B884(&matrix, m_bodies[0].m_rotation.x);
    fn_8040B848(&matrix, m_bodies[0].m_rotation.y);
    Fn8040Vector3 point = fn_8040B67C(matrix, offset);
    UnkSegment_80020A20 segment(point + m_bodies[0].field_0x1C * param->field_0x84->y,
                                point - Fn8040Vector3(0.0f, 1.0f, 0.0f));
    /* fn_801B995C writes kind whenever it returns true (see its declaration). */
    u32 kind;
    field_0x2A8.field_0xE = fn_801B995C(segment, &field_0x2A8.field_0x10, &kind);
    if (field_0x2C4[slot]) {
        if (field_0x2A8.field_0xE && fn_8000A980(m_bodies[0].field_0x34) > lbl_805E858C) {
            field_0x2C4[slot]->fn_803444E0(&field_0x2A8.field_0x10, &m_bodies[0].field_0x1C, 0,
                                           kind);
        } else {
            field_0x2C4[slot]->fn_803444BC();
        }
    }
}

void TVehicleCarMove::fn_801BABF8(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    if (position != 0) {
        m_bodies[0].m_position = *position;
        m_bodies[0].field_0x8C.field_0x10 = *position;
    }
    if (rotation != 0) {
        m_bodies[0].m_rotation.x = rotation->x;
        m_bodies[0].m_rotation.y = rotation->y;
        m_bodies[0].m_rotation.z = rotation->z;
        m_bodies[0].field_0x8C.field_0x1C.x = rotation->x;
        m_bodies[0].field_0x8C.field_0x1C.y = rotation->y;
        m_bodies[0].field_0x8C.field_0x1C.z = rotation->z;
    }

    m_bodies[0].field_0x38 = 0;
    m_bodies[0].field_0x34 = 0.0f;
    m_bodies[0].field_0x28 = lbl_805E07A0;
    m_bodies[0].field_0x1C.x = 0.0f;
    m_bodies[0].field_0x1C.y = 1.0f;
    m_bodies[0].field_0x1C.z = 0.0f;
    m_bodies[0].field_0x48 = 0.0f;
    m_bodies[0].field_0x44 = 0.0f;
    m_bodies[0].field_0x50 = 0.0f;
    for (int i = 0; i <= 1; i++) {
        m_bodies[0].m_wheels[i].field_0x18 = Fn8040Vector3(0.0f, 1.0f, 0.0f);
        m_bodies[0].m_wheels[i].field_0xC = lbl_805E07A0;
        m_bodies[0].m_wheels[i].field_0x28 = 0.0f;
        m_bodies[0].m_wheels[i].field_0x2C = 0.0f;
        m_bodies[0].m_wheels[i].field_0x30 = 0.0f;
        m_bodies[0].m_wheels[i].field_0x24.Clear();
    }
    m_bodies[1] = m_bodies[0];

    fn_801BA770();
    fn_801BA618(0);
    field_0x0 = 0;
    m_car->fn_801B6570(param->field_0x8);
    m_car->fn_801B6504(param->field_0x8);
    field_0x2A8.field_0xE = 0;
    field_0x2A8.field_0xC = 0;
}

void TVehicleCarMove::fn_801BAA4C() {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    boost::weak_ptr<CharInfo> owner(boost::static_pointer_cast<CharInfo>(m_car->GetSelf().lock()));
    Fn8040Vector3 size(*param->field_0x84);
    Fn8040Vector3 center;
    center.x = center.z = 0.0f;
    center.y = size.y;
    size.x *= param->field_0x7C;
    size.z *= param->field_0x7C;
    field_0x270 = fn_800C7C34(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(owner), size, 0,
                              2, 0, &center, &lbl_805E07B8, 0);
    m_car->fn_801B63D4(field_0x270);
    field_0x280 = new UnkVehicleAttack_801B4EBC;
    field_0x280->fn_801B4DD0(m_car);
    fn_801BA854(0x203, 10, 1.0f, 1.0f, 1.0f);
}

void TVehicleCarMove::fn_801BA854(int flags, int arg4, float scaleX, float scaleY, float scaleZ) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    boost::weak_ptr<CharInfo> owner(boost::static_pointer_cast<CharInfo>(m_car->GetSelf().lock()));
    Fn8040Vector3 size(*param->field_0x84);
    Fn8040Vector3 center;
    center.x = center.z = 0.0f;
    center.y = param->field_0x84->y;
    size.x *= scaleX;
    size.y *= scaleY;
    size.z *= scaleZ;
    field_0x278 = fn_800C7C34(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(owner), size,
                              flags, arg4, 0, &center, &lbl_805E07B8, 0);
    m_car->fn_801B6470(field_0x278);
}

void TVehicleCarMove::fn_801BA770() {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];
    Fn8040Matrix34 matrix = fn_8040B034(m_bodies[0].m_position);
    fn_8040B80C(&matrix, m_bodies[0].m_rotation.z);
    fn_8040B884(&matrix, m_bodies[0].m_rotation.x);
    fn_8040B848(&matrix, m_bodies[0].m_rotation.y);
    m_bodies[0].m_wheels[0].field_0x0 =
        fn_8040B67C(matrix, Fn8040Vector3(0.0f, param->field_0x90, -param->field_0x94));
    m_bodies[0].m_wheels[1].field_0x0 =
        fn_8040B67C(matrix, Fn8040Vector3(0.0f, param->field_0x90, param->field_0x94));
}

/* Not matching: the original loads m_index before the table's address and multiplies it before
 * the address's low half is added; this build does both after (6 of the 39 instruction words
 * differ in USA (GUPE8P); every relocation matches). fn_801BA618 and fn_801BB698 have the same
 * scheduling. A pointer or reference to the record, direct indexing, an index local and other
 * declaration orders give the same order. */
RwFrame *TVehicleCarMove::fn_801BA6D4(int part) {
    const VehicleCarTypeData &data = lbl_804CDAF8[m_index];
    RpClump *clump;
    if (data.field_0xF8[part].field_0x0) {
        clump = m_car->m_models.m_body[data.field_0xF8[part].field_0x4].m_clump;
    } else {
        clump = m_car->m_models.m_parts[m_bodies[0].field_0x38][data.field_0xF8[part].field_0x4]
                    .m_clump;
    }
    if (clump != 0) {
        return fn_80038E84(reinterpret_cast<RwFrame *>(clump->object.parent),
                           data.field_0xF8[part].field_0x8);
    }
    return 0;
}

/* Not matching: the original loads m_index before the table's address; this build loads it after
 * (6 of the 47 instruction words differ in USA (GUPE8P); every relocation matches), as in
 * fn_801BA6D4. */
void TVehicleCarMove::fn_801BA618(u8 arg) {
    const VehicleCarTypeData &data = lbl_804CDAF8[m_index];
    RpClump *clump;
    if (data.field_0xF8[10].field_0x0) {
        clump = m_car->m_models.m_body[data.field_0xF8[10].field_0x4].m_clump;
    } else {
        clump =
            m_car->m_models.m_parts[m_bodies[0].field_0x38][data.field_0xF8[10].field_0x4].m_clump;
    }
    if (clump != 0) {
        RwFrame *frame = fn_801BA6D4(10);
        if (frame != 0) {
            if (arg) {
                fn_80038F2C(clump, frame, 0);
            } else {
                fn_80038F60(clump, frame, 0);
            }
        }
    }
}

void TVehicleCarMove::fn_801BA5A8() {
    m_car->fn_801B6030(0);
    fn_801BEE58(1, 0);
    field_0x280->fn_801B4CF4();
    field_0x280->fn_801B4D60();
    fn_801BA854(0x203, 10, 1.0f, 1.0f, 1.0f);
}

int TVehicleCarMove::fn_801BA558(int type) {
    switch (type) {
    case 1:
        return 0;
    case 2:
        return 1;
    case 3:
        return 2;
    case 4:
        return 3;
    }
    return 0;
}

static bool IsProbeTarget(const UnkProbeFilterRecord *record) {
    const UnkProbeContext_801B9ADC *context =
        static_cast<const UnkProbeContext_801B9ADC *>(record->context);
    u32 mask = context->mask;

    if (record->target != 0) {
        if (record->target == context->ignored2.get()) {
            return false;
        }
        if (record->target == context->ignored1.get()) {
            return false;
        }
        if (record->flags & 0x200000) {
            return false;
        }
    }
    return (record->flags & mask) != 0;
}

/* The car's version of the vehicles' sphere sweep fn_801BFFD8 (Game/fn_801BFB70.cpp; behaviour
 * inferred, as there): it moves a sphere of the given radius from position along movement, pass
 * after pass, and handles each hit of a pass as that function does, with these differences:
 * - a hit whose range's word at 0x14 is 1 (the test first calls fn_800F8E88, which compares the
 *   same word with -1) and whose object is a CharaColliBaseCharInfo of a live character of type
 *   0x27 (CharInfo word 0x50) with an attack collider (fn_8005AFC0) is skipped, after
 *   vehicle->fn_801B6504(0.0f);
 * - when ground is not null, a hit whose vector at 0x20 has dot products of at least 0.5 with
 *   (0, 1, 0) and with *ground (within 60 degrees of both, for unit vectors) adds that vector to a
 *   sum and stores the hit point in *hitPoint when hitPoint is not null; any other hit marks the
 *   sweep as steep;
 * - the hit vector at 0xC is not copied, and maxHits counts passes, not hits;
 * - at the end it sets flag 0 when a hit counted as ground, and then stores the sum, normalised,
 *   in *ground; it sets flag 2 when the sweep was steep. It clears neither flag (fn_801B9BAC
 *   does).
 * It stores the sphere's final centre in position and returns whether any pass hit something.
 *
 * Unchecked contracts: position, movement and flags must be valid; ground, hitPoint and hitOwner
 * may be null. vehicle is tested before fn_801B6350, fn_801B6380 and fn_801B6348 but not before
 * fn_801B6504, so a skipped hit with a null vehicle would call it through a null pointer; the only
 * caller, fn_801B9BAC, passes the car's vehicle. As in fn_801BFFD8, the cast of a live hit object
 * to CharaColliBaseCharInfo in the owner lookup is not tested.
 *
 * Not matching: the original calls the out-of-line copy of CollisionResult::fn_800F8E88
 * (0x800F8E88, as ContainerBehavior::ProbeGround does); this build expands the inline function,
 * which changes the instructions of that test and renumbers the non-volatile registers r24-r31
 * across the function. With fn_800F8E88 declared out of line, the function has the original
 * 531 words but r30 and r31 still trade places in 12 of them. */
static bool fn_801B9CA8(TVehicleBase *vehicle, u32 mask, Fn8040Vector3 *position,
                        Fn8040Vector3 *movement, bool slide, boost::weak_ptr<CharInfo> *hitOwner,
                        int maxHits, UnkBitFlags_80014E04 *flags, float radius,
                        Fn8040Vector3 *ground, Fn8040Vector3 *hitPoint) {
    UnkWorld_80020D40 *world = ProbeWorldSingleton::Instance();
    UnkProbeHit_8001E9BC *probeHit;
    CollisionResultList *hits;
    CollisionResultList *previousHits = 0;
    UnkSphere_80021C04 sphere(position, radius);
    Fn8040Vector3 motion(*movement);
    Fn8040Vector3 groundSum(lbl_805E07A0);
    bool groundFound = false;
    bool steep = false;
    UnkProbeContext_801B9ADC context;

    context.mask = mask;
    context.vehicle = vehicle;
    if (vehicle != 0) {
        context.ignored1 = vehicle->fn_801B6350();
        context.ignored2 = vehicle->fn_801B6380();
    }

    void *predicateContext = &context;
    bool hit = false;
    bool again;
    do {
        again = false;
        Fn8040Vector3 start(motion);

        hits = fn_80021934(world, &sphere, &motion, 3, 1, previousHits, IsProbeTarget,
                           predicateContext, false);
        AddVector(&sphere.m_center, motion);
        if (hitOwner != 0) {
            hitOwner->reset();
        }

        if (hits != 0) {
            hit = true;
            Fn8040Vector3 remaining = start - motion;
            Fn8040Vector3 push(0.0f, 0.0f, 0.0f);
            float pushCount = 0.0f;

            for (UnkProbeIterator_80027374 iterator = hits->fn_8001EE04();
                 iterator != hits->fn_8001EDEC(); fn_80027374(&iterator, 0)) {
                CollisionResult *node = *iterator;
                probeHit = node->hit;

                if (!node->fn_800F8E88() && node->field_0xC->field_0x14 == 1) {
                    boost::weak_ptr<CharaColliBase> target(fn_800587A0(&node->target));
                    boost::shared_ptr<CharaColliBase> colli(target.lock());

                    if (colli) {
                        CharaColliBaseCharInfo *info =
                            dynamic_cast<CharaColliBaseCharInfo *>(colli.get());

                        if (info != 0) {
                            boost::weak_ptr<CharInfo> ownerRef(fn_800586EC(info));
                            boost::shared_ptr<CharInfo> owner(ownerRef.lock());

                            if (owner && owner->field_0x50 == 0x27) {
                                boost::weak_ptr<CharaColliAttack> attackRef(fn_8005AFC0(info));
                                boost::shared_ptr<CharaColliAttack> attack(attackRef.lock());

                                if (attack) {
                                    vehicle->fn_801B6504(0.0f);
                                    continue;
                                }
                            }
                        }
                    }
                }

                Fn8040Vector3 normal(*fn_800266D4(probeHit));

                if (ground != 0) {
                    if (fn_8040CF90(normal, Fn8040Vector3(0.0f, 1.0f, 0.0f)) >= 0.5f &&
                        fn_8040CF90(normal, *ground) >= 0.5f) {
                        groundFound = true;
                        AddVector(&groundSum, normal);
                        if (hitPoint != 0) {
                            *hitPoint = *fn_8001E9BC(probeHit);
                        }
                    } else {
                        steep = true;
                    }
                }

                float remainingAlong = fn_8040CF90(normal, remaining);
                if (remainingAlong <= 0.0f) {
                    SubtractVector(&remaining, fn_80093230(&normal, remainingAlong));
                }

                if (fn_8040CF90(normal, *movement) <= 0.0f) {
                    Fn8040Vector3 along;
                    Fn8040Vector3 across;

                    fn_8040F990(&along, &across, *movement, normal);
                    if (vehicle != 0) {
                        vehicle->fn_801B6348(node);
                    }
                    if (fn_8040CF90(across, *movement) <= 0.0f) {
                        fn_8040CE60(movement);
                    } else if (slide) {
                        float cosine = fn_8040CF90(fn_8040CEE8(*movement), fn_8040CEE8(along));
                        float halfCosine = 0.5f * cosine;
                        Fn8040Vector3 bounce = fn_80016284(along) * (1.0f + halfCosine);

                        AddVector(movement, bounce);
                    } else {
                        *movement = across;
                    }
                }

                AddVector(&sphere.m_center, normal * s_hitSeparation);
                if (fn_80099080(probeHit) == 1) {
                    Fn8040Vector3 offset = sphere.m_center - *fn_8001E9BC(probeHit);
                    float offsetAlong = fn_8040CF90(offset, normal);

                    if (offsetAlong >= 0.0f &&
                        fn_8040CF2C(offset) < sphere.m_radius * sphere.m_radius) {
                        Fn8040Vector3 depth = normal * (sphere.m_radius - offsetAlong);

                        AddVector(&sphere.m_center, depth);
                        AddVector(&push, depth);
                        pushCount += 1.0f;
                    }
                }

                boost::shared_ptr<CharaColliBase> colli = fn_800587A0(&node->target).lock();
                boost::weak_ptr<CharInfo> owner;
                if (colli) {
                    boost::shared_ptr<CharaColliBaseCharInfo> info =
                        boost::dynamic_pointer_cast<CharaColliBaseCharInfo>(colli);

                    owner = fn_800586EC(info.get());
                }
                if (hitOwner != 0) {
                    *hitOwner = owner;
                }
            }

            if (pushCount > 1.0f) {
                Fn8040Vector3 excess = push * (1.0f / pushCount);

                SubtractVector(&sphere.m_center, excess);
            }
            if (fn_8040CF2C(remaining) > 0.001f) {
                again = true;
                motion = remaining;
            }
            if (previousHits != 0) {
                delete previousHits;
            }
            previousHits = hits;
            hits = 0;
        }
        maxHits--;
    } while (again && maxHits > 0);

    if (hits != 0) {
        delete hits;
    }
    if (previousHits != 0) {
        delete previousHits;
    }
    *position = sphere.m_center;
    if (groundFound) {
        flags->Set(0);
        if (ground != 0) {
            *ground = fn_8040CEE8(groundSum);
        }
    }
    if (steep) {
        flags->Set(2);
    }
    return hit;
}

bool TVehicleCarMove::fn_801B9BAC(Fn8040Vector3 *hitPoint, Fn8040Vector3 *ground,
                                  TVehicleBase *vehicle, Fn8040Vector3 *position,
                                  Fn8040Vector3 *movement, UnkBitFlags_80014E04 *flags,
                                  const Fn8040Vector3 *defaultGround, float radius) {
    boost::weak_ptr<CharInfo> hitOwner;
    flags->Reset(0);
    flags->Reset(2);
    if (defaultGround != 0) {
        *ground = *defaultGround;
    } else {
        *ground = Fn8040Vector3(0.0f, 1.0f, 0.0f);
    }
    return fn_801B9CA8(vehicle, 0x1A93, position, movement, flags->Test(1), &hitOwner, 5, flags,
                       radius, ground, hitPoint);
}

bool TVehicleCarMove::fn_801B9B18(const UnkCarMoveBody_801BF70C *body,
                                  const UnkCarMoveWheel_801BF774 *wheel) {
    const UnkCarMoveParam_8053BAF0 *param = &s_params[m_index];

    if (wheel->field_0x24.Test(0)) {
        float alignment = fn_8040CF90(wheel->field_0x18, body->field_0x1C);
        if (alignment >= std::cos(param->m_maxSlope)) {
            return true;
        }
    }
    return false;
}

bool TVehicleCarMove::fn_801B995C(UnkSegment_80020A20 segment, Fn8040Vector3 *point, u32 *kind) {
    UnkWorld_80020D40 *world = ProbeWorldSingleton::Instance();
    UnkProbeContext_801B9ADC context;

    context.mask = 0x1A93;
    context.ignored1 = m_car->fn_801B6350();
    context.ignored2 = m_car->fn_801B6380();
    context.vehicle = 0;

    CollisionResult *node = fn_80021E24(world, &segment, 3, 1, IsProbeTarget, &context);
    if (node != 0) {
        if (node->hit != 0) {
            *point = *fn_8001E9BC(node->hit);
            *kind = node->field_0xC->flags >> 28;
        }
        delete node;
        return true;
    }
    return false;
}

} // namespace Vehicle
