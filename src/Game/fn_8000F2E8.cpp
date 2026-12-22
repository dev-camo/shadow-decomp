/* Camera projection helpers: field-of-view conversions and the projection of points onto the
 * screen. USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P) 0x8000F2E8-0x8000F860. The file name is a
 * placeholder after its first function. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/AngleConversion.h"
#include "Game/CameraModeUser.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkScreen_80272E94.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/fn_8040_vector_types.h"
#include <cmath>

extern "C" {

int fn_8000F858(const UnkRect_80272E94 *rect) {
    return rect->pos.y;
}

int fn_8000F850(const UnkRect_80272E94 *rect) {
    return rect->pos.x;
}

Fn8040Matrix34 *fn_8000F808(UnkManager_80009548 *manager, int index) {
    SonicteamUSA::System::Camera::CameraManagerUnit *entry = fn_8000D0F0(manager, index).get();

    return &entry->field_0x3C;
}

Fn8040Vector2 *fn_8000F7BC(UnkManager_80009548 *manager, int index) {
    Fn8040Vector2 *viewAngles = &fn_8000D0F0(manager, index).get()->field_0x8.field_0x1C;

    return viewAngles;
}

Fn8040Vector3 fn_8000F654(const Fn8040Vector3 &position, int index) {
    UnkManager_80009548 *manager = UnkManager_80009548::Instance();
    UnkSingleton_8000DCC0 *singleton = UnkSingleton_8000DCC0::Instance();
    Fn8040Matrix34 *matrix = fn_8000F808(manager, index);
    Fn8040Vector2 *viewAngles = fn_8000F7BC(manager, index);
    int screen = fn_80271D8C(singleton, index);

    Fn8040Vector2 screenScale;
    fn_80272DB0(&screenScale, screen);

    Fn8040Vector3 projected = *matrix * position;

    Fn8040Vector2 normalized;
    normalized.x = projected.x / -(projected.z * std::tan(0.5f * viewAngles->x)) / screenScale.x;
    normalized.y = projected.y / (projected.z * std::tan(0.5f * viewAngles->y)) / screenScale.y;

    UnkPoint_80272EDC point = fn_8000F4A0(normalized, screen);
    projected.x = point.x;
    projected.y = point.y;
    projected.z = -projected.z;
    return projected;
}

Fn8040Vector3 fn_8000F57C(const UnkCameraModePoints_8000AA70 *view, const Fn8040Vector3 *position,
                          int arg2) {
    Fn8040Matrix34 matrix = fn_8000A67C(view);

    Fn8040Vector2 screenScale;
    fn_80272DB0(&screenScale, arg2);

    Fn8040Vector3 projected = matrix * *position;
    projected.x =
        projected.x / -(projected.z * std::tan(0.5f * view->field_0x1C.x)) / screenScale.x;
    projected.y = projected.y / (projected.z * std::tan(0.5f * view->field_0x1C.y)) / screenScale.y;
    return projected;
}

UnkPoint_80272EDC fn_8000F4A0(const Fn8040Vector2 &position, int screen) {
    UnkRect_80272E94 *rect = fn_80272E94(screen);
    UnkPoint_80272EDC point;
    point.x = fn_8000F850(rect) + (int)(0.5f * (1.0f + position.x) * rect->size.w);
    point.y = fn_8000F858(rect) + (int)(0.5f * (1.0f + position.y) * rect->size.h);
    return point;
}

Fn8040Vector2 fn_8000F41C(float angle) {
    if (angle > DegreesToRadians(180.0f)) {
        angle = DegreesToRadians(179.0f);
    }
    return Fn8040Vector2(angle, 2.0f * std::atan(std::tan(0.5f * angle) / lbl_805EA980));
}

Fn8040Vector2 fn_8000F2E8(float angle) {
    float diagonal = std::atan(1.0f / lbl_805EA980);
    if (angle > DegreesToRadians(180.0f)) {
        angle = DegreesToRadians(179.0f);
    }
    float tanHalfDiagonal = std::tan(0.5f * angle);
    float tanHalfX = tanHalfDiagonal * std::cos(diagonal);
    float tanHalfY = tanHalfX / lbl_805EA980;
    Fn8040Vector2 result;
    result.x = 2.0f * std::atan(tanHalfX);
    result.y = 2.0f * std::atan(tanHalfY);
    return result;
}
}
