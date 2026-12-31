#ifndef GAME_GADGET_GADGETCHARCOLLISION_H
#define GAME_GADGET_GADGETCHARCOLLISION_H

/* Matching workaround: <vector> comes before boost/function.hpp. In GadgetCharCollision.cpp
 * the original emits function1's call operator (USA (GUPE8P) 0x8015CB14) after the vector code it
 * instantiates; with boost/function.hpp first the call operator comes before the vector's insert,
 * as it does in no matched unit that reaches <vector> first (WeaponLockonBase). Revisit if the
 * original include order of these headers is found. */
#include <utility>
#include <vector>
#include "Game/System/Callback.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CharInfo.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class GadgetModelInfo;
namespace SonicteamUSA {
namespace System {
namespace Collision {
class CollisionResultList;
} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

/* What a collision callback receives (class name from RTTI; GadgetColliDetectArgs derives from it
 * at offset 0). */
class ColliDetectArgs {
  public:
    /* Inline: the constructions at 0x80112AFC-0x80112B20, in GadgetColliDetectArgs's constructor
     * (0x8015C0A4), in the Door gadget's IsTouched and in the NOBI_KUSA gadget's UpdateBody
     * (0x8014C108) store the vtable and clear both members in place. */
    ColliDetectArgs() : m_hits(0), m_model(0) {}

    /* 0x00 */ SonicteamUSA::System::Collision::CollisionResultList *m_hits;
    /* The model whose collision was touched: GadgetModelInfo::Update stores its own address
     * (0x80163064). GadgetCharCollision::Update and the other known constructions leave it 0 (name
     * inferred). */
    /* 0x04 */ GadgetModelInfo *m_model;
    /* 0x08: vtable */
    /* Inline: GadgetColliDetectArgs's destructor (0x8015C048), the Door gadget's IsTouched and
     * the NOBI_KUSA gadget's UpdateBody (at the end of the scope) restore the vtable in place;
     * 0x80112C74 is an out-of-line copy. */
    virtual ~ColliDetectArgs() {}
};
CHECK_OFFSETOF(ColliDetectArgs, m_hits, 0x0);
CHECK_OFFSETOF(ColliDetectArgs, m_model, 0x4);
CHECK_SIZEOF(ColliDetectArgs, 0xC);

/* GadgetModelInfo's collision callbacks (GadgetModelInfo::Update calls them with a ColliDetectArgs
 * it builds on its stack). */
typedef boost::function1<void, ColliDetectArgs &> ColliDetectCallback;
CHECK_SIZEOF(ColliDetectCallback, 0xC);

/* What a GadgetCharCollision passes to its callbacks (class name from RTTI, whose base list names
 * ColliDetectArgs at offset 0). GadgetCharCollision::Update builds one on its stack: the
 * constructor (0x8015C0A4) stores the base's vtable, clears both members and stores the class's own
 * vtable (0x8052AF0C), and 0x8015C048 is the virtual destructor. Neither touches a byte past the
 * base, so no member of its own is assumed (inferred). */
class GadgetColliDetectArgs : public ColliDetectArgs {
  public:
    virtual ~GadgetColliDetectArgs() {}
};
CHECK_SIZEOF(GadgetColliDetectArgs, 0xC);

/* GadgetCharCollision's callbacks, a separate instantiation from ColliDetectCallback: the original
 * has two copies of function1's members (the call operator at 0x801656F0 and 0x8015CB14, the
 * destructor at 0x800D0CEC and 0x800F5B08) and of the list1 subscript of the bound calls
 * (0x800D05D0 and 0x800F5238). GadgetModelInfo and the gadgets that set its callbacks use the first
 * copies, GadgetCharCollision and the gadgets that set its callbacks the second, and
 * GadgetCharCollision::Update passes its callbacks a GadgetColliDetectArgs. */
typedef boost::function1<void, GadgetColliDetectArgs &> GadgetColliDetectCallback;
CHECK_SIZEOF(GadgetColliDetectCallback, 0xC);

/* A collision object of a gadget with the gadget's callbacks for its hits;
 * CreateGadgetCharCollision makes it. The class name comes from the RTTI of the shared pointers'
 * counter, boost::detail::sp_counted_base_impl<GadgetCharCollision *,
 * boost::checked_deleter<GadgetCharCollision>> (string at USA (GUPE8P) 0x804C2458, vtable at
 * 0x8052AF24), whose dispose deletes the object through this class's destructor. The other names
 * are inferred; callbacks and flags mean the same as in GadgetModelInfo, which has them for the
 * collisions of a model. In the North American Xbox release the functions from Update to
 * AreAllIgnored take the object in ecx (0x177380, 0x1767F0, 0x1774A0 and 0x176830), so they are
 * members. */
class GadgetCharCollision {
  public:
    /* The bits of m_flags. */
    enum {
        FLAG_NO_CALLBACKS_FOR_TIME = 0x1, /* until m_noCallbackTime is over */
        FLAG_NO_CALLBACKS = 0x2,
        FLAG_TOUCHING = 0x4 /* from the start of a collision to its end */
    };

