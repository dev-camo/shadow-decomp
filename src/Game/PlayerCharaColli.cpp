/* Player::PlayerCharaColliImpl and player collision helpers
 * (USA (GUPE8P) 0x800959B0..0x80099658, Japan (GUPJ8P) 0x80095C64..0x800999E8,
 * PAL (GUPP8P) 0x80095CA0..0x80099A24).
 * Class name Player::PlayerCharaColliImpl is from the original RTTI/bind type name; internal
 * helper and static names (FilterCallback, SweepSphere, CheckGroundEffect, ResolveOverlap,
 * s_depeneMargin, s_edgeCliffThreshold) are inferred. Definitions are ordered in reverse address
 * order for MWCC -inline deferred.
 *
 * NonMatching residuals (88/91 USA, 89/92 Japan/PAL functions matched; .sdata2 constants verified
 * identical, 28/540 data bytes paired in report.json):
 * - Player::PlayerCharaColliImpl::PlayerCharaColliImpl: instruction scheduling around the
 *   fn_800C799C arguments (loading m_player->field_0x274 before vs. after the zero-vector stores).
 * - ResolveOverlap: LICM does not hoist &filter (addi r27, r1, 0x90) before the 3-step loop
 *   (173 vs. 174 instructions, frame 0x100 vs. 0x110).
 * - SweepSphere: register swap r29/r30 (it.node vs. hit) and one addi r10, r1, 0x194 schedule
 *   difference (551/551 instructions). */
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerBehaviorChaosControl.h"
#include "Game/PlayerBehaviorWallHang.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/PlayerOption.h"
#include "Game/SharedConstants.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/VehicleCharaColliMove.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8000AD08_near_equal.h"
#include "Game/fn_8005AE20.h"
#include "Game/fn_800979E8.h"
#include "boost/bind.hpp"
#include "layout_check.h"

namespace {

using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;

/* Filter parameter passed through UnkWorld_80020D40::fn_80021E24 / fn_80021CA4 / fn_80021934 to
 * FilterCallback (USA (GUPE8P) 0x80099088). Layout from ctor (0x80097E74) and dtor (0x80097E18). */
struct UnkProbeFilterParam_80097E74 {
    UnkProbeFilterParam_80097E74() {}
    ~UnkProbeFilterParam_80097E74() {}

    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ UnkContainer_80097D98 ignored;
    /* 0x14 */ boost::shared_ptr<Player::PlayerBase> player;
};
CHECK_SIZEOF(UnkProbeFilterParam_80097E74, 0x1C);

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the runtime initializer
 * (__sinit_PlayerCharaColli_cpp at USA (GUPE8P) 0x80099644) that loads 0.02f (0x3CA3D70B,
 * 0.002f * 10.0f) and 60.0f from .sdata2 into .sbss. */
static float s_depeneMargin = UnkStartupFloat_800E2570(0.002f * 10.0f).value;
static float s_edgeCliffThreshold = UnkStartupFloat_800E2570(60.0f).value;

static bool FilterCallback(const UnkProbeFilterRecord *record) {
    const UnkProbeFilterParam_80097E74 *param =
        static_cast<const UnkProbeFilterParam_80097E74 *>(record->context);
    if ((record->flags & param->field_0x4) != 0) {
        return false;
    }
    if (record->target != NULL) {
        for (UnkContainer_80097D98::const_iterator it = param->ignored.begin();
             it != param->ignored.end(); it++) {
            if (record->target == it->get()) {
                return false;
            }
        }
        if (param->player) {
            CharaColliBaseCharInfo *colliInfo =
                dynamic_cast<CharaColliBaseCharInfo *>(record->target);
            if (colliInfo != NULL) {
                boost::shared_ptr<CharInfo> info = fn_800586EC(colliInfo).lock();
                if (info) {
                    int group = info->field_0x5C;
                    if (group == 1 || group == 2) {
                        int playerGroup = param->player->field_0x5C;
                        if (playerGroup != group && playerGroup != 3) {
                            return false;
                        }
                        if (fn_8006CD78(param->player->field_0xA8.field_0x0, 8)) {
                            return false;
                        }
                    }
                }
            }
        }
    }
    return (record->flags & param->field_0x0) != 0;
}

} // namespace

extern "C" int fn_80099080(UnkProbeHit_8001E9BC *hit) {
    return hit->field_0xC.field_0x34;
}

