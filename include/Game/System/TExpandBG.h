#ifndef GAME_SYSTEM_TEXPANDBG_H
#define GAME_SYSTEM_TEXPANDBG_H

#include <dolphin/types.h>
#include "Game/System/Task.h"
#include "Game/System/Thread.h"
#include "layout_check.h"

/* Called with the expanded size and the caller's argument once data is expanded (type name
 * inferred). */
typedef void (*ExpandCallback)(int size, void *arg);

/* A thread that expands compressed data in the background (class name from RTTI; it registers as
 * "Expanding"). Its single step waits on GetDiscErrorThreadQueue's queue when there is one,
 * expands m_source into m_destination with Expand2 and posts a TExpandNotice that calls the
 * callback on the game's task thread. Defined in TExpandBG.cpp. */
class TExpandBG : public SonicteamUSA::System::Thread {
  public:
    TExpandBG(u8 *source, u8 *destination, ExpandCallback callback, void *arg);
    virtual ~TExpandBG();
    virtual bool Step();
    void PostNotice(); // name inferred

    /* 0x330 */ u8 *m_source;
    /* 0x334 */ u8 *m_destination;
    /* 0x338 */ ExpandCallback m_callback;
    /* 0x33C */ int m_size; /* the expanded size, set by Step */
    /* 0x340 */ void *m_arg;
};
CHECK_SIZEOF(TExpandBG, 0x348);

/* The task that reports a finished expansion (class name from RTTI): its first update calls the
 * callback with the size and argument, forgets the thread and marks itself finished. Defined in
 * TExpandBG.cpp. */
class TExpandNotice : public Task {
  public:
    TExpandNotice(TExpandBG *thread, Task *parent, ExpandCallback callback, int size, void *arg);
    virtual ~TExpandNotice();
    virtual void Update(float dt);

    /* 0x28 */ ExpandCallback m_callback;
    /* 0x2C */ int m_size;
    /* 0x30 */ void *m_arg;
    /* 0x34 */ TExpandBG *m_thread;
};
CHECK_SIZEOF(TExpandNotice, 0x38);

/* Expands the compressed data at source into destination and returns the expanded size (an LZ
 * format with eight flag bits per byte, read from the lowest bit; a 0 flag bit followed by a 1 bit
 * gives a two-byte match whose zero value ends the data). An unstripped PS2 binary of Sonic Heroes
 * has the function under this name, with the same two pointers as parameters; it expands the files
 * of the ".one" archives there too. */
int Expand2(void *source, void *destination);

#endif
