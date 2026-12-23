#ifndef GAME_EGGPIERROT_H
#define GAME_EGGPIERROT_H

#include "Game/EnemyBaseAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/EnemyWalkerCommon.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkEnemySetData.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Target;
class Task;
class ThrowBomb;
class UnkGadgetOwner_800C9CD0;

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

/* Original RTTI name, defined in Game/EggPierrotAI.cpp. The vtable (0x805522CC, USA (GUPE8P))
 * replaces the destructor and EnemyBaseAI slots 0x2C, 0x38, 0x3C and 0x48. */
class EggPierrotAI : public EnemyBaseAI {
  public:
    virtual ~EggPierrotAI();
    virtual void fn_8019E798();
    virtual void fn_8019D4D8();
    virtual void fn_8019D428();
    virtual void fn_8019D1C8();

  protected:
    // Fills field_0x74 from the virtual EnemyReferer's enemy, as BkGiantAI does.
    EggPierrotAI();

  public:
    // The constructor stores a dynamic_cast of the enemy's display component to EggPierrot here.
    /* 0x74 */ EggPierrot *field_0x74;

  private:
    EggPierrotAI(const EggPierrotAI &);
    EggPierrotAI &operator=(const EggPierrotAI &);
};

/* EggPierrot's placement parameters (placeholder type name), in the order of the EGG_PIERROT
 * parameter table. */
struct UnkEggPierrotSetData_8028AC50 : public UnkEnemySetDataCommon {
    /* Repeats UnkEnemySetData's seven defaults instead of deriving from that record: the original
     * expands this constructor in EggPierrot's (see UnkEnemySetData). */
    UnkEggPierrotSetData_8028AC50() {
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
    /* 0 (WANDER) or 1 (OFFSET), the table's labels. */
    /* 0x1C */ int appearType;
    /* The table's "NOT_USE" entry. */
    /* 0x20 */ int notUsed;
    /* "BakudanTime": BakudanManager passes it to the bomb it throws. */
    /* 0x24 */ float bakudanTime;
    /* "OffsetPos_X/Y/Z": added to the start position for the OFFSET appear type (1). */
    /* 0x28 */ float offsetX;
    /* 0x2C */ float offsetY;
    /* 0x30 */ float offsetZ;
};
CHECK_SIZEOF(UnkEggPierrotSetData_8028AC50, 0x34);

/* EggPierrot::PierrotBall (class name from RTTI): the ball the enemy stands on. */
class PierrotBall {
  public:
    /* What fn_8028B364 does each update. It is an enumeration: the PS2 release (SLUS-21261) keeps
     * the state in one byte (0x55B578). The names are inferred from that function. */
    enum State {
        STATE_START, /* sets flag 1 of the target and goes on as in STATE_ROLL */
        STATE_ROLL   /* rolls with the enemy; no code of the enemy or its AI sets it */
    };

    explicit PierrotBall(EggPierrot *owner);
    ~PierrotBall();

