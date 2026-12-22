/* PJSCamera::CameraModeLookFront (described in Game/CameraModeLookFront.h), USA (GUPE8P)
 * 0x801C4D60-0x801C55D4. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeLookFront.h"
#include "Game/AngleConversion.h"
#include "Game/CameraModeUser.h"
#include "Game/CharInfo.h"
#include "Game/MissionClearCollision.h"
#include "Game/PJSCameraMode.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80074194.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"

using PJSCamera::CameraModeLookFront;
using PJSCamera::UnkLookFrontState_801C557C;
using SonicteamUSA::System::Camera::CameraMode;

/* The defaults of the first three parameters of UnkLookFrontState_801C557C and the length of the
 * player's vector at 0x18 (its velocity, inferred) above which fn_801C51D4 turns the direction
 * (names inferred).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown way the original
 * initialises these floats at startup. The original's static initialiser (0x801C55B0) stores all
 * four to .sbss; a constant initialiser would give initialised data and no stores. Revisit when
 * the original initialiser expression is found. */
static const float s_defaultAhead = UnkStartupFloat_800E2570(200.0f).value;
static const float s_defaultBack = UnkStartupFloat_800E2570(25.0f).value;
static const float s_defaultHeight = UnkStartupFloat_800E2570(5.0f).value;
static const float s_minTurnSpeed = UnkStartupFloat_800E2570(70.0f).value;

UnkLookFrontState_801C557C::UnkLookFrontState_801C557C()
    : field_0x0(s_defaultAhead), field_0x4(s_defaultBack), field_0x8(s_defaultHeight),
      field_0xC(120.0f), field_0x10(60.0f), field_0x14(155.0f) {}

/* Unless target's length counts as 0 (fn_8000B044), turns field_0x18 towards target in two steps
 * and normalises it:
 * - about the y axis by the angle between the two directions with their y cleared. The angle is
 *   first set to 0 when it is above field_0x14 degrees and then limited to at most maxYaw. The
 *   limit also applies to the cleared angle, which a negative maxYaw replaces with maxYaw, so
 *   that it can still turn (nothing checks maxYaw's sign: CameraModeLookFront's constructor
 *   copies the turn rates from the parameter block as they are);
 * - then about the x axis by the angle between them with their x cleared. The angle is set to 0
 *   when it is above 89 degrees, skipping the limit, and otherwise limited to at most maxPitch.
 * Each turn is skipped when its angle counts as 0. Otherwise the angle is multiplied by 1 when the
 * y (first turn) or x (second turn) of the cross product of the two directions (field_0x18's
 * first) is above 0, and by -1 otherwise. */
void UnkLookFrontState_801C557C::fn_801C5330(const Fn8040Vector3 *target, float maxYaw,
                                             float maxPitch) {
    if (!fn_8000B044(fn_8040CF50(*target))) {
        Fn8040Vector3 flatTarget(*target);

        flatTarget.y = 0.0f;
        fn_8040CE74(&flatTarget);

        Fn8040Vector3 flatDirection(field_0x18);

        flatDirection.y = 0.0f;
        fn_8040CE74(&flatDirection);

        float angle = fn_8040F8FC(&flatDirection, &flatTarget);

        if (angle > DegreesToRadians(field_0x14)) {
            angle = 0.0f;
        }
        if (angle > maxYaw) {
            angle = maxYaw;
        }
        if (!fn_8000B044(angle)) {
            Fn8040Vector3 axis = fn_8040CFB8(flatDirection, flatTarget);

            axis.y = axis.y > 0.0f ? 1.0f : -1.0f;
            angle *= axis.y;
            field_0x18 = fn_8040D0AC(field_0x18, angle);
        }

        Fn8040Vector3 sideTarget(*target);

        sideTarget.x = 0.0f;
        fn_8040CE74(&sideTarget);

        Fn8040Vector3 sideDirection(field_0x18);

        sideDirection.x = 0.0f;
        fn_8040CE74(&sideDirection);

        angle = fn_8040F8FC(&sideDirection, &sideTarget);
        if (angle > DegreesToRadians(89.0f)) {
            angle = 0.0f;
        } else if (angle > maxPitch) {
            angle = maxPitch;
        }
        if (!fn_8000B044(angle)) {
            Fn8040Vector3 axis = fn_8040CFB8(sideDirection, sideTarget);

            axis.x = axis.x > 0.0f ? 1.0f : -1.0f;
            angle *= axis.x;
            field_0x18 = fn_8040D118(field_0x18, angle);
        }

        fn_8040CE74(&field_0x18);
    }
}

