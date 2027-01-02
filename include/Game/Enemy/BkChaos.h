#ifndef GAME_ENEMY_BKCHAOS_H
#define GAME_ENEMY_BKCHAOS_H

#include "Game/Enemy/EnemyFlyerCommon.h"
#include "Game/Enemy/AI/BkChaosAI.h"
#include "Game/Enemy/EnemyTemplate.h"
#include "Game/Enemy/EnemyAttack.h"
#include "Game/Enemy/EnemySetData.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Math/Geometry.h"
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

/* BkChaos's placement parameters (name inferred): the members follow the names and the order of
 * the BK_CHAOS table (USA (GUPE8P) 0x80555D78). Only MaxLife's default differs: the table has 20,
 * the constructor stores 1. */
struct BkChaosSetData : public EnemySetDataCommon {
    /* Assigns every default itself. The original expands this constructor in BkChaos's (USA
     * (GUPE8P) 0x802B0B70), which the compiler does not do for a constructor that calls another
     * inline one, such as EnemySetData's. */
    BkChaosSetData() {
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
    /* BkChaos::ShapeType (0 CHIBI, 1 OYA, from the "ShapeType : CHIBI" and "ShapeType : OYA"
     * labels). */
    /* 0x1C */ int shapeType;
    /* 0x20 */ int chibiNum;
    /* 0x24 */ float moveHeight;
    /* 0x28 */ float moveHeightOffset;
    /* 0x2C */ float combineStartTime;
    /* 0x30 */ float combineTime;
};
CHECK_SIZEOF(BkChaosSetData, 0x34);

/* BkChaos::BkChaos (class name from RTTI, with EnemyFlyerCommon as its only base). It declares no
 * virtual functions of its own: the overrides reached through secondary bases are declared in the
 * order of their entries appended to the primary vtable (0x234-0x27C of the USA (GUPE8P) vtable
 * 0x80556F84). Method names are those of the classes that introduce them. */
class BkChaos : public EnemyFlyerCommon {
  public:
    /* Starting shape modes of BkChaosSetData::shapeType (names inferred). */
    enum ShapeType { SHAPE_CHIBI = 0, SHAPE_OYA = 1 };

    /* Combine state values of m_combineState (names inferred). */
    enum CombineState { COMBINE_WAIT = 0, COMBINE_OFF = 1, COMBINE_ON = 2 };

    /* The motions of the enemy, for SetMotion: the indices of the sequences in its table (names
     * inferred). They are int constants and not an enum because the original has no branch in
     * GetAttackMotion, which returns one of two. */
    static const int MOTION_WAIT = 0;
    static const int MOTION_DAMAGE = 1;
    static const int MOTION_ATTACK_ROLLING = 2;
    static const int MOTION_ATTACK_STRECH = 3;

    BkChaos();
    virtual ~BkChaos();
    virtual void BeginStatusUpdate(float dt);
    virtual void CheckAppearance();
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual ScoreId GetScoreId();
    virtual void AddKillScore(boost::shared_ptr<CharInfo> &attacker);
    virtual void CreateRender();
    virtual void SetupDisplay();
    virtual void UpdateDisplay(float dt);
    virtual void OnMotionEvent(EnemyMotionEventArg &event);
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event);
    virtual void PlayDeathEffect();
    virtual float GetMaxHp() const;
    virtual int GetWaitMotion() const;
    virtual int GetMoveMotion();
    virtual int GetCautionMotion() const;
    virtual int GetAttackMotion();
    virtual int GetDamageMotion() const;
    virtual void ResetFromSetData(SetAdapter *owner);
    virtual void LoadSetData(SetAdapter *owner);