namespace {

static bool SweepSphere(Fn8040Vector3 *outNormal, u32 normalMask, u32 includeMask, u32 excludeMask,
                        const boost::shared_ptr<Player::PlayerBase> &player,
                        Fn8040Vector3 *position, const Fn8040Vector3 *motion,
                        const UnkContainer_80097D98 *ignored, Fn8040Vector3 *outLastMotion,
                        Vehicle::UnkCharaColliMoveRecord_803334A4 *outMoveRecord, int maxSteps) {
    UnkProbeHit_8001E9BC *hit;
    UnkWorld_80020D40 *world = ProbeWorldSingleton::Instance();
    CollisionResultList *hits = NULL;
    CollisionResultList *prevHits = NULL;
    UnkSphere_80021C04 sphere(position, player->field_0x274);
    Fn8040Vector3 curMotion(*motion);
    UnkProbeFilterParam_80097E74 filter;
    filter.field_0x0 = includeMask;
    filter.field_0x4 = excludeMask;
    filter.player = player;
    if (player && player->field_0x248 != NULL) {
        filter.ignored.push_back(fn_800959E0(player->field_0x248));
    }
    if (ignored != NULL) {
        filter.ignored.insert(filter.ignored.end(), ignored->begin(), ignored->end());
    }

    float normalCount = 0.0f;
    Fn8040Vector3 bestNormal(lbl_805E07A0);
    float bestNormalCount = 0.0f;
    if (outMoveRecord != NULL) {
        fn_80333314(outMoveRecord);
    }

    bool hitAny;
    bool keepGoing;
    do {
        keepGoing = false;
        hitAny = false;
        if (outLastMotion != NULL) {
            *outLastMotion = curMotion;
        }
        Fn8040Vector3 stepMotion(curMotion);
        hits = fn_80021934(world, &sphere, &curMotion, 3, 2, prevHits, FilterCallback, &filter, 0);
        if (prevHits != NULL) {
            delete prevHits;
            prevHits = NULL;
        }
        fn_8040CFF8(&sphere.m_center, &curMotion);
        if (hits != NULL) {
            fn_8040CE60(outNormal);
            normalCount = 0.0f;
            Fn8040Vector3 remaining(stepMotion - curMotion);
            Fn8040Vector3 slideMotion(remaining);
            Fn8040Vector3 pushSum;
            pushSum.x = 0.0f;
            pushSum.y = 0.0f;
            pushSum.z = 0.0f;
            float pushCount = 0.0f;
            for (UnkProbeIterator_80027374 it(hits->fn_8001EE04()); it != hits->fn_8001EDEC();
                 fn_80027374(&it, 0)) {
                CollisionResult *node = it.node;
                hit = node->hit;
                bool stopped = false;
                Fn8040Vector3 hitNormal(*fn_800266D4(hit));
                Fn8040Vector3 hitFaceNormal(*fn_8001E9C4(hit));
                float dot = fn_8040CF90(hitNormal, slideMotion);
                if (dot <= 0.0f) {
                    SubtractVector(&slideMotion, fn_80093230(&hitNormal, dot));
                }
                if (!IsNearZero(slideMotion) && fn_8040CF90(slideMotion, *motion) < 0.0f) {
                    fn_8040CE60(&slideMotion);
                    stopped = true;
                }
                if (fn_8040CF90(hitNormal, player->field_0x18) <= 0.0f) {
                    if (!fn_8006CD78(player->field_0xA8.field_0x0, 2) &&
                        fn_8040CF90(player->field_0x18, player->field_0xE8) < 0.0f) {
                        float speed = fn_8040CF50(player->field_0x18);
                        if (!fn_8000A950(speed)) {
                            fn_8040F990(NULL, &player->field_0x18, player->field_0x18, hitNormal);
                            player->field_0x18 = fn_8040CEE8(player->field_0x18) * speed;
                        }
                    } else {
                        fn_8040F990(NULL, &player->field_0x18, player->field_0x18, hitNormal);
                    }
                }
                AddVector(&sphere.m_center, hitNormal * s_depeneMargin);
                if (fn_80099080(hit) == 1) {
                    Fn8040Vector3 diff(sphere.m_center - *fn_8001E9BC(hit));
                    float proj = fn_8040CF90(diff, hitNormal);
                    float targetDist = sphere.m_radius + s_depeneMargin;
                    if (proj >= 0.0f && fn_8040CF2C(diff) < targetDist * targetDist) {
                        Fn8040Vector3 push(hitNormal * (targetDist - proj));
                        fn_8040CFF8(&sphere.m_center, &push);
                        fn_8040CFF8(&pushSum, &push);
                        pushCount += 1.0f;
                    }
                }
                u32 attr = fn_80026588(node) & 0x0FFFFFFF;
                if (!stopped && (attr & normalMask) != 0 &&
                    fn_8040CF90(hitFaceNormal, player->field_0x1C8) >= 0.17364818f) {
                    fn_8040CFF8(outNormal, &hitFaceNormal);
                    normalCount += 1.0f;
                }
                maxSteps--;
                if ((attr & 0x8000) != 0) {
                    player->field_0xA4.Set(0);
                }
                if ((attr & 0x4) != 0) {
                    player->field_0xA4.Set(1);
                }
                if ((attr & 0x20) != 0) {
                    player->field_0xA4.Set(2);
                }
                if ((attr & 0x400) != 0) {
                    player->field_0xA4.Set(4);
                }

                boost::shared_ptr<CharaColliBase> colliBase = fn_800587A0(&node->target).lock();
                boost::weak_ptr<CharInfo> hitCharInfo;
                if (colliBase) {
                    boost::shared_ptr<CharaColliBaseCharInfo> colliCharInfo =
                        boost::dynamic_pointer_cast<CharaColliBaseCharInfo>(colliBase);
                    hitCharInfo = fn_800586EC(colliCharInfo.get());
                }
                if (outMoveRecord != NULL && !hitCharInfo.expired()) {
                    fn_80333354(outMoveRecord, hitCharInfo, fn_800587A0(&node->target),
                                node->field_0xC);
                }
                if (player->field_0x68) {
                    Player::CollisionEventArgs args;
                    args.field_0x0 = player;
                    args.field_0x8 = node;
                    args.field_0xC = hitCharInfo;
                    player->field_0x68(args);
                }
            }
            if (pushCount > 1.0f) {
                Fn8040Vector3 avgPush(pushSum * (1.0f / pushCount));
                fn_8040CE04(&sphere.m_center, &avgPush);
            }
            if (pushCount > 0.0f) {
                float limit = 0.48f * sphere.m_radius;
                if (fn_8040CF2C(pushSum) > limit * limit &&
                    fn_8040CF2C(slideMotion) > limit * limit) {
                    slideMotion = fn_8040CEE8(slideMotion) * limit;
                }
            }
            if (fn_8040CF2C(slideMotion) > 0.001f) {
                keepGoing = true;
                curMotion = slideMotion;
            }
        }
        if (keepGoing) {
            prevHits = hits;
            hits = NULL;
        }
        if (normalCount > 0.0f) {
            bestNormal = *outNormal;
            bestNormalCount = normalCount;
        }
    } while (keepGoing && maxSteps > 0);

    if (hits != NULL) {
        delete hits;
    }
    if (prevHits != NULL) {
        delete prevHits;
    }
    if (normalCount < 1.0f) {
        *outNormal = bestNormal;
        normalCount = bestNormalCount;
    }
    if (normalCount >= 1.0f) {
        hitAny = true;
        fn_8040CE74(outNormal);
    }
    *position = sphere.m_center;
    return hitAny;
}

static void CheckGroundEffect(const boost::shared_ptr<Player::PlayerBase> &player,
                              const Fn8040Vector3 *position) {
    u32 attr = 0;
    u32 kind = 0;
    UnkSegment_80020A20 seg;
    seg.start = *position + player->field_0x1C8 * (player->field_0x274 - 0.1f);
    seg.end = *position - player->field_0x1C8 * (player->field_0x274 - 0.1f);
    Fn8040Vector3 hitPoint;
    Fn8040Vector3 hitNormal;
    float dist = fn_800979E8(player, &hitPoint, &hitNormal, NULL, &attr, &kind, &seg, NULL, 0x24,
                             0x40000, 2);
    if (dist <= 0.0f) {
        seg.start = player->field_0xD0;
        seg.end = *position;
        if (!IsNearZero(seg.start - seg.end)) {
            dist = fn_800979E8(player, &hitPoint, &hitNormal, NULL, &attr, &kind, &seg, NULL, 0x24,
                               0x40000, 2);
        }
    }
    if (dist >= 0.0f) {
        if ((attr & 0x4) != 0) {
            player->field_0xA4.Set(1);
        }
        if ((attr & 0x20) != 0) {
            player->field_0xA4.Set(3);
        }
        if (player->field_0x23C != NULL) {
            fn_800A299C(player->field_0x23C, kind, &hitPoint, &hitNormal);
        }
    }
}

static Fn8040Vector3 ResolveOverlap(const boost::shared_ptr<Player::PlayerBase> &player,
                                    const Fn8040Vector3 *position) {
    UnkWorld_80020D40 *world = ProbeWorldSingleton::Instance();
    UnkProbeFilterParam_80097E74 filter;
    filter.field_0x0 = 0x1A93;
    filter.field_0x4 = 0x40000;
    filter.player = player;

    Fn8040Vector3 pos(*position);
    float radius = player->field_0x274;
    float probeRadius = radius + 1.0f;
    float pushRadius = radius + s_depeneMargin;
    int i = 3;
    do {
        CollisionResultList extraHits;
        UnkSphere_80021C04 sphere(&pos, probeRadius);
        CollisionResultList *hits =
            fn_80021CA4(world, &sphere, 1, 2, FilterCallback, &filter, &extraHits);
        if (hits != NULL) {
            UnkProbeHit_8001E9BC *hit = hits->fn_8002735C()->hit;
            if (fn_80097D0C(hit) < radius) {
                pos = *fn_8001E9BC(hit) + *fn_800266D4(hit) * pushRadius;
                delete hits;
                fn_80026A40(&extraHits);
                continue;
            }
            delete hits;
        }
        bool done = true;
        for (UnkProbeIterator_80027374 it(extraHits.fn_8001EE04()); it != extraHits.fn_8001EDEC();
             fn_80027374(&it, 0)) {
            UnkProbeHit_8001E9BC *hit = it.node->hit;
            UnkSegment_80020A20 seg;
            seg.start = pos;
            seg.end = *fn_8001E9BC(hit);
            CollisionResult *ray = fn_80021E24(world, &seg, 1, 2, FilterCallback, &filter);
            if (ray != NULL) {
                delete ray;
            } else {
                pos = *fn_8001E9BC(hit) + *fn_800266D4(hit) * pushRadius;
                done = false;
                break;
            }
        }
        fn_80026A40(&extraHits);
        if (done) {
            break;
        }
    } while (--i > 0);
    return pos;
}

} // namespace

