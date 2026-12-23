#ifndef GAME_BKCHAOS_H
#define GAME_BKCHAOS_H

#include "Game/EnemyFlyerCommon.h"
#include "Game/BkChaosAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/EnemyAttack.h"
#include "Game/UnkEnemySetData.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <list>

namespace Effect {
namespace System {
class EffectElement;
}
} // namespace Effect

class CharCommand;
class EnemyCharInfo;
class Target;
class Task;
class EnemyRender;
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace BkChaos {

class BkChibiChaos;

/* BkChaos's placement parameters (placeholder type name): the members follow the names and the
 * order of the BK_CHAOS table (USA (GUPE8P) 0x80555D78). Only MaxLife's default differs: the table
 * has 20, the constructor stores 1. */
struct UnkBkChaosSetData_802B0B70 : public UnkEnemySetDataCommon {
    /* Assigns every default itself. The original expands this constructor in BkChaos's (USA
     * (GUPE8P) 0x802B0B70), which the compiler does not do for a constructor that calls another
     * inline one, such as UnkEnemySetData's. */
    UnkBkChaosSetData_802B0B70() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        maxLife = 1.0f;
        shapeType = 0;
        chibiNum = 2;
        moveHeight = 100.0f;
        moveHeightOffset = 0.0f;
        combineStartTime = 1.0f;
        combineTime = 1.0f;
    }

    /* 0x18 */ float maxLife;
    /* 0 for CHIBI, 1 for OYA (the "ShapeType : CHIBI" and "ShapeType : OYA" labels). */
    /* 0x1C */ int shapeType;
    /* 0x20 */ int chibiNum;
    /* 0x24 */ float moveHeight;
    /* 0x28 */ float moveHeightOffset;
    /* 0x2C */ float combineStartTime;
    /* 0x30 */ float combineTime;
};
CHECK_SIZEOF(UnkBkChaosSetData_802B0B70, 0x34);

/* BkChaos::BkChaos (class name from RTTI, with EnemyFlyerCommon as its only base). It declares no
 * virtual functions of its own: the overrides reached through secondary bases are declared in the
 * order of their entries appended to the primary vtable (0x234-0x27C of the USA vtable
 * 0x80556F84). Method names are the slot placeholders of the classes that introduce them. */
