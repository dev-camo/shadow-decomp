#ifndef GAME_ENEMY_EGGPIERROT_H
#define GAME_ENEMY_EGGPIERROT_H

#include "Game/Enemy/EnemyBaseAI.h"
#include "Game/Enemy/EnemyTemplate.h"
#include "Game/Enemy/EnemyWalkerCommon.h"
#include "Game/System/BitSet.h"
#include "Game/Enemy/EnemySetData.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Target;
class Task;
class ThrowBomb;
class SetAdapter;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace EggPierrot {

class EggPierrot;

/* Original RTTI name, defined in EggPierrotAI.cpp. The vtable at 0x805522CC in USA
 * (GUPE8P) overrides the destructor, PreUpdate, OnStart, OnWait and OnAttack. */
class EggPierrotAI : public EnemyBaseAI {
  public:
    virtual ~EggPierrotAI();
    virtual void PreUpdate();
    virtual void OnStart();
    virtual void OnWait();
    virtual void OnAttack();

  protected:
    // Fills m_pierrot from the virtual EnemyReferer's enemy, as BkGiantAI does.
    EggPierrotAI();

  public:
    // The constructor stores a dynamic_cast of the enemy's display component to EggPierrot here
    // (name inferred).
    /* 0x74 */ EggPierrot *m_pierrot;

  private:
    EggPierrotAI(const EggPierrotAI &);
    EggPierrotAI &operator=(const EggPierrotAI &);
};

/* EggPierrot's placement parameters (name inferred), in the order of the EGG_PIERROT parameter
 * table. */
struct EggPierrotSetData : public EnemySetDataCommon {
    /* Repeats EnemySetData's seven defaults instead of deriving from that record: the original
     * expands this constructor in EggPierrot's (see EnemySetData). */
    EggPierrotSetData() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        moveSpeedRatio = 1.0f;
        appearType = 0;
        notUsed = 0;
        bakudanTime = 5.0f;
        offsetX = 0.0f;
        offsetY = 0.0f;
        offsetZ = 0.0f;
    }

    /* 0x18 */ float moveSpeedRatio;
    /* EggPierrot::AppearType (0 WANDER, 1 OFFSET, from the table's labels). */
    /* 0x1C */ int appearType;
    /* The table's "NOT_USE" entry. */
    /* 0x20 */ int notUsed;
    /* "BakudanTime": BakudanManager passes it to the bomb it throws. */
    /* 0x24 */ float bakudanTime;
    /* "OffsetPos_X/Y/Z": added to the start position for APPEAR_OFFSET (1). */
    /* 0x28 */ float offsetX;
    /* 0x2C */ float offsetY;
    /* 0x30 */ float offsetZ;
};
CHECK_SIZEOF(EggPierrotSetData, 0x34);

/* EggPierrot::PierrotBall (class name from RTTI): the ball the enemy stands on. */
class PierrotBall {
  public:
    /* What Update does each frame. It is an enumeration: the PS2 release (SLUS-21261) keeps the
     * state in one byte (0x55B578). The names are inferred from Update. */
    enum State {
        STATE_START, /* enables the target and goes on as in STATE_ROLL */
        STATE_ROLL   /* rolls with the enemy; no code of the enemy or its AI sets it */
    };

    /* m_flags bits (names inferred from OnDamage, which sets them; nothing reads them). */
    enum Flag {
        /* Set by every hit. */
        FLAG_DAMAGED = 0,
        /* Set when a hit takes m_hp below 0. */
        FLAG_HP_DEPLETED = 1
    };

    explicit PierrotBall(EggPierrot *owner);
    ~PierrotBall();

    /* Non-virtual methods and members below have behaviour-inferred names. */
    /* Updates the radius, rolls the ball with the enemy's velocity, keeps the rolling sound
     * playing while moving, updates collision and target positions, and renders the model. */
    void Update();
    /* Spawns the death explosion scaled to m_hp, shakes the camera, vibrates the pads, and plays
     * SE_EN079_PIERROT09. */
    void Explode();
    /* Returns the current visual and collision radius m_radius. */
    float GetRadius() const;
    /* Hides the ball model, disables target flag 1, and disables collision. */
    void Hide();
    /* Shows the ball model, enables target flag 1, and enables collision. */
    void Show();
    /* Moves m_radius towards the target radius derived from m_hp at 8 * m_radiusSpeedScale per
     * second. */
    void UpdateRadius();
    /* Attack collision callbacks bound to the ball's CharaColliAttack. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Passes the ball's position and rotation to ApplyMatrix as one transform. */
    void SetTransform(const Vector3 &position, const Angle3 &rotation);
    /* Applies matrix and uniform scale (m_radius / 12.0f) to the ball frame. */
    void ApplyMatrix(const Matrix34 &matrix);

