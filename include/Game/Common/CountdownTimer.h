#ifndef GAME_COMMON_COUNTDOWNTIMER_H
#define GAME_COMMON_COUNTDOWNTIMER_H

#include "layout_check.h"

/* EnemyBaseAI and EggLastMech store the time left and the original duration together.
 * In the PS2 release (SLUS-21261), GunBigfoot's HoverAttack passes the pair to GetRatio
 * at 0x5564AC (target 0x5567C0). MoveOnPath and Flee inline the same calculation at
 * 0x41EBD0 and 0x60E0E4. The class and member names are inferred. */
class CountdownTimer {
  public:
    CountdownTimer() : m_time(0.0f), m_duration(0.0f) {}

    /* At zero the timer is still running. Callers test the bool (USA (GUPE8P) 0x8019B588
     * and 0x80310254, SLUS-21261 0x41E164). With a direct return MWCC branches on the
     * comparison without forming the bool. */
    bool IsExpired() const {
        bool expired = false;
        if (m_time < 0.0f) {
            expired = true;
        }
        return expired;
    }

    void Set(float time) {
        m_time = time;
        m_duration = time;
    }

    void Update(float dt) {
        m_time -= dt;
    }

    /* The time left, 0 once it has run out. */
    float GetRemaining() const {
        return m_time < 0.0f ? 0.0f : m_time;
    }

    /* The fraction left can be negative. A duration of 0.01 or less gives zero. */
    float GetRatio() const {
        return m_duration > 0.01f ? m_time / m_duration : 0.0f;
    }

  private:
    /* 0x0 */ float m_time;
    /* 0x4 */ float m_duration;
};
CHECK_SIZEOF(CountdownTimer, 0x8);

#endif
