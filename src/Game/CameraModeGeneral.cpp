/* PJSCamera::CameraModeGeneral (described in Game/CameraModeGeneral.h), USA (GUPE8P)
 * 0x801C1D98-0x801C4D60. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeGeneral.h"
#include "Game/AngleConversion.h"
#include "Game/CameraModeUser.h"
#include "Game/CharInfo.h"
#include "Game/PJSCameraMode.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerManage.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkScreen_80272E94.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8000AD08_near_equal.h"
#include "Game/fn_8004962C.h"
#include "Game/fn_801C7A20.h"
#include "Game/fn_8040CBF8.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80074194.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "rw/rwcore.h"
#include <cmath>

using PJSCamera::CameraModeGeneral;
using PJSCamera::UnkGeneralState_801C4594;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The file's parameters (names inferred where given).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown way the original
 * initialises these floats at startup. The original's static initialiser (0x801C4C58) stores all
 * of them to .sbss; a constant initialiser would give initialised data and no stores. Revisit when
 * the original initialiser expression is found. */
static const float s_unk805EF880 = UnkStartupFloat_800E2570(2.0f).value;
/* The defaults of the five values that the state's first members point to when bit 0 of the
 * parameter block's word at 0x24 is set. */
static const float s_default0 = UnkStartupFloat_800E2570(7.0f).value;
static const float s_default1 = UnkStartupFloat_800E2570(35.0f).value;
static const float s_default2 = UnkStartupFloat_800E2570(60.0f).value;
static const float s_default3 = UnkStartupFloat_800E2570(20.0f).value;
static const float s_default4 = UnkStartupFloat_800E2570(0.0f).value;
static const Fn8040Vector2 s_unk805EF898(0.3f, 0.4f);
static const Fn8040Vector2 s_unk805EF8A0(0.5f, 0.5f);
static const float s_unk805EF8A8 = UnkStartupFloat_800E2570(0.0f).value;
static const float s_unk805EF8AC = UnkStartupFloat_800E2570(250.0f).value;
static const float s_unk805EF8B0 = UnkStartupFloat_800E2570(2.5f).value;
static const float s_unk805EF8B4 = UnkStartupFloat_800E2570(140.0f).value;
static const float s_unk805EF8B8 = UnkStartupFloat_800E2570(2.5f).value;
static const float s_unk805EF8BC = UnkStartupFloat_800E2570(120.0f).value;
static const float s_unk805EF8C0 = UnkStartupFloat_800E2570(50.0f).value;
static const float s_unk805EF8C4 = UnkStartupFloat_800E2570(100.0f).value;
static const float s_unk805EF8C8 = UnkStartupFloat_800E2570(75.0f).value;
static const float s_unk805EF8CC = UnkStartupFloat_800E2570(250.0f).value;
static const float s_unk805EF8D0 = UnkStartupFloat_800E2570(115.0f).value;
static const float s_unk805EF8D4 = UnkStartupFloat_800E2570(50.0f).value;
static const float s_unk805EF8D8 = UnkStartupFloat_800E2570(100.0f).value;
static const float s_unk805EF8DC = UnkStartupFloat_800E2570(100.0f).value;
static const float s_unk805EF8E0 = UnkStartupFloat_800E2570(50.0f).value;
static const float s_unk805EF8E4 = UnkStartupFloat_800E2570(500.0f).value;
static const float s_unk805EF8E8 = UnkStartupFloat_800E2570(2.5f).value;

