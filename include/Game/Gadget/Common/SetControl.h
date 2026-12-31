#ifndef GAME_GADGET_COMMON_SETCONTROL_H
#define GAME_GADGET_COMMON_SETCONTROL_H

#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

class SetAdapter;

/* What SetManager::ForEachAdapter passes to its callback (class name from RTTI); callbacks that
 * need more have a class derived from it. */
class SetAdapterEventArgs {
  public:
    /* The com id of the adapters to visit, or a negative number for all of them.
     * SetDataControl::ForEachAdapter compares only its low byte (name inferred). */
    /* 0x0 */ s32 m_comId;

    SetAdapterEventArgs() : m_comId(0) {}
    virtual ~SetAdapterEventArgs() {}
};
CHECK_SIZEOF(SetAdapterEventArgs, 0x8);

/* Returns null to end SetManager::ForEachAdapter. */
typedef SetAdapter *(*SetAdapterCallback)(SetAdapter *adapter, SetAdapterEventArgs *args);

/* Objects of the set data that sleep are not created until something wakes them up
 * (SetAdapter::FLAG_ASLEEP). The namespace is known from the RTTI name of its class; the names of
 * the functions are inferred from what they do and from that class. */
namespace SetControl {

/* The arguments of WakeupByRange (class name from RTTI, member names inferred). */
class WakeupByRangeEventArgs : public SetAdapterEventArgs {
  public:
    WakeupByRangeEventArgs() {}
    virtual ~WakeupByRangeEventArgs() {}

    /* 0x08 */ Vector3 m_center;
    /* 0x14 */ float m_rangeSquared;
};
CHECK_SIZEOF(WakeupByRangeEventArgs, 0x18);

/* Puts the objects with the com id to sleep: those that exist remove themselves. The low byte of
 * comId counts; Sleep and Wakeup take a word, since their callers pass words without narrowing them
 * (USA (GUPE8P) 0x80234818, 0x80234AD8, 0x80234F68, 0x80234F8C and 0x8031027C), which this compiler
 * does at every call to a u8 parameter. The only call to WakeupByRange passes the constant 100
 * (0x803125A0), so its int is inferred from the other two. */
void Sleep(int comId);
/* Wakes up the objects with the com id whose horizontal distance from center is at most the square
 * root of rangeSquared and which are within range of the camera. */
void WakeupByRange(int comId, const Vector3 &center, float rangeSquared);
/* Wakes up the objects with the com id. */
void Wakeup(int comId);

} // namespace SetControl

#endif
