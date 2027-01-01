#ifndef GAME_PLAYER_PLAYERHISTORY_H
#define GAME_PLAYER_PLAYERHISTORY_H

#include "Game/Player/PlayerStatus.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;

namespace Player {

class PlayerBase;

/* The state of a player in one update, 0x70 bytes (the names of the class, its members and its
 * function are inferred). The NPCs read the records of the player that they follow. */
struct PlayerHistoryRecord {
    ~PlayerHistoryRecord();
    /* Copies the state of player. */
    void Save(PlayerBase *player);

    /* 0x00 */ Vector3 inputVector;
    /* 0x0C */ Vector3 position;
    /* 0x18 */ Vector3 velocity;
    /* 0x24 */ Vector3 acceleration;
    /* 0x30 */ Vector3 normal;
    /* 0x3C */ Vector3 forward;
    /* 0x48 */ Angle3 rotation;
    /* "" without a behaviour. */
    /* 0x54 */ const char *behaviorName;
    /* 0x58 */ PlayerStatusFlags status;
    /* See PlayerTouch. */
    /* 0x64 */ BitSet32 touchFlags;
    /* 0x68 */ u32 stageFrameCount;
    /* 0x6C */ float frameTime;
};
CHECK_SIZEOF_GC(PlayerHistoryRecord, 0x70);
CHECK_SIZEOF_PS2(PlayerHistoryRecord, 0x90);

/* The states of a player in the last 120 updates, 0x20 bytes. PlayerBase::Initialize creates it.
 * The North American Xbox release calls it a history: when pos is 120 or more, GetRecord prints
 * there, in Japanese, "the history to get is too old pos[%d]" (0x916D0). The other names are
 * inferred. */
class PlayerHistory {
  public:
    enum { RECORD_COUNT = 120 };

    explicit PlayerHistory(PlayerBase *player);
    ~PlayerHistory();
    /* Stores the player's state in place of the oldest record. */
    void AddRecord();
    /* Empty. The North American Xbox release passes the command to it (0x254160); the const
     * reference is inferred. In the E3 2005 prototype (G9SJ8P) the function in its place keeps the
     * names of the last 64 commands and the frames in which they came (0x800C6B58). */
    void AddCommand(const CharCommand &command);
    /* Returns the record that is pos updates older than the newest one. pos must be 0 to 119
     * (unchecked). */
    PlayerHistoryRecord *GetRecord(int pos);

    /* 0x00 */ PlayerBase *m_player;
    /* 0x04 */ PlayerHistoryRecord *m_records;
    /* The index of the newest record. */
    /* 0x08 */ int m_index;
    /* The constructor clears these three and field_0x1C; nothing else uses them. */
    /* 0x0C */ int field_0xC;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ int field_0x14;
    /* 0x18 */ int m_recordCount;
    /* 0x1C */ int field_0x1C;

  private:
    /* Copying is disabled: the object owns its records. Declared and not defined. */
    PlayerHistory(const PlayerHistory &);
    PlayerHistory &operator=(const PlayerHistory &);
};
CHECK_SIZEOF(PlayerHistory, 0x20);

} // namespace Player

#endif