    /* Non-virtual methods and members below have behaviour-inferred names. */
    /* Eases m_bodyScale towards a fifth of m_combinedCount: up by 3, down by 4 per unit of frame
     * time (name inferred). */
    void UpdateBodyScale();
    /* The waist position, or zero if the model has no waist node (name inferred). */
    Vector3 GetBodyPosition();
    /* Sets FLAG_RELEASE on every chibi in STATE_IN_BODY, then plays SE_EN109_CHAOS1 (name
     * inferred). */
    void ReleaseChibis();
    /* Sets m_combineState to COMBINE_ON and FLAG_COMBINE on every chibi (name inferred). */
    void StartCombine();
    /* BkChaosAI::OnAttack picks AttackRolling if this returns true, AttackStrech otherwise
     * (name inferred). */
    bool IsTargetInRollingRange();
    /* Divides HP by ChibiNum minus m_killedChibiCount. A nonpositive difference gives
     * MaxLife. Vacuum captures leave m_killedChibiCount unchanged. */
    float GetDamagePerChibi() const;
    /* Subtracts GetDamagePerChibi() from m_hp. At zero or below, sets m_lethalDamage, credits the
     * attacker if present and sets BIT_COUNT_BY_PLAYER for players and their options. Called from
     * OnCommand and OnDamage, which pass a copy of the attacker (by-value parameter: both callers
     * copy the pointer into an argument temporary; name inferred). */
    void OnChibiLost(boost::shared_ptr<CharInfo> attacker);

    /* Matching workaround: inferred inline setter. The USA release (GUPE8P, 0x802B07C4) and
     * the PS2 release (SLUS-21261, 0x58E998) load the offset and height before calling
     * GetPosition. With only height and offset as arguments, SetMoveHeightRange stays out
     * of line on GameCube. Revisit the signature if a release keeps a copy. */
    void SetMoveHeightRange(float y, float height, float offset) {
        m_moveHeightMax = offset + (y + height);
        m_moveHeightMin = offset + (y - height);
    }

    /* Three entries of the set data (names inferred). The PS2 release (SLUS-21261) keeps a copy of
     * GetCombineTime at 0x590470, called for a chibi that flies to the enemy (0x58FF58).
     * BkChibiChaos's constructor tests the shape there as a single byte (0x591198), the size of a
     * ShapeType on the PS2, although the entry is an int: LoadSetData reads a word (0x58E9C4).
     * Matching workaround: GetChibiNum is an inferred inline member (name inferred), of which no
     * copy is known. GetDamagePerChibi, which reads ChibiNum, m_killedChibiCount and MaxLife, stays
     * a call in OnChibiLost (USA (GUPE8P) 0x802AFD98), which the compiler does only to a function
     * that contains a call that could be expanded as well. That this is the accessor of ChibiNum is
     * a guess: an accessor of one of the other two values would explain the call as well. Revisit
     * when a release with a copy turns up. */
    int GetChibiNum() const {
        return m_setData.chibiNum;
    }
    float GetCombineTime() const {
        return m_setData.combineTime;
    }
    ShapeType GetShapeType() const {
        return static_cast<ShapeType>(m_setData.shapeType);
    }

    /* Returns m_bodyScale (name inferred). The PS2 release loads it for IsTargetInRollingRange's
     * product before it calls GetHorizontalDistance (0x58DD50), USA (GUPE8P) after that call. */
    float GetBodyScale() const {
        return m_bodyScale;
    }

    /* Returns m_armStretchCount.
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * StretchChaosArm reads the count for its test and again to count it down (USA (GUPE8P)
     * 0x802B0F74 and 0x802B0F80; PS2 release (SLUS-21261) 0x58F3E0 and 0x58F3EC). With the member
     * itself in the test the compiler reads it once. Revisit when a release with a copy turns up.
     */
    int GetArmStretchCount() const {
        return m_armStretchCount;
    }

    /* 0x268 */ float m_moveHeightMin;
    /* 0x26C */ float m_moveHeightMax;
    /* 0x270 */ BkChaosSetData m_setData;
    /* 0x2A4 */ float m_bodyScale;
    /* 0x2A8 */ EnemyAttack m_attack;
    /* The chibis this enemy created; each adds itself in its constructor and removes itself in its
     * destructor. */
    /* 0x2C0 */ std::list<BkChibiChaos *> m_chibis;
    /* 0x2CC */ int m_combinedCount;
    /* 0x2D0 */ int m_killedChibiCount;
    /* 0x2D4 */ float m_combineStartTimer;
    /* 0x2D8 */ CombineState m_combineState;
    /* Turn angles of the left and right arms, in that order (StretchChaosArm). */
    /* 0x2DC */ Angle3 m_armRotations[2];
    /* The scale of the two arm nodes along z, eased towards the target's distance during
     * AttackStrech (behaviour inferred); indexed like m_armRotations. */
    /* 0x2F4 */ float m_armScales[2];
    /* 0x2FC */ int m_armStretchCount;
    /* 0x300 */ bool m_rolling;
    /* 0x304 */ boost::weak_ptr<Effect::System::EffectElement> m_bodyEffect;
    /* 0x30C */ AudioLoopHandle m_bodySound;
    /* 0x328 */ AudioLoopHandle m_rollingSound;
};
CHECK_SIZEOF_GC(BkChaos, 0x348);