    // Behaviour-based placeholder names (USA (GUPE8P) addresses).
    void fn_8028B364();
    void fn_8028B268();
    float fn_8028B260() const;
    void fn_8028B204();
    void fn_8028B1A8();
    void fn_8028B0C8();
    void fn_8028AF94(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_8028AF14(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_8028C00C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_8028AE94(const Vector3 &position, const UnkRotation3 &rotation);
    void fn_8028AD78(const Matrix34 &matrix);

    /* 0x00 */ EggPierrot *m_owner;
    /* 0x04 */ UnkRotation3 field_0x4;
    /* 0x10 */ boost::shared_ptr<Target> field_0x10;
    /* 0x18 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> field_0x18;
    /* 0x20 */ Unk801A35AC m_model;
    /* 0x28 */ float field_0x28;
    /* 0x2C */ float field_0x2C;
    /* 0x30 */ bool field_0x30;
    /* 0x34 */ State m_state;
    /* 0x38 */ float field_0x38;
    /* 0x3C */ UnkSoundHandle_801D3DC8 field_0x3C;
    /* 0x58 */ UnkBitFlagWord<unsigned long> field_0x58;
};
CHECK_SIZEOF(PierrotBall, 0x5C);

/* EggPierrot::BakudanManager (class name from RTTI): the bombs the enemy carries and throws. */
class BakudanManager {
  public:
    explicit BakudanManager(EggPierrot *owner);
    ~BakudanManager();

    // Behaviour-based placeholder names (USA (GUPE8P) addresses).
    void fn_8028C5D8();
    void fn_8028C4E8();
    void fn_8028C42C();
    void fn_8028C284();
    void fn_8028C100();
    void fn_8028C010();

    /* What fn_8028C5D8 does each update. It is an enumeration: the PS2 release (SLUS-21261) keeps
     * the state in one byte (0x55C9FC). The names are inferred from that function. */
    enum State {
        STATE_START,    /* refills the bombs and goes on to STATE_REFILL */
        STATE_REFILL,   /* refills the bombs */
        STATE_THROW,    /* throws the third bomb and returns to STATE_START */
        STATE_FADE_OUT, /* lets the bombs fade out */
        STATE_NONE      /* nothing; no code of the enemy or its AI sets it */
    };

    /* Sets the state that fn_8028C5D8 runs. Matching workaround: an inferred inline member (name
     * inferred), of which no copy is known. The enemy's fn_80289CD4 and fn_80289D08 call the shared
     * pointer's operator-> (USA (GUPE8P) 0x80289CE4 and 0x80289D18; 0x559B18 and 0x559B48 in the
     * PS2 release, SLUS-21261), which the compiler leaves as a call only in the object expression
     * or an argument of an inline function's call that is a whole statement. Revisit when a release
     * with a copy turns up. */
    void SetState(State state) {
        m_state = state;
    }

    /* 0x00 */ EggPierrot *m_owner;
    /* 0x04 */ boost::weak_ptr<ThrowBomb> m_bombs[3];
    /* 0x1C */ State m_state;
    /* 0x20 */ UnkSoundHandle_801D3DC8 field_0x20;
};
CHECK_SIZEOF(BakudanManager, 0x3C);

/* Original RTTI name. Its vtable (0x80551890, USA (GUPE8P)) appends to the primary part, at
 * 0x234-0x288, the entries of its overrides of secondary-base slots, in the order declared below;
 * each is also reached through an adjustment thunk in that base's part. */
class EggPierrot : public EnemyWalkerCommon {
  public:
    EggPierrot();
    virtual ~EggPierrot();
    virtual void fn_8019B3A8(float dt);                                                     // 0x234
    virtual void fn_801A7FA0();                                                             // 0x238
    virtual void fn_801A86A8(float dt);                                                     // 0x23C
    virtual void fn_8017B718(unsigned char value);                                          // 0x240
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param); // 0x244
    virtual int fn_80191A58();                                                              // 0x248
    virtual void fn_801A84DC();                                                             // 0x24C
    virtual void fn_801919C0();                                                             // 0x250
    virtual void fn_8019B3A0();                                                             // 0x254
    virtual void fn_8019B3A4(float dt);                                                     // 0x258
    virtual void fn_8019B408(EnemyMotionEventArg &event);                                   // 0x25C
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);                            // 0x260
    virtual float fn_8019B4E8() const;                                                      // 0x264
    virtual int fn_8017E14C() const;                                                        // 0x268
    virtual int fn_8017EE98();                                                              // 0x26C
    virtual int fn_8019B4C8();                                                              // 0x270
    virtual int fn_8018019C() const;                                                        // 0x274
    virtual int fn_8017FA78();                                                              // 0x278
    virtual int fn_8019B4D0() const;                                                        // 0x27C
    virtual int fn_80180C58() const;                                                        // 0x280
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner);                               // 0x284
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner);                               // 0x288

    // True while the ball exists and its field_0x28 is at most 2 (behaviour from its body).
    bool fn_80289CA4() const;
    // Set the bomb manager's state to 0 and 3 (behaviour from their bodies).
    void fn_80289CD4();
    void fn_80289D08();

    /* 0x270 */ UnkEggPierrotSetData_8028AC50 m_setData;
    /* Set each update from whether the area contains the target position (fn_801A6944). */
    /* 0x2A4 */ bool field_0x2A4;
    /* 0x2A5 */ bool field_0x2A5;
    /* 0x2A8 */ boost::shared_ptr<BakudanManager> m_bakudan;
    /* 0x2B0 */ boost::shared_ptr<PierrotBall> m_ball;
    /* 0x2B8 */ Vector3 field_0x2B8;
    /* 0x2C4 */ Vector3 field_0x2C4;
    /* 0x2D0 */ Vector3 field_0x2D0;
    /* 0x2DC */ float field_0x2DC;
};
CHECK_SIZEOF(EggPierrot, 0x2E4);

/* EggPierrot::EggPierrotTask (class name from RTTI): the EGG_PIERROT gadget. */
class EggPierrotTask : public EnemyTemplate<EggPierrot, EggPierrotAI> {
  public:
    EggPierrotTask(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~EggPierrotTask();
    /* Allocates the enemy under task layer 14 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);
    static const char *s_name;
};
CHECK_SIZEOF(EggPierrotTask, 0x390);

} // namespace EggPierrot

#endif
