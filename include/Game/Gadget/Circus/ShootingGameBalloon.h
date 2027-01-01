#ifndef GAME_GADGET_CIRCUS_SHOOTINGGAMEBALLOON_H
#define GAME_GADGET_CIRCUS_SHOOTINGGAMEBALLOON_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CharCommand.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Math/Random.h"
#include "Game/Common/Target.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cstring>
#include "layout_check.h"

namespace ShootingGame {

namespace Kind {

/* The balloon kinds (ShootingGame::Kind::__Kind from the RTTI names of the RandomSampling
 * instances). The enumerator names are inferred from the models: a kind is the index of its model
 * in SHOOTINGGAMEBALLOON.BIN, where they are called "normal", "egg", "bonus" and "ghost". A burst
 * balloon adds 1 (Normal), -2 (Egg) or 2 (Bonus) to the count of its shooting game entry, or
 * nothing (Ghost). The four bytes of the "Rate" parameter give the numbers of balloons of each
 * kind. Its label calls them B, N, E and G, although the first counts the normal balloons and the
 * second the bonus ones. */
enum __Kind { Normal = 0, Egg = 1, Bonus = 2, Ghost = 3 };

} // namespace Kind

/* ShootingGame::RandomSampling (class name from the RTTI names of its shared_ptr deleters): a
 * random sample of a fixed size from the values added to it (Add keeps each of the values seen so
 * far with the same chance), which is then shuffled and taken one by one. Method names are
 * inferred. The members are defined below the class. */
template <class T> class RandomSampling {
  public:
    RandomSampling(int size);
    ~RandomSampling();

    /* Offers value to the sample. */
    void Add(T value);
    /* Removes the last sampled value and returns it. */
    T Pop();
    /* Puts the sampled values in random order. */
    void Shuffle();

    /* 0x0 */ T *m_values;
    /* 0x4 */ int m_size;  /* the sample size, lowered by Pop */
    /* 0x8 */ int m_count; /* the number of values offered */
};

/* Only the first value is cleared (sizeof(T) bytes), as in the original. */
template <class T> RandomSampling<T>::RandomSampling(int size) {
    m_values = new T[size];
    memset(m_values, 0, sizeof(T));
    m_size = size;
    m_count = 0;
}

template <class T> RandomSampling<T>::~RandomSampling() {
    delete[] m_values;
    m_values = 0;
    m_size = 0;
    m_count = 0;
}

template <class T> void RandomSampling<T>::Add(T value) {
    if (++m_count <= m_size) {
        m_values[m_count - 1] = value;
    } else {
        int index = m_count * RandomFloat();

        if (index < m_size) {
            m_values[index] = value;
        }
    }
}

template <class T> T RandomSampling<T>::Pop() {
    return m_values[--m_size];
}

template <class T> void RandomSampling<T>::Shuffle() {
    for (int i = 0; i < m_size; i++) {
        int other = m_size * RandomFloat();
        T value = m_values[i];

        m_values[i] = m_values[other];
        m_values[other] = value;
    }
}

/* What a balloon is created with (name inferred; the binary does not name it). The generator fills
 * one per balloon; the balloon keeps a copy. */
struct BalloonParam {
    BalloonParam() : m_speed(0.0f), m_height(0.0f), m_kind(Kind::Normal), m_id(-1) {}

    /* Copies the members one by one, the position with the vector's out-of-line assignment. */
    BalloonParam &operator=(const BalloonParam &other) {
        m_position = other.m_position;
        m_speed = other.m_speed;
        m_height = other.m_height;
        m_kind = other.m_kind;
        m_id = other.m_id;
        m_generator = other.m_generator;
        return *this;
    }

    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ float m_speed;  /* rise per unit of dt, scaled by 30 */
    /* 0x10 */ float m_height; /* the balloon is finished once it has risen this far */
    /* 0x14 */ Kind::__Kind m_kind;
    /* 0x18 */ s32 m_id; /* the shooting game entry, or -1 */
    /* The character info of the generator, which receives a DeadCommand when the balloon bursts. */
    /* 0x1C */ boost::weak_ptr<GadgetCharInfo> m_generator;
};
CHECK_SIZEOF_GC(BalloonParam, 0x24);

/* ShootingGame::Balloon (class name from RTTI): one balloon of the PARK_BALLOON gadget. It rises
 * from its start position until it has risen m_param.m_height, or bursts when an attack hits it:
 * then it changes the count of its shooting game entry by its kind, sends a DeadCommand to the
 * generator, starts the kind's effect and plays the kind's sounds. Method names marked
 * "(name inferred)" are not original. */
class Balloon : public Task {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0, /* until the first update */
        STATE_RISING = 1,
        STATE_BURST = 2, /* hit by an attack; the next update changes the count */
        STATE_FINISHED = 3
    };