    /* 0x00 */ EggPierrot *m_owner;
    /* 0x04 */ Angle3 m_rotation;
    /* 0x10 */ boost::shared_ptr<Target> m_target;
    /* 0x18 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_collision;
    /* 0x20 */ EnemyModel m_model;
    /* Starts at 6.0f; OnDamage subtracts incoming damage and clamps at 0.0f. */
    /* 0x28 */ float m_hp;
    /* Starts at 12.0f; UpdateRadius moves it towards the target radius for m_hp. */
    /* 0x2C */ float m_radius;
    /* Unread 4-byte member: places m_state at 0x34 (lbu at 0x55B578) and m_radiusSpeedScale at
     * 0x38 (lwc1 at 0x55B084) in the PS2 release (SLUS-21261). */
    /* 0x30 */ u32 field_0x30;
    /* 0x34 */ State m_state;
    /* Starts at 1.0f; OnDamage adds 0.5f each hit, speeding up UpdateRadius. */
    /* 0x38 */ float m_radiusSpeedScale;
    /* 0x3C */ AudioLoopHandle m_rollSound;
    /* 0x58 */ BitSet32 m_flags; /* Flag bits */
};
CHECK_SIZEOF_GC(PierrotBall, 0x5C);
CHECK_SIZEOF_PS2(PierrotBall, 0x80);

/* EggPierrot::BakudanManager (class name from RTTI): the bombs the enemy carries and throws. */
class BakudanManager {
  public:
    explicit BakudanManager(EggPierrot *owner);
    ~BakudanManager();

    /* Non-virtual methods below have behaviour-inferred names. */
    /* Updates bomb positions and runs the active m_state step. */
    void Update();
    /* Spawns any missing bombs at alpha 0 and aligns them to the owner's model frames. */
    void SpawnAll();
    /* Ends the tasks of all carried bombs and stops the looped sound m_sound. */
    void ClearAll();
    /* Spawns missing bombs, fades carried bombs in to alpha 1, and starts m_sound
     * (SE_EN071_PIERROT01). */
    void Refill();
    /* Fades carried bombs out, ends those whose alpha drops below 0, and stops m_sound. */
    void FadeOut();
    /* Copies the owner's three bomb frame matrices onto the carried bombs. */
    void UpdatePositions();

    /* What Update does each frame. It is an enumeration: the PS2 release (SLUS-21261) keeps the
     * state in one byte (0x55C9FC). The names are inferred from Update. */
    enum State {
        STATE_START,    /* refills the bombs and goes on to STATE_REFILL */
        STATE_REFILL,   /* refills the bombs */
        STATE_THROW,    /* throws the third bomb and returns to STATE_START */
        STATE_FADE_OUT, /* lets the bombs fade out */
        STATE_NONE      /* nothing; no code of the enemy or its AI sets it */
    };

    /* Sets the state that Update runs. Matching workaround: an inferred inline member (name
     * inferred), of which no copy is known. The enemy's StartBakudan and StopBakudan call the
     * shared pointer's operator-> (USA (GUPE8P) 0x80289CE4 and 0x80289D18; 0x559B18 and 0x559B48
     * in the PS2 release, SLUS-21261), which the compiler leaves as a call only in the object
     * expression or an argument of an inline function's call that is a whole statement. Revisit
     * when a release with a copy turns up. */
    void SetState(State state) {
        m_state = state;
    }

    /* 0x00 */ EggPierrot *m_owner;
    /* 0x04 */ boost::weak_ptr<ThrowBomb> m_bombs[3];
    /* 0x1C */ State m_state;
    /* 0x20 */ AudioLoopHandle m_sound;
};
CHECK_SIZEOF_GC(BakudanManager, 0x3C);
CHECK_SIZEOF_PS2(BakudanManager, 0x50);

/* Original RTTI name. Its vtable (0x80551890, USA (GUPE8P)) appends to the primary part, at
 * 0x234-0x288, the entries of its overrides of secondary-base slots, in the order declared below;
 * each is also reached through an adjustment thunk in that base's part. */