extern "C" bool fn_80097EB0(Fn8040Vector3 *outPos, Fn8040Vector3 *outNormal,
                            boost::weak_ptr<CharInfo> *outTarget,
                            const boost::shared_ptr<Player::PlayerBase> &player,
                            const Fn8040Vector2 *offsets) {
    UnkSegment_80020A20 seg;
    Fn8040Vector3 forward(fn_800796DC(player.get()));
    Fn8040Vector3 up(player->field_0xE8);
    seg.end = player->m_position + forward * (offsets->x + player->field_0x274);
    seg.start = seg.end + up * offsets->y;

    Fn8040Vector3 movePerp;
    fn_8040F990(&movePerp, NULL, player->m_position - player->field_0xD0, up);
    fn_8040CE04(&seg.start, &movePerp);

    Fn8040Vector3 topNormal;
    float topDist =
        fn_800979E8(player, NULL, &topNormal, NULL, NULL, NULL, &seg, NULL, 1, 0x40000, 2);
    if (fn_8040CF90(topNormal, up) < 0.866f) {
        return false;
    }
    if (topDist >= 0.0f) {
        Fn8040Vector3 dir(seg.end - seg.start);
        dir = fn_8040CEE8(dir) * topDist;
        Fn8040Vector3 topPoint(seg.start + dir);

        seg.start = player->m_position;
        seg.end = seg.start + forward * (offsets->x + player->field_0x274);

        boost::weak_ptr<CharaColliBaseCharInfo> hitColli;
        float wallDist =
            fn_800979E8(player, NULL, outNormal, &hitColli, NULL, NULL, &seg, NULL, -1, 0x40200, 2);
        if (outTarget != NULL) {
            boost::shared_ptr<CharaColliBaseCharInfo> locked = hitColli.lock();
            if (locked) {
                *outTarget = fn_800586EC(locked.get());
            }
        }
        if (wallDist >= 0.0f) {
            dir = seg.start - seg.end;
            float backLen = fn_8040CF50(dir) - wallDist;
            dir = fn_8040CEE8(dir) * backLen;
            *outPos = topPoint + dir;
            return true;
        }
    }
    return false;
}