/* When the length of the player's vector at 0x18 is above s_minTurnSpeed, turns field_0x18 towards
 * it by at most arg2 times field_0xC and field_0x10 degrees (fn_801C5330). It then passes to
 * fn_8000A5D4, as the end point, the player's position plus field_0x18 times field_0x0, and as
 * the start point the raised point (the player's position plus fn_80079698's vector, normalised,
 * times field_0x8) moved by field_0x4 away from the end point. */
void UnkLookFrontState_801C557C::fn_801C51D4(CameraModeLookFront *mode,
                                             boost::shared_ptr<Player::Player> player, float arg2) {
    if (fn_8040CF50(player->field_0x18) > s_minTurnSpeed) {
        fn_801C5330(&player->field_0x18, arg2 * DegreesToRadians(field_0xC),
                    arg2 * DegreesToRadians(field_0x10));
    }

    Fn8040Vector3 ahead(field_0x18);

    fn_8040CE38(&ahead, field_0x0);

    Fn8040Vector3 end = ahead + player->m_position;
    Fn8040Vector3 raised = fn_80079698(player.get());

    fn_8040CE74(&raised);
    fn_8040CE38(&raised, field_0x8);
    AddVector(&raised, player->m_position);

    Fn8040Vector3 back = raised - end;

    fn_8040CE74(&back);
    fn_8040CE38(&back, field_0x4);

    const Fn8040Vector3 &start = back + raised;

    fn_8000A5D4(&mode->m_points, &start, &end);
}

Fn8040Vector2 UnkCameraModeParams_8000EBB0::fn_801C51C0() const {
    return Fn8040Vector2(field_0x0.field_0x1C, field_0x0.field_0x20);
}

Fn8040Vector2 UnkCameraModeParams_8000EBB0::fn_801C5194() const {
    return fn_801C51C0();
}

/* When params is not null, copies its pair at 0x1C into the mode's record (fn_8000AF60) and its
 * six floats at 0x4C into the state's parameters. */
CameraModeLookFront::CameraModeLookFront(const UnkCameraModeParams_8000EBB0 *params, int arg1)
    : PJSCameraMode(params, arg1), field_0xAC(new UnkLookFrontState_801C557C) {
    if (params != NULL) {
        fn_8000AF60(&m_points, params->fn_801C5194());
        field_0xAC->field_0x0 = params->field_0x4C[0];
        field_0xAC->field_0x4 = params->field_0x4C[1];
        field_0xAC->field_0x8 = params->field_0x4C[2];
        field_0xAC->field_0xC = params->field_0x4C[3];
        field_0xAC->field_0x10 = params->field_0x4C[4];
        field_0xAC->field_0x14 = params->field_0x4C[5];
    }
}

CameraModeLookFront::~CameraModeLookFront() {}

/* Passes the player whose character info fn_800A8C54 returns for the word at 0xA0, when it still
 * exists, and arg1 to the state's fn_801C51D4. */
void CameraModeLookFront::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float arg1) {
    boost::shared_ptr<CharInfo> character =
        fn_800A8C54(UnkManager_80074194::Instance(), field_0xA0).lock();
    boost::shared_ptr<Player::Player> player =
        boost::static_pointer_cast<Player::Player>(character);

    if (!player) {
        return;
    }

    field_0xAC->fn_801C51D4(this, player, arg1);
}

/* Sets the state's direction from the player of UnkSlot1 to the player's vector at 0x18 when its
 * length is above 1, otherwise to fn_800796DC's vector, and normalises it; sets it to (0, 0, -1)
 * when the player no longer exists. */
void CameraModeLookFront::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *) {
    boost::shared_ptr<CharInfo> character =
        fn_800A8C54(UnkManager_80074194::Instance(), field_0xA0).lock();
    boost::shared_ptr<Player::Player> player =
        boost::static_pointer_cast<Player::Player>(character);

    if (player) {
        if (fn_8040CF50(player->field_0x18) > 1.0f) {
            field_0xAC->field_0x18 = player->field_0x18;
        } else {
            field_0xAC->field_0x18 = fn_800796DC(player.get());
        }
        fn_8040CE74(&field_0xAC->field_0x18);
    } else {
        field_0xAC->field_0x18 = Fn8040Vector3(0.0f, 0.0f, -1.0f);
    }
}

void CameraModeLookFront::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *) {}

CameraMode *CameraModeLookFront::Create(const UnkCameraModeParams_8000EBB0 *params, int arg1) {
    return new CameraModeLookFront(params, arg1);
}

int CameraModeLookFront::UnkSlot0() {
    return 0xB;
}