class EggPierrot : public EnemyWalkerCommon {
  public:
    /* Appear modes of EggPierrotSetData::appearType (names inferred). */
    enum AppearType { APPEAR_WANDER = 0, APPEAR_OFFSET = 1 };

    /* The motions of the enemy, for SetMotion: the indices of the sequences in its table (names
     * inferred). They are int constants and not an enum because the original has no branch in the
     * functions that return one of two. */
    static const int MOTION_WAIT = 0;
    static const int MOTION_MOVE = 1;
    static const int MOTION_DASH_ATTACK = 2;
    static const int MOTION_FALL = 3;
    static const int MOTION_OTTOTO = 4;
    static const int MOTION_DAMAGE = 5;
    static const int MOTION_DEAD = 6;

    EggPierrot();
    virtual ~EggPierrot();
    virtual void UpdateDisplay(float dt);                                                // 0x234
    virtual void CheckAppearance();                                                      // 0x238
    virtual void BeginStatusUpdate(float dt);                                            // 0x23C
    virtual void SetHidden(bool hidden);                                                 // 0x240
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param); // 0x244
    virtual ScoreId GetScoreId();                                                        // 0x248
    virtual void OnDeath();                                                              // 0x24C
    virtual void CreateRender();                                                         // 0x250
    virtual void SetupDisplay();                                                         // 0x254
    virtual void UpdateMotion(float dt);                                                 // 0x258
    virtual void OnMotionEvent(EnemyMotionEventArg &event);                              // 0x25C
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event);                               // 0x260
    virtual float GetMaxHp() const;                                                      // 0x264
    virtual int GetWaitMotion() const;                                                   // 0x268
    virtual int GetMoveMotion();                                                         // 0x26C
    virtual int GetFallMotion();                                                         // 0x270
    virtual int GetCautionMotion() const;                                                // 0x274
    virtual int GetAttackMotion();                                                       // 0x278
    virtual int GetDamageMotion() const;                                                 // 0x27C
    virtual int GetDeadMotion() const;                                                   // 0x280
    virtual void ResetFromSetData(SetAdapter *owner);                                    // 0x284
    virtual void LoadSetData(SetAdapter *owner);                                         // 0x288

    /* True while m_ball exists and its m_hp is at most 2.0f (name inferred). */
    bool IsBallWeak() const;
    /* Set m_bakudan's state to STATE_START and STATE_FADE_OUT (names inferred). */
    void StartBakudan();
    void StopBakudan();
    /* Returns the bomb fuse time from m_setData (name inferred; PS2 release (SLUS-21261) keeps an
     * out-of-line copy at 0x55CD10 called at 0x55CC14 in BakudanManager::Update). */
    float GetBakudanTime() const {
        return m_setData.bakudanTime;
    }

    /* 0x270 */ EggPierrotSetData m_setData;
    /* Set each update from m_boundary.IsInMoveRange (whether the target is within the
     * moveRange circle, not IsInBoundary's search cylinder; name inferred). */
    /* 0x2A4 */ bool m_isTargetInMoveRange;
    /* Set during BakudanAttack to allow a MOTION_EVENT_ATTRIBUTE of the kind ATTACK to throw a bomb
     * (name inferred). */
    /* 0x2A5 */ bool m_canThrowBomb;
    /* 0x2A8 */ boost::shared_ptr<BakudanManager> m_bakudan;
    /* 0x2B0 */ boost::shared_ptr<PierrotBall> m_ball;
    /* 0x2B8 */ Vector3 field_0x2B8;
    /* 0x2C4 */ Vector3 field_0x2C4;
    /* 0x2D0 */ Vector3 field_0x2D0;
    /* 0x2DC */ float field_0x2DC;
};
CHECK_SIZEOF_GC(EggPierrot, 0x2E4);

/* EggPierrot::EggPierrotTask (class name from RTTI): the EGG_PIERROT gadget. */
class EggPierrotTask : public EnemyTemplate<EggPierrot, EggPierrotAI> {
  public:
    EggPierrotTask(Task *parent, SetAdapter *owner);
    virtual ~EggPierrotTask();
    /* Registers and removes the stage's variant data file with the resource manager (names
     * inferred). */
    static void Initialize();
    static void Finalize();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF_GC(EggPierrotTask, 0x390);
CHECK_SIZEOF_PS2(EggPierrotTask, 0x470);

} // namespace EggPierrot

#endif