extern "C" {

/* Splits the vector from center to point into its part along axis and the rest (behaviour from
 * its body; names inferred). *across gets the length of the rest. *along gets the dot product of
 * the part along axis with axis: a signed projection, negative when point lies behind center, and
 * the signed distance along axis only when axis has unit length, which the callers assume. */
void fn_801C4B18(float *across, float *along, const Fn8040Vector3 *point,
                 const Fn8040Vector3 *center, const Fn8040Vector3 *axis) {
    Fn8040Vector3 perpendicular;
    Fn8040Vector3 parallel;

    fn_8040F990(&parallel, &perpendicular, *point - *center, *axis);
    *across = fn_8040CF50(perpendicular);
    *along = fn_8040CF90(parallel, *axis);
}

/* As fn_801C4B18 (the same signed projection into *along, for a unit axis), but also stores the
 * perpendicular part in *perpendicular. */
void fn_801C4AA4(float *across, float *along, Fn8040Vector3 *perpendicular,
                 const Fn8040Vector3 *point, const Fn8040Vector3 *center,
                 const Fn8040Vector3 *axis) {
    Fn8040Vector3 parallel;

    fn_8040F990(&parallel, perpendicular, *point - *center, *axis);
    *across = fn_8040CF50(*perpendicular);
    *along = fn_8040CF90(parallel, *axis);
}

/* Moves *point by across away from the line through center along axis (the direction from *point
 * to that line, normalised and scaled by -across) and by along along axis. */
void fn_801C49E8(Fn8040Vector3 *point, const Fn8040Vector3 *center, const Fn8040Vector3 *axis,
                 float across, float along) {
    Fn8040Vector3 offset = *center - *point;
    Fn8040Vector3 perpendicular;

    fn_8040F990(NULL, &perpendicular, offset, *axis);
    fn_8040CE74(&perpendicular);
    fn_8040CE38(&perpendicular, -across);
    offset = perpendicular + *axis * along;
    fn_8040CFF8(point, &offset);
}

/* Keeps *point within s_unk805EF8B4 sideways and s_unk805EF8C4 along axis of center. */
void fn_801C4928(Fn8040Vector3 *point, const Fn8040Vector3 *center, const Fn8040Vector3 *axis) {
    float across;
    float along;
    Fn8040Vector3 perpendicular;

    fn_801C4AA4(&across, &along, &perpendicular, point, center, axis);
    across = fn_800704AC(across, s_unk805EF8B4);
    along = fn_800704AC(along, s_unk805EF8C4);
    fn_8040CE74(&perpendicular);
    fn_8040CE38(&perpendicular, across);
    AddVector(&perpendicular, *axis * along);
    *point = *center + perpendicular;
}

/* Sets *result to the normalised cross product of axis and direction. */
void fn_801C48D8(Fn8040Vector3 *result, const Fn8040Vector3 *direction, const Fn8040Vector3 *axis) {
    *result = fn_8040CFB8(*axis, *direction);
    fn_8040CE74(result);
}

float fn_801C47F4(float delta, float value, float low, float high, float speed) {
    float ratio;

    if (!fn_8000B044(delta)) {
        if (speed < 0.0f) {
            float range = value - low;

            if (!fn_8000B044(range)) {
                ratio = delta / range;
            } else {
                ratio = 0.0f;
            }
        } else {
            float range = high - value;

            if (!fn_8000B044(range)) {
                ratio = delta / range;
            } else {
                ratio = 0.0f;
            }
        }
    } else {
        ratio = 0.0f;
    }
    return ratio;
}

/* Whether position, projected for points with the scale of screen (fn_8000F57C), lies beyond the
 * camera's near plane and within limit in x and y by magnitude (behaviour from its body). screen
 * comes from fn_80271D8C and may be -1 (split mode 0's missing second screen), for which
 * fn_80272DB0 gives the full-screen scale. */
bool fn_801C4758(const UnkCameraModePoints_8000AA70 *points, const Fn8040Vector3 *position,
                 const Fn8040Vector2 *limit, int screen) {
    Fn8040Vector3 view(fn_8000F57C(points, position, screen));

    RwCamera *camera = UnkSingleton_8000DCC0::Instance()->field_0x0;

    if (-view.z > camera->nearPlane && fn_8000A980(view.x) < limit->x &&
        fn_8000A980(view.y) < limit->y) {
        return true;
    }
    return false;
}

} // extern "C"

UnkGeneralState_801C4594::UnkGeneralState_801C4594(const UnkCameraModeParams_8000EBB0 *params,
                                                   CameraModeGeneral *mode, int index)
    : field_0x0((params->field_0x24 & 1) ? &s_default0 : &params->field_0x4C[0]),
      field_0x4((params->field_0x24 & 1) ? &s_default1 : &params->field_0x4C[1]),
      field_0x8((params->field_0x24 & 1) ? &s_default2 : &params->field_0x4C[2]),
      field_0xC((params->field_0x24 & 1) ? &s_default3 : &params->field_0x4C[3]),
      field_0x10((params->field_0x24 & 1) ? &s_default4 : &params->field_0x4C[4]),
      field_0x14(index), field_0x18(NULL), field_0x70(mode), field_0xDC(0), field_0xE0(0),
      field_0xE4(0), field_0xE8(lbl_805E07A0), field_0xF4(0.0f), field_0xF8(0.0f),
      field_0xFC(*field_0x10), field_0x100(0.0f, 1.0f, 0.0f), field_0x10C(0.0f), field_0x110(0.0f),
      field_0x114(0.0f), field_0x118(s_unk805EF898), field_0x120(s_unk805EF898),
      field_0x128(lbl_805F1358), field_0x130(0.0f), field_0x134(0.0f), field_0x138(lbl_805F1358),
      field_0x140(lbl_805E07A0), field_0x14C(0.0f) {
    field_0x18 = fn_801C0B98(UnkManager_80009548::Instance(), field_0x14);
}

