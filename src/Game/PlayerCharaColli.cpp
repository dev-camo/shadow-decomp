/* Player::PlayerCharaColli, its implementation and player collision helpers (USA (GUPE8P)
 * 0x800959B0..0x80099658, Japan (GUPJ8P) 0x80095C64..0x800999E8, PAL (GUPP8P)
 * 0x80095CA0..0x80099A24). Class name Player::PlayerCharaColliImpl is from the original RTTI/bind
 * type name; internal helper and static names (FilterCallback, SweepSphere, CheckGroundEffect,
 * ResolveOverlap, s_depeneMargin, s_edgeCliffThreshold) are inferred. Definitions are ordered in
 * reverse address order for MWCC -inline deferred. */

/* Included first: this compiler emits a file's template functions in the order in which it read
 * them, and the original has bind (USA 0x80099248) before the list's choose_insert (0x80099328). */
#include "boost/bind.hpp"

#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GroundRecord.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCharaColli.h"
#include "Game/CharCommonCommand.h"
#include "Game/PlayerBehaviorWallHang.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/PlayerOption.h"
#include "Game/SharedConstants.h"
#include "Game/CollisionManager.h"
#include "Game/CharaColliManager.h"
#include "Game/CharaColliMoveRecord.h"
#include "Game/NearZero.h"
#include "Game/ScoreData.h"
#include "layout_check.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionManager;
using SonicteamUSA::System::Collision::CollisionResultIterator;