extern "C" float fn_80097D0C(UnkProbeHit_8001E9BC *hit) {
    return hit->field_0xC.field_0xC;
}

extern "C" float fn_800979E8(const boost::shared_ptr<Player::PlayerBase> &player,
                             Fn8040Vector3 *outPoint, Fn8040Vector3 *outNormal,
                             boost::weak_ptr<CharaColliBaseCharInfo> *outColli, u32 *outAttr,
                             u32 *outKind, const UnkSegment_80020A20 *segment,
                             const UnkContainer_80097D98 *ignored, u32 includeMask, u32 excludeMask,
                             int mode) {
    UnkProbeFilterParam_80097E74 filter;
    filter.field_0x0 = includeMask;
    filter.field_0x4 = excludeMask;
    filter.player = player;
    if (player && player->field_0x248 != NULL) {
        filter.ignored.push_back(fn_800959E0(player->field_0x248));
    }
    if (ignored != NULL) {
        filter.ignored.insert(filter.ignored.end(), ignored->begin(), ignored->end());
    }
    UnkProbeHit_8001E9BC *hit;
    CollisionResult *result =
        fn_80021E24(ProbeWorldSingleton::Instance(), segment, 3, mode, FilterCallback, &filter);
    if (result != NULL) {
        hit = result->hit;
        float dist = fn_80097D0C(hit);
        if (dist <= 0.0f) {
            dist = -1.0f;
        } else {
            if (outPoint != NULL) {
                *outPoint = *fn_8001E9BC(hit);
            }
            if (outNormal != NULL) {
                *outNormal = *fn_800266D4(hit);
            }
            if (outColli != NULL) {
                outColli->reset();
                boost::shared_ptr<CharaColliBase> base = fn_800587A0(&result->target).lock();
                if (base) {
                    *outColli = boost::dynamic_pointer_cast<CharaColliBaseCharInfo>(base);
                }
            }
            if (outAttr != NULL) {
                *outAttr = fn_80026588(result) & 0x0FFFFFFF;
            }
            if (outKind != NULL) {
                *outKind = fn_80026588(result) >> 28;
            }
        }
        delete result;
        return dist;
    }
    return -1.0f;
}

extern "C" float fn_800979A0(const boost::shared_ptr<Player::PlayerBase> &player,
                             const UnkSegment_80020A20 *segment,
                             const UnkContainer_80097D98 *ignored, u32 includeMask, u32 excludeMask,
                             int mode) {
    return fn_800979E8(player, NULL, NULL, NULL, NULL, NULL, segment, ignored, includeMask,
                       excludeMask, mode);
}