void UnkGeneralState_801C4594::fn_801C4344(SonicteamUSA::System::Camera::CameraRequest *entry) {
    field_0x1C = *field_0x18;
    fn_801C4070();
    field_0x114 = 0.0f;
    field_0x110 = 0.0f;
    fn_801C4304();
    field_0x120 = field_0x118 = s_unk805EF898;
    field_0xDC.Clear();
    field_0xE0.Clear();
    fn_801C40EC();
    field_0xE0.Set(0);
    if (!(entry->field_0x14 & 1) || !fn_801C33CC()) {
        const UnkCameraModePoints_8000AA70 *view =
            fn_80009370(UnkManager_80009548::Instance(), field_0x14);

        fn_8000A5D4(&field_0x74, &view->m_start, &view->m_end);
        fn_801C4B18(&field_0xF4, &field_0xF8, &field_0x74.m_start, &field_0xE8,
                    &field_0x18->field_0x30);
        if (field_0xF4 < *field_0x4) {
            float ratio = (field_0xF4 - s_unk805EF8B0) / (*field_0x4 - s_unk805EF8B0);

            field_0xFC = ratio * *field_0x10;
        } else {
            field_0xFC = *field_0x10;
        }
        if (field_0xF4 > s_unk805EF8BC || field_0xF4 < s_unk805EF8B8) {
            Fn8040Vector3 direction(field_0x74.m_start - field_0xE8);

            fn_801C3534(direction, field_0xE8, s_unk805EF8B0);
        } else if (field_0xF8 > field_0xFC && field_0xF8 < s_unk805EF8C4 &&
                   fn_8040CF50(field_0x18->field_0xC) < s_unk805EF8E4 &&
                   fn_801C455C(field_0x74.field_0x18, view->field_0x18) &&
                   fn_8000AD08(&field_0x74.field_0x24, &view->field_0x24) &&
                   fn_801C4758(&field_0x74, &field_0xE8, &field_0x120,
                               fn_80271D8C(UnkSingleton_8000DCC0::Instance(), field_0x14))) {
            entry->fn_8000EC44(0, 0);
        }
    }
}

void UnkGeneralState_801C4594::fn_801C4304() {
    field_0x140 = lbl_805E07A0;
    field_0x14C = 0.0f;
}

void UnkGeneralState_801C4594::fn_801C424C() {
    field_0x130 = field_0x18->field_0x4C.y;
    field_0x134 = field_0x18->field_0x4C.x;
    if (field_0xE0.Test(6)) {
        field_0xDC.Set(2);
        fn_801C4304();
    } else if (field_0xDC.Test(2) && !field_0xE0.Test(5)) {
        field_0xE0.Set(7);
        field_0xDC.Reset(2);
        field_0x114 = 0.0f;
        field_0x110 = 0.0f;
    }
}

void UnkGeneralState_801C4594::fn_801C4150() {
    field_0x1C = *field_0x18;
    field_0xE4 = field_0xE0;
    field_0xE0.Clear();
}

void UnkGeneralState_801C4594::fn_801C40EC() {
    Fn8040Vector3 offset(field_0x18->field_0x30);

    fn_8040CE38(&offset, *field_0x0);
    field_0xE8 = field_0x18->field_0x0 + offset;
}

void UnkGeneralState_801C4594::fn_801C409C() {
    if (!fn_8000AD08(&field_0x18->field_0x30, &field_0x1C.field_0x30)) {
        fn_801C4070();
        fn_801C33CC();
    }
}

void UnkGeneralState_801C4594::fn_801C4070() {
    fn_8000ACE4(&field_0x74, field_0x18->field_0x30);
}

void UnkGeneralState_801C4594::fn_801C3F44(float dt) {
    fn_801C409C();

    const UnkCameraModePoints_8000AA70 *points = &field_0x70->m_points;
    Fn8040Vector3 start;

    fn_801C3AFC(&start, points, fn_8000A3BC(points), dt);
    if (!field_0xE0.Test(0)) {
        Fn8040Vector3 from(start);

        if (fn_801C72B8(&field_0x70->m_points.m_start, &from, &start, s_unk805EF8E8)) {
            field_0xE0.Set(2);
        }
    }

    Fn8040Vector3 offset(start - field_0x70->m_points.m_start);
    Fn8040Vector3 toCenter(field_0xE8 - start);

    fn_8000A508(&field_0x74, &offset);
    fn_8000A430(&field_0x74, fn_8040CF50(toCenter));
    fn_801C4B18(&field_0xF4, &field_0xF8, &field_0x74.m_start, &field_0xE8,
                &field_0x18->field_0x30);
    field_0xA8 = field_0x74;
}