/* BkChaos::BkChibiChaos (class name from the RTTI names of the boost::bind objects it builds; the
 * class itself has no type record): one of the small chaos parts a BkChaos creates (ChibiNum of
 * them). */
class BkChibiChaos {
  public:
    /* Chibi state values of m_state (names inferred). */
    enum State {
        STATE_FLOAT = 0,
        STATE_COMBINE = 1,
        STATE_RELEASE = 2,
        STATE_IN_BODY = 3,
        STATE_DEAD = 4
    };

    /* Bit flags of m_flags (names inferred). */
    enum Flag { FLAG_RELEASE = 1, FLAG_COMBINE = 2, FLAG_VACUUMED = 4 };

    BkChibiChaos(BkChaos *owner);
    ~BkChibiChaos();

    /* Non-virtual methods and members below have behaviour-inferred names. */
    /* The chibi's update for one frame (name and behaviour inferred); the owner calls it for every
     * chibi each frame. */
    void Update(float dt);
    /* The command handler bound into the character info (name inferred). */
    void OnCommand(CharCommand &command);
    /* The callbacks of the collision's attack object (names inferred). */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {}
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Places the chibi at GetRandomPosition and turns it to face away from the owner (name and
     * behaviour inferred). */
    void PlaceAtRandomPosition();
    /* A random point around the owner (name and behaviour inferred): between 10 and
     * m_owner->GetMoveRange() away in a random direction, at a random height between the owner's
     * m_moveHeightMin and m_moveHeightMax. */
    Vector3 GetRandomPosition();

    /* Matching workaround: the two inline requests are inferred from the PS2 release
     * (SLUS-21261). ReleaseChibis and StartCombine call the local iterator dereference at
     * 0x58DAE0. The direct state write in BkChaos::OnDamage uses the shared one at 0x2AAE80.
     * Revisit if either request turns up out of line. */
    void RequestRelease() {
        if (m_state == STATE_IN_BODY) {
            m_flags |= FLAG_RELEASE;
        }
    }

    void RequestCombine() {
        m_flags |= FLAG_COMBINE;
    }

    /* STATE_FLOAT or STATE_IN_BODY at construction (STATE_IN_BODY when shapeType != SHAPE_CHIBI).
     */
    /* 0x00 */ State m_state;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ BkChaos *m_owner;
    /* 0x0C */ boost::shared_ptr<EnemyCharInfo> m_charInfo;
    /* 0x14 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x1C */ boost::shared_ptr<EnemyRender> m_model;
    /* 0x24 */ boost::shared_ptr<Target> m_target;
    /* Bitmask of Flag values (FLAG_RELEASE set by BkChaos::ReleaseChibis for parts in
     * STATE_IN_BODY). */
    /* 0x2C */ int m_flags;
    /* In STATE_FLOAT, x and z are relative to the owner and y is a world height; in STATE_RELEASE,
     * a world point from GetRandomPosition. */
    /* 0x30 */ Vector3 m_destination;
};
CHECK_SIZEOF_GC(BkChibiChaos, 0x3C);
CHECK_SIZEOF_PS2(BkChibiChaos, 0x40);

/* BkChaos::BkChaosTask (class name from RTTI): the BK_CHAOS gadget. */
class BkChaosTask : public EnemyTemplate<BkChaos, BkChaosAI> {
  public:
    BkChaosTask(Task *parent, SetAdapter *owner);
    virtual ~BkChaosTask();
    /* Registers and removes the enemy's data file with the resource manager (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF_GC(BkChaosTask, 0x3F8);
CHECK_SIZEOF_PS2(BkChaosTask, 0x4E0);

} // namespace BkChaos

#endif