extern "C" void fn_8009728C(const boost::shared_ptr<Player::PlayerBase> &player,
                            const UnkContainer_80097D98 *ignored) {
    bool grounded = false;
    player->field_0xA4.Reset(0);
    player->field_0xA4.Reset(4);

    Fn8040Vector3 pos(player->field_0xD0);
    Fn8040Vector3 motion(player->m_position - player->field_0xD0);
    Fn8040Vector3 lastMotion;
    Fn8040Vector3 groundNormal;
    groundNormal.x = 0.0f;
    groundNormal.y = 0.0f;
    groundNormal.z = 0.0f;
    Vehicle::UnkCharaColliMoveRecord_803334A4 moveRecord;

    /* Matching workaround: the original loads both masks from .sdata2 (USA (GUPE8P) lbl_805F2A08 =
     * ~0x40000U and lbl_805F2A0C = 0x8) and executes the runtime and/or; dropping them turns them
     * into immediates and drops fn_8009728C from 100.0% to 98.89%. */
    static const u32 kMask_805F2A08 = ~0x40000U;
    static const u32 kMask_805F2A0C = 0x8;
    u32 normalMask = 1;
    u32 includeMask = 0x1A93;
    includeMask &= kMask_805F2A08;
    if (fn_8006CD78(player->field_0xA8.field_0x0, 2)) {
        includeMask |= kMask_805F2A0C;
    }
    if (fn_8006CD78(player->field_0xA8.field_0x0, 0xD)) {
        normalMask = Player::Behavior::lbl_805E4514 | 1;
    }

    bool hit = SweepSphere(&groundNormal, normalMask, includeMask, 0x40000, player, &pos, &motion,
                           ignored, &lastMotion, NULL, 8);
    if (hit) {
        if (fn_8040CF90(groundNormal, player->field_0x1C8) >= 0.17364818f &&
            fn_8040CF90(groundNormal, motion) <= 0.0f) {
            grounded = true;
        } else {
            groundNormal = player->field_0xF4;
        }
    } else {
        groundNormal = player->field_0xF4;
    }

    if (fn_8006CD78(player->field_0xA8.field_0x0, 0xD)) {
        Fn8040Vector3 downOffset;
        downOffset = player->field_0xF4 * -(fn_8040CF50(motion) + 2.37f * player->field_0x274);
        UnkSegment_80020A20 seg(pos, pos + downOffset);
        Fn8040Vector3 hitPoint;
        if (fn_800979E8(player, &hitPoint, NULL, NULL, NULL, NULL, &seg, NULL, includeMask, 0x40000,
                        2) >= 0.0f) {
            Fn8040Vector3 snapPos(pos);
            Fn8040Vector3 snapMotion;
            snapMotion = hitPoint - snapPos;
            SubtractVector(&snapMotion, fn_8040CEE8(snapMotion) * fn_8005AE20(0.1f));
            Fn8040Vector3 snapNormal;
            if (SweepSphere(&snapNormal, normalMask, includeMask, 0x40000, player, &snapPos,
                            &snapMotion, NULL, NULL, NULL, 1)) {
                pos = snapPos;
                groundNormal = snapNormal;
            }
        }
    } else {
        Fn8040Vector3 upDir;
        upDir = player->field_0x1C8;
        Fn8040Vector3 downOffset;
        downOffset = upDir * -(fn_8040CF50(motion) + 2.37f * player->field_0x274);
        UnkSegment_80020A20 seg(pos, pos + downOffset);
        Fn8040Vector3 hitPoint;
        float dist = fn_800979E8(player, &hitPoint, NULL, NULL, NULL, NULL, &seg, NULL, includeMask,
                                 0x40000, 2);
        downOffset = hitPoint - pos;
        SubtractVector(&downOffset, fn_8040CEE8(downOffset) * fn_8005AE20(0.1f));
        if (dist < 0.0f) {
            dist = 100000.0f;
        }
        bool canSnap = false;
        if (!(dist > fn_8040CF50(motion) + 2.37f * player->field_0x274)) {
            if (dist <= 2.0f * player->field_0x274) {
                canSnap = true;
            } else {
                UnkSegment_80020A20 backSeg;
                Fn8040Vector3 backStep;
                float rSq = player->field_0x274 * player->field_0x274;
                if (fn_8040CF2C(lastMotion) < rSq) {
                    backStep = fn_8040CEE8(lastMotion) * player->field_0x274;
                } else {
                    backStep = lastMotion;
                }
                backSeg.start = pos - upDir * (0.5f * (dist + player->field_0x274));
                backSeg.end = backSeg.start - backStep;
                Fn8040Vector3 backPoint;
                Fn8040Vector3 backNormal;
                if (fn_800979E8(player, &backPoint, &backNormal, NULL, NULL, NULL, &backSeg, NULL,
                                includeMask, 0x40000, 2) > 0.0f &&
                    fn_8040CF90(backNormal, upDir) > 0.17364818f) {
                    canSnap = true;
                }
            }
        }
        if ((fn_8006CD78(player->field_0xA8.field_0x0, 2) || hit) && canSnap) {
            Fn8040Vector3 snapPos(pos);
            Fn8040Vector3 snapNormal(groundNormal);
            if (SweepSphere(&snapNormal, normalMask, includeMask, 0x40000, player, &snapPos,
                            &downOffset, NULL, NULL, &moveRecord, 1) &&
                fn_8040CF90(snapNormal, player->field_0x1C8) >= 0.17364818f) {
                pos = snapPos;
                groundNormal = snapNormal;
                grounded = true;
            }
        } else {
            grounded = false;
        }
    }

    pos = ResolveOverlap(player, &pos);
    CheckGroundEffect(player, &pos);
    player->m_position = pos;
    if (grounded) {
        player->field_0xA8.Set(2);
    } else {
        player->field_0xA8.Reset(2);
    }
    if (fn_8006CD78(player->field_0xA8.field_0x0, 0x36)) {
        groundNormal = player->field_0x1C8;
    }
    fn_8009339C(player, &groundNormal);
    if (!fn_8006CD78(player->field_0xA8.field_0x0, 0x37) && !fn_80096E20(NULL, player)) {
        fn_80078E00(player.get(), moveRecord);
    }
}