void UnkGeneralState_801C4594::fn_801C3AFC(Fn8040Vector3 *result,
                                           const UnkCameraModePoints_8000AA70 *points,
                                           const Fn8040Vector3 &view, float dt) {
    *result = points->m_start;

    Fn8040Vector3 motion(field_0x18->field_0xC * dt);

    if (!(motion.x * motion.x + motion.y * motion.y + motion.z * motion.z < 0.0001f)) {
        Fn8040Vector3 flatMotion;
        Fn8040Vector3 flatView;

        fn_8040F990(NULL, &flatMotion, motion, field_0x18->field_0x30);
        fn_8040F990(NULL, &flatView, view, field_0x18->field_0x30);

        float angle = fn_8040F8FC(&flatMotion, &flatView);

        if (angle > DegreesToRadians(125.0f)) {
            float weight = (angle - DegreesToRadians(125.0f)) / DegreesToRadians(40.0f);

            weight = fn_80070460(weight, 0.0f, 1.0f);
            AddVector(result, flatMotion * weight);
        }
    }

    float across;
    float along;
    Fn8040Vector3 perpendicular;

    fn_801C4AA4(&across, &along, &perpendicular, result, &field_0xE8, &field_0x18->field_0x30);

    float maxAcross;

    if (field_0xF4 > s_unk805EF8B4) {
        maxAcross = s_unk805EF8B4;
    } else if (field_0xF4 > *field_0x8) {
        maxAcross = field_0xF4;
    } else {
        maxAcross = *field_0x8;
    }

    float minAcross;

    if (field_0xF4 < s_unk805EF8B0) {
        minAcross = s_unk805EF8B0;
    } else if (field_0xF4 < *field_0x4) {
        minAcross = field_0xF4;
    } else {
        minAcross = *field_0x4;
    }

    if (across > maxAcross) {
        across = maxAcross;
    } else if (across < minAcross) {
        across = minAcross;
    }

    float maxAlong;

    if (field_0xF8 > s_unk805EF8C4) {
        maxAlong = s_unk805EF8C4;
    } else if (field_0xF8 > *field_0xC) {
        maxAlong = field_0xF8;
    } else {
        maxAlong = *field_0xC;
    }

    if (across < *field_0x4) {
        float ratio = (across - s_unk805EF8B0) / (*field_0x4 - s_unk805EF8B0);

        field_0xFC = ratio * *field_0x10;
    } else {
        field_0xFC = *field_0x10;
    }

    if (along > maxAlong) {
        along = maxAlong;
    } else if (along < field_0xFC) {
        along = field_0xFC;
    }

    float speed = fn_8040CF50(field_0x18->field_0xC);

    if (speed > s_unk805EF8C8 && fn_8006CD78(field_0x18->field_0x40.field_0x0, 2)) {
        float weight = (speed - s_unk805EF8C8) / (s_unk805EF8CC - s_unk805EF8C8);

        weight = fn_800704AC(weight, 1.0f);
        if (across > *field_0x8) {
            float excess = across - *field_0x8;
            float step = dt * (s_unk805EF8D0 * weight);

            excess -= step;
            excess = fn_80070494(excess, 0.0f);
            across = excess + *field_0x8;
        } else if (across < *field_0x8) {
            float shortfall = *field_0x8 - across;
            float step = dt * (s_unk805EF8D0 * weight);

            shortfall -= step;
            shortfall = fn_80070494(shortfall, 0.0f);
            across = *field_0x8 - shortfall;
        }

        float step = dt * (s_unk805EF8D4 * weight);
        float offset = along - *field_0xC;

        if (offset > 0.0f) {
            offset -= step;
            offset = fn_80070494(offset, 0.0f);
        } else {
            offset += step;
            offset = fn_800704AC(offset, 0.0f);
        }
        along = offset + *field_0xC;
    }

    fn_8040CE74(&perpendicular);
    fn_8040CE38(&perpendicular, across);
    AddVector(&perpendicular, field_0x18->field_0x30 * along);
    *result = field_0xE8 + perpendicular;
}

void UnkGeneralState_801C4594::fn_801C3994(float dt) {
    if (field_0xE0.Test(1)) {
        Fn8040Vector3 start(field_0x74.m_start);

        fn_801C36FC(&start, dt);

        Fn8040Vector3 from(start);

        fn_801C72B8(&field_0x74.m_start, &from, &start, s_unk805EF8E8);

        float across;
        float along;

        fn_801C4B18(&across, &along, &start, &field_0xE8, &field_0x18->field_0x30);
        if (s_unk805EF8B8 < across && across < s_unk805EF8BC && field_0xFC < along &&
            along < s_unk805EF8C0) {
            float alongDelta = along - field_0xF8;

            field_0x138.x = fn_801C47F4(across - field_0xF4, field_0xF4, s_unk805EF8B8,
                                        s_unk805EF8BC, field_0x130);
            field_0x138.y =
                fn_801C47F4(alongDelta, field_0xF8, field_0xFC, s_unk805EF8C0, field_0x130);
            fn_8000A5D4(&field_0x74, &start, &field_0x74.m_end);
            fn_801C4B18(&field_0xF4, &field_0xF8, &field_0x74.m_start, &field_0xE8,
                        &field_0x18->field_0x30);
            return;
        }
        field_0xE0.Set(4);
    }
    field_0x138 = lbl_805F1358;
}