namespace {

using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;

/* What the queries pass to FilterCallback (name inferred; constructor at USA (GUPE8P) 0x80097E74,
 * destructor 0x80097E18). */
struct CollisionFilterParam {
    /* 0x00 */ u32 includeMask;
    /* 0x04 */ u32 excludeMask;
    /* 0x08 */ CharaColliList ignored;
    /* 0x14 */ boost::shared_ptr<Player::PlayerBase> player;
};
CHECK_SIZEOF(CollisionFilterParam, 0x1C);

/* How far a hit pushes the sphere out, and how deep it has to go down at a cliff (names
 * inferred). */
static const float s_depeneMargin = MetersToUnits(0.002f);
static const float s_edgeCliffThreshold = MetersToUnits(6.0f);

/* Decides whether a collision counts: it has an attribute of includeMask and none of excludeMask,
 * and it is not in the list of those to ignore. A player passes through partners and a partner
 * through players; during a grind either passes through both. */
static bool FilterCallback(const CollisionFilterRecord *record) {
    const CollisionFilterParam *param =
        reinterpret_cast<const CollisionFilterParam *>(record->context);
    if ((record->flags & param->excludeMask) != 0) {
        return false;
    }
    if (record->target != NULL) {
        for (CharaColliList::const_iterator it = param->ignored.begin(); it != param->ignored.end();
             it++) {
            if (record->target == it->get()) {
                return false;
            }
        }
        if (param->player) {
            CharaColliBaseCharInfo *colliInfo =
                dynamic_cast<CharaColliBaseCharInfo *>(record->target);
            if (colliInfo != NULL) {
                boost::shared_ptr<CharInfo> info = colliInfo->GetOwner().lock();
                if (info) {
                    CharInfo::Category category = info->GetCategory();
                    if (category == CharInfo::CATEGORY_PLAYER ||
                        category == CharInfo::CATEGORY_NPC) {
                        CharInfo::Category playerCategory = param->player->GetCategory();
                        if (playerCategory != category &&
                            playerCategory != CharInfo::CATEGORY_ENEMY) {
                            return false;
                        }
                        if (param->player->m_status.Test(Player::PlayerStatus::Grind)) {
                            return false;
                        }
                    }
                }
            }
        }
    }
    return (record->flags & param->includeMask) != 0;
}

/* Moves the player's sphere from position along motion. It slides along what it meets, in passes
 * that each take what is left of the motion; maxSteps counts the hits and is checked only between
 * the passes. The player loses the velocity into each surface, but while falling it keeps the speed
 * and only changes direction. The surfaces set the player's touch flags, and each hit goes to
 * m_collisionEventHandler.
 *
 * Returns whether the sphere met ground: a surface with an attribute of normalMask whose face is
 * within 80 degrees of the player's normal. outNormal becomes the mean normal of the ground in the
 * last pass that met any, or zero. outLastMotion receives the motion of the last pass and
 * outMoveRecord the last character or object that was met; both may be null. */
static bool SweepSphere(Vector3 *outNormal, u32 normalMask, u32 includeMask, u32 excludeMask,
                        const boost::shared_ptr<Player::PlayerBase> &player, Vector3 *position,
                        const Vector3 &motion, const CharaColliList *ignored,
                        Vector3 *outLastMotion, CharaColliMoveRecord *outMoveRecord, int maxSteps) {
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    CollisionResultList *hits = NULL;
    CollisionResultList *prevHits = NULL;
    UnkSphere_80021C04 sphere(position, player->GetRadius());
    Vector3 curMotion(motion);
    CollisionFilterParam filterParam;
    filterParam.includeMask = includeMask;
    filterParam.excludeMask = excludeMask;
    filterParam.player = player;
    if (player && player->m_charaColli != NULL) {
        filterParam.ignored.push_back(player->m_charaColli->GetCollision());
    }
    if (ignored != NULL) {
        filterParam.ignored.insert(filterParam.ignored.end(), ignored->begin(), ignored->end());
    }

    float normalCount = 0.0f;
    Vector3 bestNormal(g_zeroVector);
    float bestNormalCount = 0.0f;
    if (outMoveRecord != NULL) {
        outMoveRecord->ClearTarget();
    }

    bool hitAny;
    bool keepGoing;
    do {
        keepGoing = false;
        hitAny = false;
        if (outLastMotion != NULL) {
            *outLastMotion = curMotion;
        }
        Vector3 stepMotion(curMotion);
        hits = collisionManager->FindHitsAlongMotion(
            &sphere, &curMotion, COLLISION_QUERY_ALL, CULLING_GROUP_PLAYER, prevHits,
            FilterCallback, reinterpret_cast<std::intptr_t>(&filterParam), false);
        if (prevHits != NULL) {
            delete prevHits;
            prevHits = NULL;
        }
        sphere.m_center += curMotion;
        if (hits != NULL) {
            outNormal->Clear();
            normalCount = 0.0f;
            Vector3 remaining(stepMotion - curMotion);
            Vector3 slideMotion(remaining);
            Vector3 pushSum;
            pushSum.x = 0.0f;
            pushSum.y = 0.0f;
            pushSum.z = 0.0f;
            float pushCount = 0.0f;
            for (CollisionResultIterator it(hits->Begin()); it != hits->End(); it++) {
                CollisionResult *node = *it;
                CollisionDetail *detail = node->GetDetail();
                bool stopped = false;
                Vector3 hitNormal(detail->GetNormal());
                Vector3 hitFaceNormal(detail->GetFaceNormal());
                float dot = Dot(hitNormal, slideMotion);
                if (dot <= 0.0f) {
                    slideMotion -= dot * hitNormal;
                }
                if (!IsNearZero(slideMotion) && Dot(slideMotion, motion) < 0.0f) {
                    slideMotion.Clear();
                    stopped = true;
                }
                if (Dot(hitNormal, player->m_velocity) <= 0.0f) {
                    if (!player->m_status.Test(Player::PlayerStatus::OnGround) &&
                        Dot(player->m_velocity, player->m_worldUp) < 0.0f) {
                        float speed = player->m_velocity.Length();
                        if (!IsNearZero(speed)) {
                            SplitVector(NULL, &player->m_velocity, player->m_velocity, hitNormal);
                            player->m_velocity = player->m_velocity.Normalized() * speed;
                        }
                    } else {
                        SplitVector(NULL, &player->m_velocity, player->m_velocity, hitNormal);
                    }
                }
                sphere.m_center += hitNormal * s_depeneMargin;
                if (detail->GetContact() == COLLISION_CONTACT_OVERLAPPING) {
                    Vector3 diff(sphere.m_center - detail->GetPoint());
                    float proj = Dot(diff, hitNormal);
                    float targetDist = sphere.m_radius + s_depeneMargin;
                    if (proj >= 0.0f && diff.LengthSquared() < targetDist * targetDist) {
                        Vector3 push(hitNormal * (targetDist - proj));
                        sphere.m_center += push;
                        pushSum += push;
                        pushCount += 1.0f;
                    }
                }
                u32 attr = node->GetRangeAttr();
                if (!stopped && (attr & normalMask) != 0 &&
                    Dot(hitFaceNormal, player->m_normal) >= 0.17364818f) {
                    *outNormal += hitFaceNormal;
                    normalCount += 1.0f;
                }
                maxSteps--;
                if ((attr & 0x8000) != 0) {
                    player->m_touchFlags.Set(Player::PlayerTouch::Loop);
                }
                if ((attr & 0x4) != 0) {
                    player->m_touchFlags.Set(Player::PlayerTouch::Damage);
                }
                if ((attr & 0x20) != 0) {
                    player->m_touchFlags.Set(Player::PlayerTouch::Dead);
                }
                if ((attr & 0x400) != 0) {
                    player->m_touchFlags.Set(Player::PlayerTouch::NoCliffCheck);
                }

                boost::shared_ptr<CharaColliBase> colliBase = node->GetTarget().lock();
                boost::weak_ptr<CharInfo> hitCharInfo;
                if (colliBase) {
                    boost::shared_ptr<CharaColliBaseCharInfo> colliCharInfo =
                        boost::dynamic_pointer_cast<CharaColliBaseCharInfo>(colliBase);
                    hitCharInfo = colliCharInfo->GetOwner();
                }
                if (outMoveRecord != NULL && !hitCharInfo.expired()) {
                    outMoveRecord->Set(hitCharInfo, node->GetTarget(), node->m_range);
                }
                if (player->m_collisionEventHandler) {
                    Player::CollisionEventArgs args;
                    args.player = player;
                    args.result = node;
                    args.charInfo = hitCharInfo;
                    player->m_collisionEventHandler(args);
                }
            }
            if (pushCount > 1.0f) {
                Vector3 avgPush(pushSum * (1.0f / pushCount));
                sphere.m_center -= avgPush;
            }
            if (pushCount > 0.0f) {
                float limit = 0.48f * sphere.m_radius;
                if (pushSum.LengthSquared() > limit * limit &&
                    slideMotion.LengthSquared() > limit * limit) {
                    slideMotion = slideMotion.Normalized() * limit;
                }
            }
            if (slideMotion.LengthSquared() > 0.001f) {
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
        outNormal->Normalize();
    }
    *position = sphere.m_center;
    return hitAny;
}

/* Looks for a surface that hurts or kills (attribute 0x4 or 0x20), first inside the player's sphere
 * along the ground's normal, then on the way from the previous position. With one it sets the touch
 * flag Damage or FallDead and starts the effect of that kind of ground. */
static void CheckGroundEffect(const boost::shared_ptr<Player::PlayerBase> &player,
                              const Vector3 &position) {
    u32 attr = 0;
    u32 kind = 0;
    Line seg;
    seg.start = position + player->m_normal * (player->GetRadius() - 0.1f);
    seg.end = position - player->m_normal * (player->GetRadius() - 0.1f);
    Vector3 hitPoint;
    Vector3 hitNormal;
    float dist = FindLineHit(player, &hitPoint, &hitNormal, NULL, &attr, &kind, seg, NULL, 0x24,
                             0x40000, CULLING_GROUP_PLAYER);
    if (dist <= 0.0f) {
        seg.start = player->m_previousPosition;
        seg.end = position;
        if (!IsNearZero(seg.start - seg.end)) {
            dist = FindLineHit(player, &hitPoint, &hitNormal, NULL, &attr, &kind, seg, NULL, 0x24,
                               0x40000, CULLING_GROUP_PLAYER);
        }
    }
    if (dist >= 0.0f) {
        if ((attr & 0x4) != 0) {
            player->m_touchFlags.Set(Player::PlayerTouch::Damage);
        }
        if ((attr & 0x20) != 0) {
            player->m_touchFlags.Set(Player::PlayerTouch::FallDead);
        }
        if (player->m_effect != NULL) {
            player->m_effect->CreateContactEffect(kind, &hitPoint, &hitNormal);
        }
    }
}

/* Returns where the player's sphere has to go from position so that it overlaps nothing. In up to
 * three rounds it is put in front of the nearest surface that is closer than the radius or, without
 * one, in front of a surface that it is behind of, if no block of the stage is in between. */
static Vector3 ResolveOverlap(const boost::shared_ptr<Player::PlayerBase> &player,
                              const Vector3 &position) {
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    CollisionFilterParam filterParam;
    filterParam.includeMask = 0x1A93;
    filterParam.excludeMask = 0x40000;
    filterParam.player = player;

    Vector3 pos(position);
    float radius = player->m_radius;
    float probeRadius = radius;
    probeRadius += 1.0f;
    float pushRadius = radius + s_depeneMargin;
    for (int i = 3; i > 0; i--) {
        CollisionResultList extraHits;
        UnkSphere_80021C04 sphere(&pos, probeRadius);
        CollisionResultList *hits = collisionManager->FindHits(
            &sphere, COLLISION_QUERY_LAND, CULLING_GROUP_PLAYER, FilterCallback,
            reinterpret_cast<std::intptr_t>(&filterParam), &extraHits);
        if (hits != NULL) {
            CollisionDetail *detail = hits->GetFirst()->GetDetail();
            if (detail->GetDistance() < radius) {
                pos = detail->GetPoint() + detail->GetNormal() * pushRadius;
                delete hits;
                extraHits.Clear();
                continue;
            }
            delete hits;
        }
        bool done = true;
        for (CollisionResultIterator it(extraHits.Begin()); it != extraHits.End(); it++) {
            CollisionDetail *detail = (*it)->GetDetail();
            Line seg;
            seg.start = pos;
            seg.end = detail->GetPoint();
            CollisionResult *ray = collisionManager->FindNearestHit(
                &seg, COLLISION_QUERY_LAND, CULLING_GROUP_PLAYER, FilterCallback,
                reinterpret_cast<std::intptr_t>(&filterParam));
            if (ray != NULL) {
                delete ray;
            } else {
                pos = detail->GetPoint() + detail->GetNormal() * pushRadius;
                done = false;
                break;
            }
        }
        extraHits.Clear();
        if (done) {
            break;
        }
    }
    return pos;
}

} // namespace

bool FindHangEdge(Vector3 *outPos, Vector3 *outNormal, boost::weak_ptr<CharInfo> *outTarget,
                  const boost::shared_ptr<Player::PlayerBase> &player, const Vector2 &offsets) {
    Line seg;
    Vector3 forward(player->GetForward());
    Vector3 up(player->m_worldUp);
    seg.end = player->m_position + forward * (offsets.x + player->GetRadius());
    seg.start = seg.end + up * offsets.y;

    /* Start higher by the way that the player fell in this frame, so that it does not miss the
     * edge. */
    Vector3 verticalMotion;
    SplitVector(&verticalMotion, NULL, player->m_position - player->m_previousPosition, up);
    seg.start -= verticalMotion;

    Vector3 topNormal;
    //! @bug The original tests topNormal before it knows whether there was a hit, and without one
    //! nothing has set it (USA (GUPE8P) 0x80097FE0-0x80098010). The result is false either way.
    //! Builds without SHADOW_MATCHING start with zero.
#ifndef SHADOW_MATCHING
    topNormal.Clear();
#endif
    float topDist = FindLineHit(player, NULL, &topNormal, NULL, NULL, NULL, seg, NULL, 1, 0x40000,
                                CULLING_GROUP_PLAYER);
    if (Dot(topNormal, up) < 0.866f) {
        return false;
    }
    if (topDist >= 0.0f) {
        Vector3 dir(seg.end - seg.start);
        dir = dir.Normalized() * topDist;
        Vector3 topPoint(seg.start + dir);

        seg.start = player->m_position;
        seg.end = seg.start + forward * (offsets.x + player->GetRadius());

        boost::weak_ptr<CharaColliBaseCharInfo> hitColli;
        float wallDist = FindLineHit(player, NULL, outNormal, &hitColli, NULL, NULL, seg, NULL, -1,
                                     0x40200, CULLING_GROUP_PLAYER);
        if (outTarget != NULL) {
            boost::shared_ptr<CharaColliBaseCharInfo> locked = hitColli.lock();
            if (locked) {
                *outTarget = locked->GetOwner();
            }
        }
        if (wallDist >= 0.0f) {
            dir = seg.start - seg.end;
            float backLen = dir.Length() - wallDist;
            dir = dir.Normalized() * backLen;
            *outPos = topPoint + dir;
            return true;
        }
    }
    return false;
}

float FindLineHit(const boost::shared_ptr<Player::PlayerBase> &player, Vector3 *outPoint,
                  Vector3 *outNormal, boost::weak_ptr<CharaColliBaseCharInfo> *outColli,
                  u32 *outAttribute, u32 *outKind, const Line &segment,
                  const CharaColliList *ignored, u32 includeMask, u32 excludeMask, int group) {
    CollisionFilterParam filterParam;
    filterParam.includeMask = includeMask;
    filterParam.excludeMask = excludeMask;
    filterParam.player = player;
    if (player && player->m_charaColli != NULL) {
        filterParam.ignored.push_back(player->m_charaColli->GetCollision());
    }
    if (ignored != NULL) {
        filterParam.ignored.insert(filterParam.ignored.end(), ignored->begin(), ignored->end());
    }
    CollisionResult *result = CollisionManagerSingleton::Instance()->FindNearestHit(
        &segment, COLLISION_QUERY_ALL, group, FilterCallback,
        reinterpret_cast<std::intptr_t>(&filterParam));
    if (result != NULL) {
        CollisionDetail *detail = result->GetDetail();
        float dist = detail->GetDistance();
        if (dist <= 0.0f) {
            dist = -1.0f;
        } else {
            if (outPoint != NULL) {
                *outPoint = detail->GetPoint();
            }
            if (outNormal != NULL) {
                *outNormal = detail->GetNormal();
            }
            if (outColli != NULL) {
                outColli->reset();
                boost::shared_ptr<CharaColliBase> base = result->GetTarget().lock();
                if (base) {
                    *outColli = boost::dynamic_pointer_cast<CharaColliBaseCharInfo>(base);
                }
            }
            if (outAttribute != NULL) {
                *outAttribute = result->GetRangeAttr();
            }
            if (outKind != NULL) {
                *outKind = result->GetSurfaceKind();
            }
        }
        delete result;
        return dist;
    }
    return -1.0f;
}

float GetHitDistance(const boost::shared_ptr<Player::PlayerBase> &player, const Line &segment,
                     const CharaColliList *ignored, u32 includeMask, u32 excludeMask, int group) {
    return FindLineHit(player, NULL, NULL, NULL, NULL, NULL, segment, ignored, includeMask,
                       excludeMask, group);
}

void MoveWithCollision(const boost::shared_ptr<Player::PlayerBase> &player,
                       const CharaColliList *ignored) {
    bool grounded = false;
    player->m_touchFlags.Reset(Player::PlayerTouch::Loop);
    player->m_touchFlags.Reset(Player::PlayerTouch::NoCliffCheck);

    Vector3 pos(player->m_previousPosition);
    Vector3 motion(player->m_position - player->m_previousPosition);
    Vector3 lastMotion;
    Vector3 groundNormal;
    groundNormal.x = 0.0f;
    groundNormal.y = 0.0f;
    groundNormal.z = 0.0f;
    CharaColliMoveRecord moveRecord;

    /* Matching workaround: the original loads both masks from memory (USA (GUPE8P) 0x805F2A08 and
     * 0x805F2A0C). Written as numbers in the two expressions below they become part of the
     * instructions. The names are inferred. Revisit when the original's constants for the
     * attributes are known. */
    static const u32 kNotPassable = ~0x40000U;
    static const u32 kSolidOnGround = 0x8;
    u32 normalMask = 1;
    u32 includeMask = 0x1A93;
    includeMask &= kNotPassable;
    if (player->m_status.Test(Player::PlayerStatus::OnGround)) {
        includeMask |= kSolidOnGround;
    }
    if (player->m_status.Test(Player::PlayerStatus::WallRun)) {
        normalMask = Player::Behavior::g_wallHangAttribute | 1;
    }

    bool hit = SweepSphere(&groundNormal, normalMask, includeMask, 0x40000, player, &pos, motion,
                           ignored, &lastMotion, NULL, 8);
    if (hit) {
        if (Dot(groundNormal, player->m_normal) >= 0.17364818f &&
            Dot(groundNormal, motion) <= 0.0f) {
            grounded = true;
        } else {
            groundNormal = player->m_up;
        }
    } else {
        groundNormal = player->m_up;
    }

    if (player->m_status.Test(Player::PlayerStatus::WallRun)) {
        /* Follow the wall below the player's feet. */
        Vector3 downOffset;
        downOffset = player->m_up * -(motion.Length() + 2.37f * player->GetRadius());
        Line seg(pos, pos + downOffset);
        Vector3 hitPoint;
        if (FindLineHit(player, &hitPoint, NULL, NULL, NULL, NULL, seg, NULL, includeMask, 0x40000,
                        CULLING_GROUP_PLAYER) >= 0.0f) {
            Vector3 snapPos(pos);
            Vector3 snapMotion;
            snapMotion = hitPoint - snapPos;
            snapMotion -= snapMotion.Normalized() * MetersToUnits(0.1f);
            Vector3 snapNormal;
            if (SweepSphere(&snapNormal, normalMask, includeMask, 0x40000, player, &snapPos,
                            snapMotion, NULL, NULL, NULL, 1)) {
                pos = snapPos;
                groundNormal = snapNormal;
            }
        }
    } else {
        /* Follow the ground when it falls away below the player. */
        Vector3 upDir;
        upDir = player->m_normal;
        Vector3 downOffset;
        downOffset = upDir * -(motion.Length() + 2.37f * player->GetRadius());
        Line seg(pos, pos + downOffset);
        Vector3 hitPoint;
        //! @bug The original computes downOffset from hitPoint also when the line has hit nothing
        //! and hitPoint is not set (USA (GUPE8P) 0x80097620-0x8009766C). Nothing uses downOffset
        //! then. Builds without SHADOW_MATCHING start with the end of the line.
#ifndef SHADOW_MATCHING
        hitPoint = seg.end;
#endif
        float dist = FindLineHit(player, &hitPoint, NULL, NULL, NULL, NULL, seg, NULL, includeMask,
                                 0x40000, CULLING_GROUP_PLAYER);
        downOffset = hitPoint - pos;
        downOffset -= downOffset.Normalized() * MetersToUnits(0.1f);
        if (dist < 0.0f) {
            dist = 100000.0f;
        }
        bool canSnap = false;
        if (!(dist > motion.Length() + 2.37f * player->m_radius)) {
            if (dist <= 2.0f * player->m_radius) {
                canSnap = true;
            } else {
                /* Farther down it has to be a continuation of the ground that the player has left:
                 * a line back from below the player must find ground as well. */
                Line backSeg;
                Vector3 backStep;
                float rSq = player->m_radius * player->m_radius;
                if (lastMotion.LengthSquared() < rSq) {
                    backStep = lastMotion.Normalized() * player->GetRadius();
                } else {
                    backStep = lastMotion;
                }
                backSeg.start = pos - upDir * (0.5f * (dist + player->GetRadius()));
                backSeg.end = backSeg.start - backStep;
                Vector3 backPoint;
                Vector3 backNormal;
                if (FindLineHit(player, &backPoint, &backNormal, NULL, NULL, NULL, backSeg, NULL,
                                includeMask, 0x40000, CULLING_GROUP_PLAYER) > 0.0f &&
                    Dot(backNormal, upDir) > 0.17364818f) {
                    canSnap = true;
                }
            }
        }
        if ((player->m_status.Test(Player::PlayerStatus::OnGround) || hit) && canSnap) {
            Vector3 snapPos(pos);
            Vector3 snapNormal(groundNormal);
            if (SweepSphere(&snapNormal, normalMask, includeMask, 0x40000, player, &snapPos,
                            downOffset, NULL, NULL, &moveRecord, 1) &&
                Dot(snapNormal, player->m_normal) >= 0.17364818f) {
                pos = snapPos;
                groundNormal = snapNormal;
                grounded = true;
            }
        } else {
            grounded = false;
        }
    }

    pos = ResolveOverlap(player, pos);
    CheckGroundEffect(player, pos);
    player->m_position = pos;
    if (grounded) {
        player->m_status.Set(Player::PlayerStatus::OnGround);
    } else {
        player->m_status.Reset(Player::PlayerStatus::OnGround);
    }
    if (player->m_status.Test(Player::PlayerStatus::KeepGroundNormal)) {
        groundNormal = player->m_normal;
    }
    AlignToNormal(player, groundNormal);
    if (!player->m_status.Test(Player::PlayerStatus::OwnMoveRecord) &&
        !FindCliffEdge(NULL, player)) {
        player->SetMoveRecord(moveRecord);
    }
}

bool CanStartChaosControl(const Vector3 &position) {
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    BitSet32 touchFlags;
    touchFlags.Clear();

    UnkSphere_80021C04 sphere(&position, MetersToUnits(1.5f));
    CollisionResultList *hits = collisionManager->FindHits(&sphere, COLLISION_QUERY_OBJECTS,
                                                           CULLING_GROUP_ALL, NULL, 0, NULL);
    if (hits != NULL) {
        for (CollisionResultIterator it(hits->Begin()); it != hits->End(); it++) {
            boost::shared_ptr<CharaColliBase> base = (*it)->GetTarget().lock();
            if (base) {
                boost::shared_ptr<CharInfo> info = manager->GetOwner(base).lock();
                if (info) {
                    switch (info->GetId()) {
                    case CharInfo::ID_CHAOS_CONTROL_CANCEL_ON:
                        touchFlags.Set(Player::PlayerTouch::ChaosControlCancelOn);
                        break;
                    case CharInfo::ID_CHAOS_CONTROL_CANCEL_OFF:
                        touchFlags.Set(Player::PlayerTouch::ChaosControlCancelOff);
                        break;
                    case CharInfo::ID_CHAOS_CONTROL_STOP:
                        touchFlags.Set(Player::PlayerTouch::ChaosControlStop);
                        break;
                    }
                }
            }
        }
        delete hits;
    }
    if (touchFlags.Test(Player::PlayerTouch::ChaosControlStop)) {
        return false;
    }
    return true;
}

bool FindCliffEdge(Vector3 *outPos, const boost::shared_ptr<Player::PlayerBase> &player) {
    Line seg;
    if (!player->m_executer->IsBehavior(Player::Behavior::Type::Ground)) {
        return false;
    }
    if (player->m_status.Test(Player::PlayerStatus::IgnoreAccel)) {
        return false;
    }
    if (player->m_touchFlags.Test(Player::PlayerTouch::NoCliffCheck)) {
        return false;
    }
    player->UpdateGround();
    if (!player->m_ground->isFound || player->m_ground->distance >= s_edgeCliffThreshold) {
        if (player->m_velocity.LengthSquared() > 10000.0f) {
            Vector3 down(player->m_up * -(0.2f + player->GetRadius()));
            seg.start = player->m_position + down;
            seg.end = player->m_previousPosition + down;
            float dist = FindLineHit(player, NULL, NULL, NULL, NULL, NULL, seg, NULL, 0x1A93,
                                     0x40000, CULLING_GROUP_PLAYER);
            if (dist > 0.0f) {
                Vector3 back(seg.end - seg.start);
                float backLen = back.Length();
                dist += 1.0f;
                if (dist > backLen) {
                    dist = backLen;
                }
                back = back.Normalized() * dist;
                if (outPos != NULL) {
                    *outPos = player->m_position + back;
                }
                return true;
            }
        }
    }
    return false;
}

bool HasHeadroom(const boost::shared_ptr<Player::PlayerBase> &player, float height) {
    Line seg;
    seg.start = player->m_position;
    seg.end = player->m_position + player->GetUp() * height;
    float dist = FindLineHit(player, NULL, NULL, NULL, NULL, NULL, seg, NULL, 0x1A93, 0x40000,
                             CULLING_GROUP_PLAYER);
    if (dist < 0.0f || dist > height) {
        return true;
    }
    return false;
}

#ifndef VERSION_GUPE8P
bool HasVerticalHeadroom(const boost::shared_ptr<Player::PlayerBase> &player, float height) {
    Line seg;
    seg.start = player->m_position;
    seg.end = player->m_position + player->m_worldUp * height;
    float dist = FindLineHit(player, NULL, NULL, NULL, NULL, NULL, seg, NULL, 0x1A93, 0x40000,
                             CULLING_GROUP_PLAYER);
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

    void Enable();
    void Disable();
    void SetAttacking(bool attacking);
    AttackLevel GetDefense();
    void Update();
    void SetTouchFilter(const boost::weak_ptr<CharInfo> &info);
    void ClearTouchFilter();
    boost::weak_ptr<CharInfo> GetTouchedCharInfo();
    boost::shared_ptr<CharaColliBase> GetCollision();
    boost::weak_ptr<CharaColliAttack> GetAttack();
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x08 */ boost::weak_ptr<CharInfo> m_touchedCharInfo;
    /* 0x10 */ boost::weak_ptr<CharInfo> m_touchFilter;
    /* 0x18 */ boost::shared_ptr<CharaColliBase> m_collision;
    /* 0x20 */ boost::weak_ptr<CharaColliAttack> m_attack;
    /* SetAttacking counts it up and down. The North American Xbox release prints "attack_count"
     * there when it has become negative (0x818B0, USA (GUPE8P) 0x800964BC). */
    /* 0x28 */ int m_attackCount;
};
CHECK_SIZEOF(PlayerCharaColliImpl, 0x2C);

PlayerCharaColliImpl::PlayerCharaColliImpl(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player), m_attackCount(0) {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    m_collision =
        manager->CreateCapsule(Vector3(0.0f, 0.0f, 0.0f), g_zeroRotation, ROTATE_ORDER_XYZ, 0x302,
                               CULLING_GROUP_PLAYER, 0, m_player, g_zeroVector, g_zeroRotation,
                               ROTATE_ORDER_XYZ, 10.0f, 1.1f * m_player->GetRadius());
    m_attack = manager->CreateAttack(m_collision);
    boost::shared_ptr<CharaColliAttack> attack = m_attack.lock();
    if (attack) {
        attack->SetDamageCallback(ATTACK_LEVEL_0,
                                  boost::bind(&PlayerCharaColliImpl::OnDamage, this, _1));
    }
    Disable();
}

PlayerCharaColliImpl::~PlayerCharaColliImpl() {
    if (m_collision) {
        CharaColliManagerSingleton::Instance()->Release(&m_collision);
    }
}

void PlayerCharaColliImpl::Enable() {
    m_collision->UnkSlot1(-1);
}

void PlayerCharaColliImpl::Disable() {
    m_collision->UnkSlot2(-1);
}

void PlayerCharaColliImpl::SetAttacking(bool attacking) {
    boost::shared_ptr<CharaColliAttack> attack = m_attack.lock();
    if (attack) {
        if (attacking) {
            m_attackCount++;
        } else {
            m_attackCount--;
        }
        if (m_attackCount > 0) {
            attack->m_defense = ATTACK_LEVEL_2;
        } else {
            attack->m_defense = ATTACK_LEVEL_0;
        }
    }
}

AttackLevel PlayerCharaColliImpl::GetDefense() {
    boost::shared_ptr<CharaColliAttack> attack = m_attack.lock();
    if (attack) {
        return attack->m_defense;
    }
    return ATTACK_LEVEL_0;
}

void PlayerCharaColliImpl::Update() {
    m_player->m_touchFlags.Reset(PlayerTouch::ChaosControlCancelOff);
    m_player->m_touchFlags.Reset(PlayerTouch::ChaosControlCancelOn);
    m_player->m_touchFlags.Reset(PlayerTouch::ChaosControlStop);
    m_player->m_touchFlags.Reset(PlayerTouch::LaunchContinue);
    m_player->m_touchFlags.Reset(PlayerTouch::NoInput);

    float bestDistSq;
    float radius;
    {
        CollisionResultList *hitList = m_collision->GetHits();
        CharaColliManager *manager = CharaColliManagerSingleton::Instance();
        boost::shared_ptr<CharInfo> filterInfo = m_touchFilter.lock();
        m_touchedCharInfo.reset();

        for (CollisionResultIterator it(hitList->Begin()); it != hitList->End(); it++) {
            boost::weak_ptr<CharaColliBase> colliWeak = (*it)->GetTarget();
            boost::shared_ptr<CharInfo> info = manager->GetOwner(colliWeak).lock();
            if (info && !m_player->m_options->Contains(info)) {
                switch (info->GetId()) {
                case CharInfo::ID_CHAOS_CONTROL_CANCEL_ON:
                    m_player->m_touchFlags.Set(PlayerTouch::ChaosControlCancelOn);
                    break;
                case CharInfo::ID_CHAOS_CONTROL_CANCEL_OFF:
                    m_player->m_touchFlags.Set(PlayerTouch::ChaosControlCancelOff);
                    break;
                case CharInfo::ID_CHAOS_CONTROL_STOP:
                    m_player->m_touchFlags.Set(PlayerTouch::ChaosControlStop);
                    break;
                case CharInfo::ID_FLY_END:
                    break;
                case CharInfo::ID_LAUNCH_CONTINUE:
                    m_player->m_touchFlags.Set(PlayerTouch::LaunchContinue);
                    break;
                case CharInfo::ID_NO_INPUT:
                    m_player->m_touchFlags.Set(PlayerTouch::NoInput);
                    break;
                default:
                    if (filterInfo) {
                        if (filterInfo == info) {
                            m_touchedCharInfo = info;
                        }
                    } else {
                        float distSq = DistanceSquared(info->m_position, m_player->m_position);
                        if (m_touchedCharInfo.expired() || bestDistSq > distSq) {
                            switch (info->GetId()) {
                            case CharInfo::ID_WARP_HOLE:
                            case CharInfo::ID_VEHICLE:
                            case CharInfo::ID_WEAPON:
                            case CharInfo::ID_DARK_SPIN_ENTRANCE:
                                m_touchedCharInfo = info;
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

    Vector3 midPos((m_player->m_position + m_player->m_previousPosition) * 0.5f);
    Vector3 delta(m_player->m_position - m_player->m_previousPosition);
    Angle2 angles = ForwardToAngles(delta);
    Angle3 rot(angles, 0.0f);
    m_collision->SetPosition(midPos);
    m_collision->SetRotation(rot);
    radius = m_player->m_radius;
    m_collision->SetSize(1.1f * radius, -2, 0.0f, delta.Length() / 2.0f);
}

void PlayerCharaColliImpl::SetTouchFilter(const boost::weak_ptr<CharInfo> &info) {
    m_touchFilter = info;
}

void PlayerCharaColliImpl::ClearTouchFilter() {
    m_touchFilter.reset();
}

boost::weak_ptr<CharInfo> PlayerCharaColliImpl::GetTouchedCharInfo() {
    return m_touchedCharInfo;
}

boost::shared_ptr<CharaColliBase> PlayerCharaColliImpl::GetCollision() {
    return m_collision;
}

boost::weak_ptr<CharaColliAttack> PlayerCharaColliImpl::GetAttack() {
    return m_attack;
}

void PlayerCharaColliImpl::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    boost::shared_ptr<CharaColliAttack> attacker = param.m_attacker.lock();
    if (attacker) {
        boost::shared_ptr<CharInfo> owner = attacker->m_owner.lock();
        if (owner) {
            if (owner == m_player || m_player->m_options->Contains(owner)) {
                param.m_result = ATTACK_RESULT_IGNORED;
                return;
            }
            if (owner->GetCategory() == CharInfo::CATEGORY_NPC) {
                param.m_result = ATTACK_RESULT_IGNORED;
                return;
            }
            switch (m_player->GetCategory()) {
            case CharInfo::CATEGORY_NPC:
                if (owner->GetCategory() == CharInfo::CATEGORY_PLAYER) {
                    param.m_result = ATTACK_RESULT_IGNORED;
                    return;
                }
                break;
            case CharInfo::CATEGORY_ENEMY:
                if (owner->GetCategory() == CharInfo::CATEGORY_ENEMY) {
                    param.m_result = ATTACK_RESULT_IGNORED;
                    return;
                }
                /* fall through */
            default:
                if (GetDefense() == ATTACK_LEVEL_2 && attacker->m_strength == ATTACK_LEVEL_3) {
                    param.m_result = ATTACK_RESULT_BLOCKED;
                    return;
                }
                break;
            }
            if (m_player->m_character == CHARACTER_BOSS_SONIC) {
                AddScore(owner, SCORE_GUN_BOSS_DAMAGE);
            }
        }
    }
    /* Unchecked contract: with the status bit HeatBarrier the original dereferences the locked
     * attacker without a null test (USA (GUPE8P) 0x80095E2C-0x80095E30). */
    if (m_player->m_status.Test(PlayerStatus::HeatBarrier) &&
        (attacker->m_kindFlags & ATTACK_KIND_EXPLOSION) != 0) {
        param.m_result = ATTACK_RESULT_IGNORED;
        return;
    }
    if (param.m_damage > 0.0f) {
        m_player->ReceiveCommand(new DamageCommand(10.0f, param.m_direction, 4));
    }
    param.m_result = ATTACK_RESULT_DAMAGED;
}

PlayerCharaColli::PlayerCharaColli(const boost::shared_ptr<PlayerBase> &player)
    : m_impl(new PlayerCharaColliImpl(player)) {}

PlayerCharaColli::~PlayerCharaColli() {}

void PlayerCharaColli::Enable() {
    m_impl->Enable();
}

void PlayerCharaColli::Disable() {
    m_impl->Disable();
}

void PlayerCharaColli::SetAttacking(bool attacking) {
    m_impl->SetAttacking(attacking);
}

void PlayerCharaColli::Update() {
    m_impl->Update();
}

void PlayerCharaColli::SetTouchFilter(const boost::weak_ptr<CharInfo> &info) {
    m_impl->SetTouchFilter(info);
}

void PlayerCharaColli::ClearTouchFilter() {
    m_impl->ClearTouchFilter();
}

boost::weak_ptr<CharInfo> PlayerCharaColli::GetTouchedCharInfo() {
    return m_impl->GetTouchedCharInfo();
}

boost::shared_ptr<CharaColliBase> PlayerCharaColli::GetCollision() {
    return m_impl->GetCollision();
}

boost::weak_ptr<CharaColliAttack> PlayerCharaColli::GetAttack() {
    return m_impl->GetAttack();
}

} // namespace Player