extern "C" bool fn_80097050(const Fn8040Vector3 *position) {
    UnkWorld_80020D40 *probeWorld = ProbeWorldSingleton::Instance();
    UnkWorld_80021B08 *colliWorld = WorldSingleton::Instance();
    UnkBitFlags_80014E04 flags;
    flags.Clear();

    UnkSphere_80021C04 sphere(position, 15.0f);
    CollisionResultList *hits = fn_80021CA4(probeWorld, &sphere, 2, 0, NULL, NULL, NULL);
    if (hits != NULL) {
        for (UnkProbeIterator_80027374 it(hits->fn_8001EE04()); it != hits->fn_8001EDEC();
             fn_80027374(&it, 0)) {
            boost::shared_ptr<CharaColliBase> base = fn_800587A0(&it.node->target).lock();
            if (base) {
                boost::shared_ptr<CharInfo> info =
                    fn_800C4568(colliWorld, boost::weak_ptr<CharaColliBase>(base)).lock();
                if (info) {
                    switch (info->GetField0x50()) {
                    case 0x6F:
                        flags.Set(6);
                        break;
                    case 0x70:
                        flags.Set(5);
                        break;
                    case 0x71:
                        flags.Set(7);
                        break;
                    }
                }
            }
        }
        delete hits;
    }
    if (flags.Test(7)) {
        return false;
    }
    return true;
}

extern "C" bool fn_80096E20(Fn8040Vector3 *outPos,
                            const boost::shared_ptr<Player::PlayerBase> &player) {
    UnkSegment_80020A20 seg;
    if (!player->field_0x22C->fn_800A7EEC(1)) {
        return false;
    }
    if (fn_8006CD78(player->field_0xA8.field_0x0, 0x2E)) {
        return false;
    }
    if (player->field_0xA4.Test(4)) {
        return false;
    }
    fn_80079860(player.get());
    if (!player->field_0x278->field_0x24 ||
        player->field_0x278->field_0x20 >= s_edgeCliffThreshold) {
        if (fn_8040CF2C(player->field_0x18) > 10000.0f) {
            Fn8040Vector3 down(player->field_0xF4 * -(0.2f + player->field_0x274));
            seg.start = player->m_position + down;
            seg.end = player->field_0xD0 + down;
            float dist =
                fn_800979E8(player, NULL, NULL, NULL, NULL, NULL, &seg, NULL, 0x1A93, 0x40000, 2);
            if (dist > 0.0f) {
                Fn8040Vector3 back(seg.end - seg.start);
                float backLen = fn_8040CF50(back);
                dist += 1.0f;
                if (dist > backLen) {
                    dist = backLen;
                }
                back = fn_8040CEE8(back) * dist;
                if (outPos != NULL) {
                    *outPos = player->m_position + back;
                }
                return true;
            }
        }
    }
    return false;
}

extern "C" bool fn_80096D3C(const boost::shared_ptr<Player::PlayerBase> &player, float height) {
    UnkSegment_80020A20 seg;
    seg.start = player->m_position;
    seg.end = player->m_position + fn_80079698(player.get()) * height;
    float dist = fn_800979E8(player, NULL, NULL, NULL, NULL, NULL, &seg, NULL, 0x1A93, 0x40000, 2);
    if (dist < 0.0f || dist > height) {
        return true;
    }
    return false;
}

#ifndef VERSION_GUPE8P
extern "C" bool fn_80096FF0(const boost::shared_ptr<Player::PlayerBase> &player, float height) {
    UnkSegment_80020A20 seg;
    seg.start = player->m_position;
    seg.end = player->m_position + player->field_0xE8 * height;
    float dist = fn_800979E8(player, NULL, NULL, NULL, NULL, NULL, &seg, NULL, 0x1A93, 0x40000, 2);
    if (dist < 0.0f || dist > height) {
        return true;
    }
    return false;
}
#endif