void UnkGeneralState_801C4594::fn_801C36FC(Fn8040Vector3 *start, float dt) {
    if (!fn_8000B044(field_0x130)) {
        /* Matching workaround: an unused copy of *start. The original copies it with the
         * out-of-line copy constructor into a stack slot that nothing reads (call at 0x801C3740 in
         * USA (GUPE8P), to 0x4C(r1)); without the copy the function is three instructions
         * shorter. Revisit if the original statement that made this copy is identified. */
        Fn8040Vector3 original(*start);
        float alongDelta;
        float across = dt * (field_0x130 * s_unk805EF8D8) + field_0xF4;

        across = fn_80070460(across, s_unk805EF8B8, s_unk805EF8BC);

        float acrossDelta = across - field_0xF4;

        field_0x138.x =
            fn_801C47F4(acrossDelta, field_0xF4, s_unk805EF8B8, s_unk805EF8BC, field_0x130);

        if (!fn_8000B044(field_0x138.x)) {
            if (field_0x138.x < 0.0f) {
                alongDelta = field_0x138.x * (field_0xF8 - field_0xFC);
            } else {
                alongDelta = field_0x138.x * (s_unk805EF8C0 - field_0xF8);
            }
            alongDelta = fn_80070460(alongDelta, -s_unk805EF8DC * dt, s_unk805EF8DC * dt);
        } else {
            alongDelta = dt * (field_0x130 * s_unk805EF8E0);
        }

        float along = alongDelta + field_0xF8;

        along = fn_80070460(along, field_0xFC, s_unk805EF8C0);
        alongDelta = along - field_0xF8;
        field_0x138.y = fn_801C47F4(alongDelta, field_0xF8, field_0xFC, s_unk805EF8C0, field_0x130);
        if (s_unk805EF8B8 < across && across < s_unk805EF8BC && field_0xFC < along &&
            along < s_unk805EF8C0) {
            fn_801C49E8(start, &field_0xE8, &field_0x18->field_0x30, acrossDelta, alongDelta);
        } else {
            fn_8040CC5C(&field_0x138);
        }
    }
    if (!fn_8000B044(field_0x134)) {
        Fn8040Vector3 offset(*start - field_0xE8);

        float angle = DegreesToRadians(dt * (150.0f * field_0x134));
        Fn8040Matrix34 rotation(fn_8040FD8C(field_0x18->field_0x30, angle));

        offset = rotation * offset;
        *start = offset + field_0xE8;
    }
}

bool UnkGeneralState_801C4594::fn_801C3534(const Fn8040Vector3 &direction,
                                           const Fn8040Vector3 &center, float limit) {
    Fn8040Vector3 flat(direction);

    fn_8040F990(NULL, &flat, flat, field_0x18->field_0x30);
    fn_8040CE74(&flat);
    fn_8040CE38(&flat, *field_0x8);
    AddVector(&flat, field_0x18->field_0x30 * *field_0xC);

    Fn8040Vector3 start(center + flat);
    UnkSphere_80021C04 sphere(&center, s_unk805EF8E8);
    Fn8040Vector3 motion(flat);
    boost::shared_ptr<CollisionResultList> list(fn_80021934(
        ProbeWorldSingleton::Instance(), &sphere, &motion, 3, 13, 0, fn_801C7D20, 0, 0));

    if (list.get() != NULL) {
        /* An iterator over the results is built from the first node but not used: start is the
         * whole motion from the centre. */
        UnkProbeIterator_80027374 iterator(list->fn_8001EE04());

        start = center + motion;

        float across;
        float along;

        fn_801C4B18(&across, &along, &start, &center, &field_0x18->field_0x30);
        if (across < limit) {
            return false;
        }
    }
    fn_8000A5D4(&field_0x74, &start, &field_0x74.m_end);
    fn_8000A5D4(&field_0x74, &field_0x74.m_start, &center);
    field_0xE0.Set(0);
    field_0xE0.Set(3);
    return true;
}

bool UnkGeneralState_801C4594::fn_801C33CC() {
    Fn8040Vector3 back(field_0x18->field_0x24);
    Fn8040Vector3 reversed(back * -1.0f);

    if (fn_801C3534(reversed, field_0xE8, s_unk805EF8B0)) {
        return true;
    }

    const float step = DegreesToRadians(30.0f);

    for (float angle = step; angle < lbl_805FAD38; angle += step) {
        for (int i = 0; i < 2; i++) {
            float sign = i == 0 ? 1.0f : -1.0f;
            Fn8040Matrix34 rotation(fn_8040FD8C(field_0x18->field_0x30, angle * sign));
            Fn8040Vector3 rotated(rotation * reversed);

            if (fn_801C3534(rotated, field_0xE8, s_unk805EF8B0)) {
                return true;
            }
        }
    }
    return fn_801C3534(back, field_0xE8, s_unk805EF8B0);
}

void UnkGeneralState_801C4594::fn_801C3314(float dt) {
    Fn8040Vector3 start(field_0x74.m_start);

    fn_801C2DC8(dt);
    if (fn_801C7920(&start, &field_0x74.m_start, s_unk805EF8E8)) {
        Fn8040Vector3 direction(field_0x74.m_start - field_0xE8);

        fn_801C3534(direction, field_0xE8, 0.0f);
        field_0x10C = 0.0f;
        fn_8040CE60(&field_0x100);
        field_0xDC.Reset(0);
    }
}