    /* Constructs the members, stores colli and clears the flags and the time (0x8015C228). */
    GadgetCharCollision(boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> colli);
    /* Clears the ignored types and, when there is a collision object, passes it to
     * CharaColliManager::Release before the members are destroyed (0x8015C0CC). */
    ~GadgetCharCollision();

    /* Calls the callbacks for the collision object's present hits; the gadgets call it in every
     * update. The hits count only when one of them is of a character info that is not ignored. Then
     * m_collisionCallback is called every time and m_collisionStartCallback only the first time;
     * m_collisionEndCallback is called when there are no hits at all any more. While one of the two
     * flags for no callbacks is set, only the time of FLAG_NO_CALLBACKS_FOR_TIME runs down by dt.
     * Otherwise the collision object must exist (unchecked). */
    void Update(float dt);
    /* Draws the collision object, if there is one, for debugging (CharaColliBase::DrawDebug). */
    void DrawDebug();
    /* Makes Update ignore the hits of character infos with this category and id: the Fan gadget
     * ignores the internal option of a player, the WatchCamera the NPCs. */
    void IgnoreCharType(CharInfo::Category category, CharInfo::Id id);
    /* Whether every hit whose collision object and character info still exist is of an ignored
     * type. hits must not be null. */
    bool AreAllIgnored(SonicteamUSA::System::Collision::CollisionResultList *hits);

    /* Stop and restart the callbacks, like GadgetModelInfo's functions of the same names. Those
     * that are stopped for a time start again by themselves when it is over;
     * EnableCollisionCallbacks does not end the time early.
     *
     * Matching workaround: these three inline functions are inferred. In all 24 places where a
     * gadget changes the two flags, the original calls the smart pointer's operator-> out of line
     * (for example at USA (GUPE8P) 0x80107558, 0x80132294 and 0x80128180). The compiler does that
     * only in front of a call of another inline function. No copy of the three is known. Revisit
     * when one is found. */
    void DisableCollisionCallbacks(float time) {
        m_flags |= FLAG_NO_CALLBACKS_FOR_TIME;
        m_noCallbackTime = time;
    }

    void DisableCollisionCallbacks() {
        m_flags |= FLAG_NO_CALLBACKS;
    }

    void EnableCollisionCallbacks() {
        m_flags &= ~FLAG_NO_CALLBACKS;
    }

    /* 0x00 */ CallbackSlot<void, GadgetColliDetectArgs &> m_collisionCallback;
    /* 0x0C */ CallbackSlot<void, GadgetColliDetectArgs &> m_collisionStartCallback;
    /* 0x18 */ CallbackSlot<void, GadgetColliDetectArgs &> m_collisionEndCallback;
    /* 0x24 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x2C */ u32 m_flags;
    /* 0x30 */ float m_noCallbackTime; /* what is left of the time without callbacks */
    /* The category and the id of the character infos whose hits are ignored. */
    /* 0x34 */ std::vector<std::pair<CharInfo::Category, CharInfo::Id> > m_ignoredCharTypes;
};
CHECK_OFFSETOF(GadgetCharCollision, m_collisionEndCallback, 0x18);
CHECK_OFFSETOF(GadgetCharCollision, m_colli, 0x24);
CHECK_OFFSETOF(GadgetCharCollision, m_flags, 0x2C);
CHECK_OFFSETOF(GadgetCharCollision, m_ignoredCharTypes, 0x34);
CHECK_SIZEOF(GadgetCharCollision, 0x40);

/* Wraps colli in a new GadgetCharCollision (name inferred). */
boost::shared_ptr<GadgetCharCollision> CreateGadgetCharCollision(
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> colli);

#endif