namespace Player {

class PlayerCharaColliImpl {
  public:
    explicit PlayerCharaColliImpl(const boost::shared_ptr<PlayerBase> &player);
    ~PlayerCharaColliImpl();

    void fn_800965A4();
    void fn_80096570();
    void fn_800964BC(bool enable);
    int fn_8009643C();
    void fn_80096008();
    void fn_80095FE4(const boost::weak_ptr<CharInfo> &info);
    void fn_80095FC0();
    boost::weak_ptr<CharInfo> fn_80095F9C();
    boost::shared_ptr<CharaColliBase> fn_80095F78();
    boost::weak_ptr<CharaColliAttack> fn_80095F54();
    void fn_80095C24(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x08 */ boost::weak_ptr<CharInfo> field_0x8;
    /* 0x10 */ boost::weak_ptr<CharInfo> field_0x10;
    /* 0x18 */ boost::shared_ptr<CharaColliBase> field_0x18;
    /* 0x20 */ boost::weak_ptr<CharaColliAttack> field_0x20;
    /* 0x28 */ int field_0x28;
};
CHECK_SIZEOF(PlayerCharaColliImpl, 0x2C);

PlayerCharaColliImpl::PlayerCharaColliImpl(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player), field_0x28(0) {
    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    field_0x18 = fn_800C799C(world, Fn8040Vector3(0.0f, 0.0f, 0.0f), lbl_805E07B8, 0, 0x302, 2, 0,
                             boost::weak_ptr<CharInfo>(m_player), lbl_805E07A0, &lbl_805E07B8, 0,
                             10.0f, 1.1f * m_player->field_0x274);
    field_0x20 = fn_800C4374(world, field_0x18);
    boost::shared_ptr<CharaColliAttack> attack = field_0x20.lock();
    if (attack) {
        attack->fn_80096B64(0, boost::bind(&PlayerCharaColliImpl::fn_80095C24, this, _1));
    }
    fn_80096570();
}

/* Matching workaround: auto_inline around this destructor (same pattern as
 * CharaColliMove::Impl::~Impl and WeaponStickBaseImpl::~WeaponStickBaseImpl). */
#pragma auto_inline on
PlayerCharaColliImpl::~PlayerCharaColliImpl() {
    if (field_0x18) {
        fn_800C78B0(WorldSingleton::Instance(), &field_0x18);
    }
}
#pragma auto_inline reset

void PlayerCharaColliImpl::fn_800965A4() {
    field_0x18->UnkSlot1(-1);
}

void PlayerCharaColliImpl::fn_80096570() {
    field_0x18->UnkSlot2(-1);
}

void PlayerCharaColliImpl::fn_800964BC(bool enable) {
    boost::shared_ptr<CharaColliAttack> attack = field_0x20.lock();
    if (attack) {
        if (enable) {
            field_0x28++;
        } else {
            field_0x28--;
        }
        if (field_0x28 > 0) {
            attack->field_0x3C = 2;
        } else {
            attack->field_0x3C = 0;
        }
    }
}

int PlayerCharaColliImpl::fn_8009643C() {
    boost::shared_ptr<CharaColliAttack> attack = field_0x20.lock();
    if (attack) {
        return attack->field_0x3C;
    }
    return 0;
}

void PlayerCharaColliImpl::fn_80096008() {
    m_player->field_0xA4.Reset(5);
    m_player->field_0xA4.Reset(6);
    m_player->field_0xA4.Reset(7);
    m_player->field_0xA4.Reset(8);
    m_player->field_0xA4.Reset(9);

    float bestDistSq;
    float radius;
    {
        CollisionResultList *hitList = field_0x18->GetHits();
        UnkWorld_80021B08 *world = WorldSingleton::Instance();
        boost::shared_ptr<CharInfo> filterInfo = field_0x10.lock();
        field_0x8.reset();

        for (UnkProbeIterator_80027374 it(hitList->fn_8001EE04()); it != hitList->fn_8001EDEC();
             fn_80027374(&it, 0)) {
            boost::weak_ptr<CharaColliBase> colliWeak = fn_800587A0(&it.node->target);
            boost::shared_ptr<CharInfo> info = fn_800C4568(world, colliWeak).lock();
            if (info && !m_player->field_0x254->fn_80095EC4(info)) {
                switch (info->GetField0x50()) {
                case 0x6F:
                    m_player->field_0xA4.Set(6);
                    break;
                case 0x70:
                    m_player->field_0xA4.Set(5);
                    break;
                case 0x71:
                    m_player->field_0xA4.Set(7);
                    break;
                case 0x72:
                    break;
                case 0x73:
                    m_player->field_0xA4.Set(8);
                    break;
                case 0x74:
                    m_player->field_0xA4.Set(9);
                    break;
                default:
                    if (filterInfo) {
                        if (filterInfo == info) {
                            field_0x8 = info;
                        }
                    } else {
                        float distSq = fn_8040D180(info->m_position, m_player->m_position);
                        if (field_0x8.expired() || bestDistSq > distSq) {
                            switch (info->GetField0x50()) {
                            case 0x1B:
                            case 0x33:
                            case 0x34:
                            case 0x86:
                                field_0x8 = info;
                                bestDistSq = distSq;
                                break;
                            }
                        }
                    }
                    break;
                }
            }
        }
    }

    Fn8040Vector3 midPos((m_player->m_position + m_player->field_0xD0) * 0.5f);
    Fn8040Vector3 delta(m_player->m_position - m_player->field_0xD0);
    Fn8040Vector2 angles = fn_8040F760(delta);
    UnkRotation3 rot;
    rot.x = angles.x;
    rot.y = angles.y;
    rot.z = 0.0f;
    field_0x18->SetPosition(&midPos);
    field_0x18->SetRotation(rot);
    radius = m_player->field_0x274;
    field_0x18->SetSize(1.1f * radius, -2, 0.0f, fn_8040CF50(delta) / 2.0f);
}

void PlayerCharaColliImpl::fn_80095FE4(const boost::weak_ptr<CharInfo> &info) {
    field_0x10 = info;
}

void PlayerCharaColliImpl::fn_80095FC0() {
    field_0x10.reset();
}

boost::weak_ptr<CharInfo> PlayerCharaColliImpl::fn_80095F9C() {
    return field_0x8;
}

boost::shared_ptr<CharaColliBase> PlayerCharaColliImpl::fn_80095F78() {
    return field_0x18;
}

boost::weak_ptr<CharaColliAttack> PlayerCharaColliImpl::fn_80095F54() {
    return field_0x20;
}

void PlayerCharaColliImpl::fn_80095C24(
    SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    boost::shared_ptr<CharaColliAttack> attacker = param.field_0x0.lock();
    if (attacker) {
        boost::shared_ptr<CharInfo> owner = attacker->m_owner.lock();
        if (owner) {
            if (owner == m_player || m_player->field_0x254->fn_80095EC4(owner)) {
                param.field_0x54 = 8;
                return;
            }
            if (owner->field_0x5C == 2) {
                param.field_0x54 = 8;
                return;
            }
            switch (m_player->GetField0x5C()) {
            case 2:
                if (owner->field_0x5C == 1) {
                    param.field_0x54 = 8;
                    return;
                }
                break;
            case 3:
                if (owner->field_0x5C == 3) {
                    param.field_0x54 = 8;
                    return;
                }
                /* fall through */
            default:
                if (fn_8009643C() == 2 && attacker->field_0x38 == 3) {
                    param.field_0x54 = 5;
                    return;
                }
                break;
            }
            if (m_player->field_0x64 == 0xD) {
                fn_8020642C(owner, 0x70);
            }
        }
    }
    /* Unchecked contract: when flag 0x21 is set, the original dereferences the locked attacker
     * without a null test (USA (GUPE8P) 0x80095E2C-0x80095E30). */
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x21) && (attacker->field_0x40 & 0x200) != 0) {
        param.field_0x54 = 8;
        return;
    }
    if (param.field_0x50 > 0.0f) {
        m_player->fn_801DC980(new DamageCommand(10.0f, param.field_0x34, 4));
    }
    param.field_0x54 = 1;
}

} // namespace Player