void UnkGeneralState_801C4594::fn_801C2DC8(float dt) {
    UnkCameraModePoints_8000AA70 *points = &field_0x74;
    PJSCamera::PJSCameraTargetInfo *target = field_0x18;
    Fn8040Vector3 offset(points->m_start - target->field_0x0);
    Line segment(points->m_start, target->field_0x0);
    boost::shared_ptr<CollisionResultList> list(
        fn_80021FE4(ProbeWorldSingleton::Instance(), &segment, 1, 13, fn_801C7D04, 0));

    /* Only the list is tested: a non-null list must have a first node with a valid hit record. */
    if (list.get() != NULL) {
        /* An iterator is set to the first result but not used: the original builds it with the
         * out-of-line converting constructor (call at 0x801C2E68 in USA (GUPE8P)), which the
         * assignment from the node pointer produces, and then reads the first result's hit
         * through the list. */
        UnkProbeIterator_80027374 iterator;

        iterator = list->fn_8001EE04();
        UnkProbeHit_8001E9BC *hit = list.get()->first->hit;
        Fn8040Vector3 hitPosition(*fn_8001E9BC(hit));
        Fn8040Vector3 *normal = fn_800266D4(hit);

        if (field_0xE0.Test(1)) {
            Fn8040Vector3 direction(field_0x74.m_start - field_0xE8);

            /* Both arms stop the rotation; the original has the three statements twice
             * (0x801C2EF4 and 0x801C2F14 in USA). */
            if (!fn_801C3534(direction, field_0xE8, s_unk805EF8B8)) {
                *points = field_0xA8;
                field_0x10C = 0.0f;
                fn_8040CE60(&field_0x100);
                field_0xDC.Reset(0);
            } else {
                field_0x10C = 0.0f;
                fn_8040CE60(&field_0x100);
                field_0xDC.Reset(0);
            }
        } else {
            if (field_0xDC.Test(0) && !field_0xDC.Test(1)) {
                Fn8040Vector3 axis;

                fn_801C48D8(&axis, &offset, normal);
                float angle = fn_8040F8FC(&axis, &field_0x100);

                if (angle > DegreesToRadians(105.0f)) {
                    field_0x10C = 0.0f;
                    fn_8040CE60(&field_0x100);
                    field_0xDC.Reset(0);

                    Fn8040Vector3 direction(field_0x74.m_start - field_0xE8);

                    if (!fn_801C3534(direction, field_0xE8, s_unk805EF8B0)) {
                        direction = field_0x18->field_0x24;
                        fn_8040CE38(&direction, -1.0f);
                        fn_801C3534(direction, field_0xE8, 0.0f);
                    }
                }
            } else if (!field_0xDC.Test(0)) {
                fn_801C48D8(&field_0x100, &offset, normal);
                field_0xDC.Set(0);
            }
            if (field_0xDC.Test(0)) {
                field_0x10C = 900.0f * dt + field_0x10C;
                field_0x10C = field_0x10C < 240.0f ? field_0x10C : 240.0f;
            }
        }
        field_0xDC.Set(1);
    } else {
        field_0xDC.Reset(1);
        field_0x10C = field_0x10C - 540.0f * dt;
        if (field_0x10C < 0.0f || fn_8000B044(field_0x10C)) {
            field_0x10C = 0.0f;
            fn_8040CE60(&field_0x100);
            field_0xDC.Reset(0);
        }
    }
    if (field_0xDC.Test(0)) {
        Fn8040Matrix34 rotation = fn_80049778(field_0x100, -fn_8000AB90(field_0x10C * dt));
        Fn8040Vector3 start(rotation * offset + target->field_0x0);

        fn_801C4928(&start, &field_0xE8, &field_0x18->field_0x30);

        float along;
        float across;

        fn_801C4B18(&across, &along, &points->m_start, &field_0xE8, &field_0x18->field_0x30);
        if (along < *field_0xC) {
            float newAlong;
            float newAcross;

            fn_801C4B18(&newAcross, &newAlong, &start, &field_0xE8, &field_0x18->field_0x30);
            AddVector(&start, field_0x18->field_0x30 * -(newAlong - along));
        }
        fn_8000A5D4(&field_0x74, &start, &field_0x74.m_end);
    }
}

void UnkGeneralState_801C4594::fn_801C2C24(float dt) {
    if (field_0xE0.Test(2)) {
        field_0x110 = field_0x110 + dt;

        float across;
        float along;

        fn_801C4B18(&across, &along, &field_0x74.m_start, &field_0xE8, &field_0x18->field_0x30);
        if (across > s_unk805EF8B4 || along > s_unk805EF8C4) {
            Fn8040Vector3 direction(field_0x74.m_start - field_0xE8);

            if (fn_801C3534(direction, field_0xE8, s_unk805EF8B0)) {
                field_0x110 = 0.0f;
            }
        }
    } else {
        field_0x110 = 0.0f;
    }
    if (field_0xDC.Test(1)) {
        field_0x114 = field_0x114 + dt;
        if (field_0x114 > 1.0f) {
            Fn8040Vector3 direction(field_0x74.m_start - field_0xE8);

            if (fn_801C3534(direction, field_0xE8, s_unk805EF8B0)) {
                field_0x114 = 0.0f;
            } else {
                direction = field_0x18->field_0x24;
                fn_8040CE38(&direction, -1.0f);
                if (fn_801C3534(direction, field_0xE8, s_unk805EF8B0)) {
                    field_0x114 = 0.0f;
                }
            }
        }
    } else {
        field_0x114 = 0.0f;
    }
}

