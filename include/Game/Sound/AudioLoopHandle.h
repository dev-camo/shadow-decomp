#ifndef GAME_SOUND_AUDIOLOOPHANDLE_H
#define GAME_SOUND_AUDIOLOOPHANDLE_H

#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* A sound effect that goes on until its handle is stopped: AudioLoopManager stores a copy of the
 * handle and plays it again every frame. The class has no RTTI. Its name is inferred from the one
 * of the task, AudioLoopManagerTask; the names of its functions and members are inferred too.
 *
 * The assignment is the implicit one: it copies the members one by one, the position with the
 * vector's out-of-line assignment. It and the constructor stand in Dark Spin's file, each right
 * behind the function that uses it first in the game: they are weak copies. */
class AudioLoopHandle {
  public:
    /* The bits of m_flags. */
    enum Flag {
        FLAG_POSITION = 0x1, /* the sound has a position */
        FLAG_FOLLOW = 0x4    /* it is where m_followedPosition points, not m_position */
    };

    AudioLoopHandle()
        : m_owner(0), m_id(0), m_serial(0), m_option(0), m_volume(0), m_flags(0),
          m_followedPosition(0) {}
    /* Matching workaround: an empty inline destructor, inferred from AudioLoopManagerTask.cpp.
     * The list of handles there calls its allocator's destroy out of line, and that copy is empty
     * (USA (GUPE8P) 0x801D4694, one blr): the shape of a destroy that calls an inline destructor
     * under the game's inline depth of one. Without a declared destructor destroy is expanded and
     * has no copy (31 words of that unit differ). Units that destroy a handle now also emit an
     * unreferenced weak copy of the destructor, which the linker drops. Revisit when another unit
     * shows the handle's destructor. */
    ~AudioLoopHandle() {}
    /* True when the owner, the id and the serial number are equal. Matching workaround: an inline
     * comparison, inferred from AudioLoopManager::Remove (USA (GUPE8P) 0x801D4110). That function
     * computes this result as a bool, in the PS2 release (SLUS-21261) as well (0x3CF8AC), and
     * reaches the list element through an out-of-line call of the iterator's operator*
     * (0x801D41EC), which is what an expanded inline comparison whose argument is *it gives. The
     * three comparisons written out in the loop give a shorter loop without that call or the bool
     * (49 of 55 words differ). Revisit when another use of the comparison is found. */
    bool operator==(const AudioLoopHandle &other) const {
        return m_owner == other.m_owner && m_id == other.m_id && m_serial == other.m_serial;
    }
    /* Ends the sound: removes the stored copy, unless the handle has no owner, and clears the
     * handle. */
    void Stop();
    /* Has no effect on the stored copy, which AudioLoopManager plays: only this handle changes. The
     * one copy of this function is weak and stands behind its first caller in the game
     * (EggFleet::UpdateModelMatrix). */
    void SetPosition(const Vector3 *position) {
        m_position = *position;
    }

    /* The object that owns the sound: a task, or a falling stone of the STONE_POLE gadget. A handle
     * without an owner stands for no sound. */
    /* 0x00 */ void *m_owner;
    /* 0x04 */ u16 m_id;
    /* 0x06 */ u16 m_serial; /* tells the stored copies apart, see AudioLoopManager::Add */
    /* 0x08 */ u16 m_option; /* the options of AudioManager::Play (SEOption) */
    /* 0x0A */ s8 m_volume;  /* the volume of AudioManager::Play; nothing sets another one than 0 */
    /* 0x0B */ u8 m_flags;
    /* 0x0C */ Vector3 m_position;
    /* 0x18 */ const Vector3 *m_followedPosition;
};
CHECK_SIZEOF_GC(AudioLoopHandle, 0x1C);

/* These functions start a sound effect that goes on until AudioLoopHandle::Stop ends it, and return
 * its handle. They are defined in AudioLoopManagerTask.cpp; their names are inferred. For the
 * id 0xFFFF nothing is stored and the handle is empty.
 *
 * owner must not be null, which is not checked: Stop would not remove the sound then. A followed
 * position is read every frame, so it must stay valid until Stop. It may be null: every function
 * that AudioManager::Play passes it to tests it (USA (GUPE8P) 0x801D5C4C, 0x801D9584,
 * 0x801D96A8). */

/* A sound without a position. */
AudioLoopHandle PlayLoop(u16 id, void *owner);
/* At a copy of *position, which must not be null. */
AudioLoopHandle PlayLoopAt(u16 id, const Vector3 *position, void *owner);
/* Follows *position. */
AudioLoopHandle PlayLoopFollowing(u16 id, const Vector3 *position, void *owner);
/* Follows *position, with the options that the sound's record asks for (SE_OPTION_TABLE). */
AudioLoopHandle PlayLoopFollowingByTable(u16 id, const Vector3 *position, void *owner);

#endif