UnkObject_80095BD4::UnkObject_80095BD4(const boost::shared_ptr<Player::PlayerBase> &player)
    : field_0x0(new Player::PlayerCharaColliImpl(player)) {}

UnkObject_80095BD4::~UnkObject_80095BD4() {}

extern "C" void fn_80095AF4(UnkObject_80095BD4 *object) {
    object->field_0x0->fn_800965A4();
}

extern "C" void fn_80095AD0(UnkObject_80095BD4 *object) {
    object->field_0x0->fn_80096570();
}

extern "C" void fn_80095AAC(UnkObject_80095BD4 *object, bool enable) {
    object->field_0x0->fn_800964BC(enable);
}

extern "C" void fn_80095A88(UnkObject_80095BD4 *object) {
    object->field_0x0->fn_80096008();
}

extern "C" void fn_80095A64(UnkObject_80095BD4 *object, const boost::weak_ptr<CharInfo> &info) {
    object->field_0x0->fn_80095FE4(info);
}

extern "C" void fn_80095A40(UnkObject_80095BD4 *object) {
    object->field_0x0->fn_80095FC0();
}

extern "C" boost::weak_ptr<CharInfo> fn_80095A10(UnkObject_80095BD4 *object) {
    return object->field_0x0->fn_80095F9C();
}

extern "C" boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase>
fn_800959E0(UnkObject_80095BD4 *object) {
    return object->field_0x0->fn_80095F78();
}

extern "C" boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
fn_800959B0(UnkObject_80095BD4 *object) {
    return object->field_0x0->fn_80095F54();
}