void UnkGeneralState_801C4594::fn_801C2BE8() {
    fn_801C4B18(&field_0xF4, &field_0xF8, &field_0x74.m_start, &field_0xE8,
                &field_0x18->field_0x30);
}

void UnkGeneralState_801C4594::fn_801C282C(float dt) {
    field_0x74 = field_0x70->m_points;
    if (field_0xE0.Test(6)) {
        Fn8040Vector3 start(field_0x74.m_start);

        AddVector(&start, field_0x18->field_0xC * dt);
        field_0x140 = start - field_0xE8;
        field_0x14C = fn_8040CF50(field_0x140);
        fn_8040CE74(&field_0x140);
    }

    Fn8040Vector3 start(field_0xE8 + field_0x140 * field_0x14C);
    Fn8040Vector3 offset(start - field_0x74.m_start);

    fn_8000A508(&field_0x74, &offset);

    Fn8040Vector3 direction(field_0x74.m_start - field_0xE8);

    fn_8040CE74(&direction);

    {
        const Fn8040Vector3 &probeEnd = field_0x74.m_start + direction * s_unk805EF8E8;
        boost::shared_ptr<CollisionResult> hit(fn_801C7C70(&field_0xE8, &probeEnd));

        /* Only the result is tested: a non-null result must hold a valid hit record. */
        if (hit.get() != NULL) {
            Fn8040Vector3 hitPosition(*fn_8001E9BC(hit.get()->hit));

            AddVector(&hitPosition, direction * -s_unk805EF8E8);

            Fn8040Vector3 hitOffset(hitPosition - field_0x74.m_start);

            fn_8000A508(&field_0x74, &hitOffset);
            field_0xE0.Set(2);
        }
    }
    field_0x140 = field_0x74.m_start - field_0xE8;
    fn_8040CE74(&field_0x140);
    field_0xA8 = field_0x74;
}

Fn8040Vector2 operator-(const Fn8040Vector2 &left, const Fn8040Vector2 &right) {
    return fn_8040CBF8(&left, &right);
}

void UnkGeneralState_801C4594::fn_801C2510(float dt) {
    float speed = fn_8040CF50(field_0x18->field_0xC);

    if (field_0xF4 < s_unk805EF8B0) {
        fn_8040CC5C(&field_0x118);
        fn_8040CC5C(&field_0x120);
    } else {
        if (field_0xF4 < s_unk805EF8B8) {
            field_0x118 = fn_80033934(s_unk805EF898, (field_0xF4 - s_unk805EF8B0) /
                                                         (s_unk805EF8B8 - s_unk805EF8B0));
        } else if (speed < s_unk805EF8A8 || !fn_8006CD78(field_0x18->field_0x40.field_0x0, 2)) {
            field_0x118 = s_unk805EF898;
        } else if (speed < s_unk805EF8AC) {
            field_0x118 = fn_80033934(s_unk805EF898, 1.0f - (speed - s_unk805EF8A8) /
                                                                (s_unk805EF8AC - s_unk805EF8A8));
        } else {
            fn_8040CC5C(&field_0x118);
        }

        Fn8040Vector2 step(field_0x118 - field_0x120);
        Fn8040Vector2 maxStep(fn_80033934(s_unk805EF8A0, dt));

        step.x = fn_80070460(step.x, -maxStep.x, maxStep.x);
        step.y = fn_80070460(step.y, -maxStep.y, maxStep.y);
        fn_8040CD3C(&field_0x120, &step);
    }
    if (field_0xE0.Test(1) && field_0x130 < 0.0f) {
        Fn8040Vector3 view(fn_8000F57C(&field_0x74, &field_0xE8,
                                       fn_80271D8C(UnkSingleton_8000DCC0::Instance(), field_0x14)));
        float scale = 0.0f;

        if (field_0x138.x < scale && field_0x138.y < scale) {
            scale = fn_80070494(field_0x138.x, field_0x138.y);
        } else if (fn_8000B044(field_0x138.x) || field_0x138.x > 0.0f) {
            scale = field_0x138.y;
        } else if (fn_8000B044(field_0x138.y) || field_0x138.y > 0.0f) {
            scale = field_0x138.x;
        }
        scale = 1.0f + scale;
        field_0x120.x = fn_800704AC(scale * fn_8000A980(view.x), field_0x120.x);
        field_0x120.y = fn_800704AC(scale * fn_8000A980(view.y), field_0x120.y);
    }
}

const Fn8040Vector2 &UnkCameraModePoints_8000AA70::fn_801C2508() const {
    return field_0x1C;
}