    Balloon(Task *parent, const BalloonParam &param);
    virtual ~Balloon();
    virtual void Update(float dt);

    /* Creates a balloon under the Gadget root (name inferred). */
    static void Create(const BalloonParam &param);

    /* Places the model at the character info and the target 10 units above it (name inferred). */
    void UpdateModelMatrix();
    /* The damage callback: a rising balloon bursts unless the attack is a jump (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x28 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x30 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x38 */ boost::shared_ptr<Target> m_target;
    /* 0x40 */ State m_state;
    /* 0x44 */ BalloonParam m_param;
};
CHECK_SIZEOF_GC(ShootingGame::Balloon, 0x68);
CHECK_SIZEOF_PS2(ShootingGame::Balloon, 0x80);

/* The gadget parameters in the order of the descriptor's table. The constructor clears them. */
struct BalloonGeneratorParams {
    BalloonGeneratorParams()
        : height(0.0f), radius(0.0f), minSpeed(0.0f), maxSpeed(0.0f), num(0), maxNum(0), rate(0),
          sec(0.0f), id(0) {}

    /* 0x00 */ float height;   /* Height */
    /* 0x04 */ float radius;   /* Radius */
    /* 0x08 */ float minSpeed; /* MinSpeed */
    /* 0x0C */ float maxSpeed; /* MaxSpeed */
    /* 0x10 */ s32 num;        /* Num: balloons per round */
    /* 0x14 */ s32 maxNum;     /* MaxNum */
    /* Rate: four byte counts, from the most significant byte B, N, E and G (see Kind). */
    /* 0x18 */ u32 rate;
    /* 0x1C */ float sec; /* Sec: the time between two rounds */
    /* 0x20 */ s32 id;    /* Id: the shooting game entry, or 0 for none */
};
CHECK_SIZEOF(ShootingGame::BalloonGeneratorParams, 0x24);

/* ShootingGame::BalloonGenerator (class name from RTTI; the gadget's descriptor is
 * "PARK_BALLOON"): every Sec units of dt it creates a round of Num balloons of random kinds at
 * random angles on a circle of the given radius around itself. With an Id it starts once the
 * shooting game entry is started and finishes when it is finished; without one it finishes after
 * MaxNum of its balloons have burst. Method names marked "(name inferred)" are not original. */
class BalloonGenerator : public Gadget {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0,   /* after construction or a reset, until the next update */
        STATE_WAITING = 1, /* for the shooting game entry to start */
        STATE_ACTIVE = 2,
        STATE_FINISHED = 3
    };

    BalloonGenerator(Task *parent, SetAdapter *owner);
    virtual ~BalloonGenerator();
    virtual void UpdateBody(float dt);
    /* Reads the owner again and draws a debug cylinder of the gadget's height and radius, centred
     * half the height above the gadget and turned 90 degrees about x. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests SHOOTINGGAMEBALLOON.BIN and calls ManagerTask::Init (name inferred). */
    static void Initialize();
    /* Calls ManagerTask::Release (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation and parameters and resets the state and the counters
     * (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Creates count balloons: their kinds are a random sample of the Rate counts and their angles
     * a random sample of count + 6 angles spaced evenly around the circle, turned by 13 degrees
     * more in each round (name inferred). */
    void Generate(int count);
    /* The character info's command handler: counts the DeadCommands, which the balloons send when
     * they burst (name inferred). */
    void OnCommand(CharCommand &command);

    static const char *s_name;

    /* 0x30 */ State m_state;
    /* 0x34 */ BalloonGeneratorParams m_params;
    /* 0x58 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x60 */ float m_timer;    /* counts down from Sec to the next round */
    /* 0x64 */ s32 m_burstCount; /* the DeadCommands received */
    /* 0x68 */ s32 m_roundCount; /* the rounds generated */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(ShootingGame::BalloonGenerator, 0x70);

} // namespace ShootingGame

#endif