class BkChaos : public EnemyFlyerCommon {
  public:
    BkChaos();
    virtual ~BkChaos();
    virtual void fn_801A86A8(float dt);
    virtual void fn_801A7FA0();
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual int fn_80191A58();
    virtual void fn_801A85B4(boost::shared_ptr<CharInfo> &attacker);
    virtual void fn_801919C0();
    virtual void fn_8019B3A0();
    virtual void fn_8019B3A8(float dt);
    virtual void fn_8019B408(EnemyMotionEventArg &event);
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);
    virtual void fn_801834D4();
    virtual float fn_8019B4E8() const;
    virtual int fn_8017E14C() const;
    virtual int fn_8017EE98();
    virtual int fn_8018019C() const;
    virtual int fn_8017FA78();
    virtual int fn_8019B4D0() const;
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner);

    /* Eases field_0x2A4 towards a fifth of field_0x2CC: up by 3, down by 4 per unit of frame
     * time. */
    void fn_802AF7D4();
    /* The position of model frame 0x1773, or the zero vector when the model has no such frame. */
    Vector3 fn_802AF888();
    /* Sets bit 0 of every chibi in state 3, then plays sound 0x606D. */
    void fn_802AF8E0();
    /* Sets field_0x2D8 to 2 and bit 1 of every chibi. */
    void fn_802AFA44();
    /* BkChaosAI::fn_8019D1C8 picks AttackRolling when it returns true, AttackStrech otherwise. */
    bool fn_802AFC0C();
    /* The damage one hit takes off field_0x7C (behaviour inferred): fn_8017B844 shared among the
     * chibis that remain (ChibiNum less field_0x2D0), or MaxLife when none remain. */
    float fn_802AFD14() const;
    /* Takes fn_802AFD14 off field_0x7C; at zero or below sets field_0x76 and, given an attacker,
     * passes it to fn_801A85B4 and sets flag 12 when fn_8021C958 accepts it. The chibis call it
     * from their command and attack callbacks, which pass a copy of the attacker (by-value
     * parameter: both callers copy the pointer into an argument temporary). */
    void fn_802AFD80(boost::shared_ptr<CharInfo> attacker);

    /* Two entries of the set data (names inferred). The PS2 release (SLUS-21261) keeps a copy of
     * the second one at 0x590470, called for a chibi that flies to the enemy (0x58FF58).
     * Matching workaround: GetChibiNum is an inferred inline member (name inferred), of which no
     * copy is known. fn_802AFD14, which reads ChibiNum, field_0x2D0 and MaxLife, stays a call in
     * fn_802AFD80 (USA (GUPE8P) 0x802AFD98), which the compiler does only to a function that
     * contains a call that could be expanded as well. That this is the accessor of ChibiNum is a
     * guess: an accessor of one of the other two values would explain the call as well. Revisit
     * when a release with a copy turns up. */
    int GetChibiNum() const {
        return m_setData.chibiNum;
    }
    float GetCombineTime() const {
        return m_setData.combineTime;
    }

    /* Returns the count at 0x2FC.
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * fn_802B0DC8 reads the count for its test and again to count it down (USA (GUPE8P) 0x802B0F74
     * and 0x802B0F80; PS2 release (SLUS-21261) 0x58F3E0 and 0x58F3EC). With the member itself in
     * the test the compiler reads it once. Revisit when a release with a copy turns up. */
    int GetField0x2FC() const {
        return field_0x2FC;
    }

    /* 0x268 */ float field_0x268;
    /* 0x26C */ float field_0x26C;
    /* 0x270 */ UnkBkChaosSetData_802B0B70 m_setData;
    /* 0x2A4 */ float field_0x2A4;
    /* 0x2A8 */ EnemyAttack field_0x2A8;
    /* The chibis this enemy created; each adds itself in its constructor and removes itself in its
     * destructor. */
    /* 0x2C0 */ std::list<BkChibiChaos *> field_0x2C0;
    /* 0x2CC */ int field_0x2CC;
    /* 0x2D0 */ int field_0x2D0;
    /* 0x2D4 */ float field_0x2D4;
    /* 0x2D8 */ int field_0x2D8;
    /* 0x2DC */ UnkRotation3 field_0x2DC[2];
    /* The scale of the two eye nodes along z, eased towards the target's closeness (behaviour
     * inferred); indexed like field_0x2DC. */
    /* 0x2F4 */ float field_0x2F4[2];
    /* 0x2FC */ int field_0x2FC;
    /* 0x300 */ bool field_0x300;
    /* 0x304 */ boost::weak_ptr<Effect::System::EffectElement> field_0x304;
    /* 0x30C */ UnkSoundHandle_801D3DC8 field_0x30C;
    /* 0x328 */ UnkSoundHandle_801D3DC8 field_0x328;
};
CHECK_SIZEOF(BkChaos, 0x348);

/* BkChaos::BkChibiChaos (class name from the RTTI names of the boost::bind objects it builds; the
 * class itself has no type record): one of the small chaos parts a BkChaos creates (ChibiNum of
 * them). */
class BkChibiChaos {
  public:
    BkChibiChaos(BkChaos *owner);
    ~BkChibiChaos();

    /* The chibi's update for one frame (behaviour inferred); the owner calls it for every
     * chibi each frame. */
    void fn_802B14A4(float dt);
    /* The command handler bound into the character info. */
    void fn_802B1178(CharCommand &command);
    /* The two attack callbacks bound into the collision's attack object. */
    void fn_802B1418(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_802B2D3C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {}
    void fn_802B1320(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Places the chibi at fn_802B1D20 and turns it to face away from the owner (behaviour
     * inferred). */
    void fn_802B1C94();
    /* A random point around the owner (behaviour inferred): between 10 and fn_8018346C(owner)
     * away in a random direction, at a random height between the owner's field_0x268 and
     * field_0x26C. */
    Vector3 fn_802B1D20();

    /* 0 or 3 at construction (3 when the owner's shape type is not CHIBI). */
    /* 0x00 */ int field_0x0;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ BkChaos *m_owner;
    /* 0x0C */ boost::shared_ptr<EnemyCharInfo> field_0xC;
    /* 0x14 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> field_0x14;
    /* 0x1C */ boost::shared_ptr<EnemyRender> field_0x1C;
    /* 0x24 */ boost::shared_ptr<Target> field_0x24;
    /* Bit 0 is set by BkChaos::fn_802AF8E0 for parts in state 3. */
    /* 0x2C */ int field_0x2C;
    /* 0x30 */ Vector3 field_0x30;
};
CHECK_SIZEOF(BkChibiChaos, 0x3C);

/* BkChaos::BkChaosTask (class name from RTTI): the BK_CHAOS gadget. */
class BkChaosTask : public EnemyTemplate<BkChaos, BkChaosAI> {
  public:
    BkChaosTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~BkChaosTask();
    /* Allocates the enemy under task layer 14 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);
    static const char *s_name;
};
CHECK_SIZEOF(BkChaosTask, 0x3F8);

} // namespace BkChaos

#endif
