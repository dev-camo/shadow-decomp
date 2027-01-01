#ifndef GAME_GADGET_GADGETBUILDERCRASHINFOCTRL_H
#define GAME_GADGET_GADGETBUILDERCRASHINFOCTRL_H

#include "Game/Gadget/GadgetBuilder.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The qualified name of the class is known from RTTI; that GadgetBuilder is a namespace is
 * inferred, and so are the names of the members and of the two functions below. */
namespace GadgetBuilder {

/* A crash info of a gadget, with the records that belong to it. It only borrows the data, which has
 * to outlive it and all that its functions return. */
class CrashInfoCtrl {
  public:
    /* Takes the last crash info of gadgetData with the id, or none when gadgetData is null or has
     * none. */
    CrashInfoCtrl(GadgetData *gadgetData, int id);
    /* Matching workaround: empty, but declared. checked_delete<CrashInfoCtrl> (USA (GUPE8P)
     * 0x80208B5C) tests the pointer before calling operator delete and stays out of line, as the
     * compiler does when the class has a destructor; with the implicit destructor it inlines a bare
     * operator delete call into checked_deleter<CrashInfoCtrl>::operator() (measured). Revisit if
     * the class turns out to have members or a base with a destructor. */
    ~CrashInfoCtrl() {}

    /* The names in the crash info: null when it does not have the name, or without a crash info. */
    const char *GetCollisionName() const;
    const char *GetModelName() const;
    /* The part whose pieces fly off, or null. Not const: the function reads both members again
     * after each strcmp, which this compiler only does when `this` is not const (measured). The
     * same holds for GetCrashSound. */
    const ModelPartInfo *GetCrashPart();
    const char *GetWreckModelName() const;
    /* The sound of the crash, or null. */
    const SoundInfo *GetCrashSound();
    const char *GetWreckCollisionName() const;
    /* 1 without a crash info. */
    float GetHealth() const;
    const char *GetCrashSoundName() const;

    /* 0x00 */ GadgetData *m_gadgetData;
    /* 0x04 */ const CrashInfo *m_crashInfo;
};
CHECK_SIZEOF(CrashInfoCtrl, 0x8);

boost::shared_ptr<CrashInfoCtrl> CreateCrashInfoCtrl(GadgetData *gadgetData, int id);
/* Whether gadgetData has a crash info with the id; false when gadgetData is null. */
bool HasCrashInfo(GadgetData *gadgetData, int id);

} // namespace GadgetBuilder

#endif