void UnkGeneralState_801C4594::fn_801C21D8(float) {
    /* May be -1 in split mode 0; fn_8000F57C and fn_80272DB0 then use the full-screen scale. */
    int screen = fn_80271D8C(UnkSingleton_8000DCC0::Instance(), field_0x14);
    Fn8040Vector3 view(fn_8000F57C(&field_0x74, &field_0xE8, screen));
    Fn8040Vector2 limited(view.x, view.y);

    if (fn_8000B044(field_0x120.x) && fn_8000B044(field_0x120.y)) {
        fn_8000A5D4(&field_0x74, &field_0x74.m_start, &field_0xE8);
        fn_8040CC5C(&limited);
    } else {
        RwCamera *camera = UnkSingleton_8000DCC0::Instance()->field_0x0;

        if (-view.z < camera->nearPlane) {
            fn_8000A5D4(&field_0x74, &field_0x74.m_start, &field_0xE8);
            fn_8040CC5C(&limited);
        } else {
            const Fn8040Vector2 &fov = field_0x74.fn_801C2508();
            float fovX = fov.x;
            float fovY = fov.y;
            Fn8040Vector2 aspect;

            fn_80272DB0(&aspect, screen);
            fovX *= aspect.x;
            fovY *= aspect.y;

            Fn8040Vector3 direction(fn_8000A3BC(&field_0x74));
            float distance = fn_8040CF50(direction);
            float yawExcess = 0.0f;
            float pitchExcess = yawExcess;

            /* Both upper limits use the by-value minimum from BkWingSmallAI. Writing the y
             * minimum as a ternary changes seven instructions. The lower limits select the
             * negative bound on ties and unordered comparisons. */
            if (fn_8000A980(view.x) > field_0x120.x) {
                limited.x = fn_80181F18(limited.x, field_0x120.x);
                limited.x = limited.x > -field_0x120.x ? limited.x : -field_0x120.x;
                yawExcess = view.x - limited.x;
            }
            if (fn_8000A980(view.y) > field_0x120.y) {
                limited.y = fn_80181F18(limited.y, field_0x120.y);
                limited.y = limited.y > -field_0x120.y ? limited.y : -field_0x120.y;
                pitchExcess = view.y - limited.y;
            }
            if (!fn_8000B044(yawExcess)) {
                float halfWidth = distance * std::tan(0.5f * fovX);
                yawExcess *= halfWidth;
                float angle = -std::atan(yawExcess / distance);
                Fn8040Matrix34 rotation;

                fn_800498A0(&rotation, fn_8000A7B8(&field_0x74), angle);
                direction = rotation * direction;
                fn_8000A49C(&field_0x74, &direction);
            }
            if (!fn_8000B044(pitchExcess)) {
                float halfHeight = distance * std::tan(0.5f * fovY);
                pitchExcess *= halfHeight;
                float angle = std::atan(pitchExcess / distance);
                Fn8040Matrix34 rotation;

                fn_800498A0(&rotation, fn_8000A770(&field_0x74), angle);
                direction = rotation * direction;
                fn_8000A49C(&field_0x74, &direction);
            }
        }
    }
    field_0x128 = limited;
}

void UnkGeneralState_801C4594::fn_801C21D4() {}

CameraModeGeneral::CameraModeGeneral(const UnkCameraModeParams_8000EBB0 *params, int arg1)
    : PJSCameraMode(params, arg1), field_0xAC(new UnkGeneralState_801C4594(params, this, arg1)) {}

CameraModeGeneral::~CameraModeGeneral() {}

CameraMode *CameraModeGeneral::Create(const UnkCameraModeParams_8000EBB0 *params, int arg1) {
    return new CameraModeGeneral(params, arg1);
}

/* Updates the state when the player whose character info fn_800A8C54 returns for the word at 0xA0
 * still exists, and copies the state's points into the mode. */
void CameraModeGeneral::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float arg1) {
    boost::shared_ptr<CharInfo> character =
        fn_800A8C54(UnkManager_80074194::Instance(), field_0xA0).lock();
    boost::shared_ptr<Player::Player> player =
        boost::static_pointer_cast<Player::Player>(character);

    if (!player) {
        return;
    }

    field_0xAC->fn_801C424C();
    field_0xAC->fn_801C40EC();
    if (field_0xAC->field_0xDC.Test(2)) {
        field_0xAC->fn_801C282C(arg1);
    } else {
        field_0xAC->fn_801C3F44(arg1);
        field_0xAC->fn_801C3994(arg1);
        field_0xAC->fn_801C3314(arg1);
        field_0xAC->fn_801C2C24(arg1);
    }
    field_0xAC->fn_801C2BE8();
    field_0xAC->fn_801C2510(arg1);
    field_0xAC->fn_801C21D8(arg1);
    field_0xAC->fn_801C21D4();
    field_0xAC->fn_801C4150();
    m_points = field_0xAC->field_0x74;
}

void CameraModeGeneral::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *entry) {
    field_0xAC->fn_801C4344(entry);
    m_points = field_0xAC->field_0x74;
}

void CameraModeGeneral::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *entry) {
    field_0xAC->UnkSlot3(entry);
}

void CameraModeGeneral::UnkSlot4(int flags) {
    field_0xAC->UnkSlot4(flags);
}

int CameraModeGeneral::UnkSlot0() {
    return 0xA;
}
