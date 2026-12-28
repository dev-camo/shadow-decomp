#ifndef GAME_EFFECTMANAGER_H
#define GAME_EFFECTMANAGER_H

#include "Game/EffectElement.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <cstdint>

namespace Effect {
namespace System {

struct UnkEffectFileData;
struct UnkEffectElementData2;
struct UnkEffectElementData3;
struct UnkEffectElementData4;
struct UnkEffectElementData5;
struct UnkEffectElementData6;
struct UnkEffectElementData7;
struct UnkEffectElementData8;
struct UnkEffectElementData9;
struct UnkEffectElementData10;

/* Class name from RTTI; method names, qualifiers and member names are inferred from use. */
class EffectManager {
  public:
    /* Last error recorded by Create / RelocateEffectFile. An enumeration in the original too: the
     * value is a word in the GameCube releases (USA (GUPE8P) 0x80425660) and a single byte in the
     * PS2 release (SLUS-21261, 0x5D3530), as the enumerations of the two compilers are. The names
     * are inferred from the error sites. ERROR_NONE is also retained when the launch info has no
     * file data. */
    enum ErrorCode {
        ERROR_NONE = 0,
        ERROR_NULL_LAUNCH_INFO = 1,
        ERROR_BAD_SIGNATURE = 2,
        ERROR_UNSUPPORTED_VERSION = 3,
        ERROR_ELEMENT_NOT_FOUND = 4,
        ERROR_CREATE_ELEMENT_FAILED = 5
    };

    EffectManager();
    virtual ~EffectManager();
    virtual boost::weak_ptr<EffectElement> Create(EffectLaunchInfo *info, int id);
    virtual boost::weak_ptr<EffectElement> Create(const boost::shared_ptr<EffectLaunchInfo> &info,
                                                  int id);
    virtual EffectElement *CreateElement(UnkEffectElementData *definition, EffectLaunchInfo *info);

    void Render(int group);
    void Update(float deltaTime);
    void Remove(boost::shared_ptr<EffectElement> element);
    void Clear();
    /* Checks an effect file and turns its offsets into pointers the first time. The parameter is
     * not a pointer to the file's record: with that type the compiler keeps data and the record in
     * one variable and sets up strncmp's arguments in another order (USA (GUPE8P) 0x80425884). */
    bool RelocateEffectFile(void *data);
    /* Each of these turns the offsets in one kind of record into pointers; base is the address
     * of the file, and 0 stays 0. They are expanded in RelocateEffectFile. The RC1 prototype
     * (disc ID GUPP8P) has them as functions with the same code (0x80422358-0x80422547). The
     * names are inferred. */
    void RelocateParticle(UnkEffectElementData2 *data, std::uintptr_t base);
    void RelocateArranger(UnkEffectElementData3 *data, std::uintptr_t base);
    void RelocateObject(UnkEffectElementData4 *data, std::uintptr_t base);
    void RelocateParticle3D(UnkEffectElementData5 *data, std::uintptr_t base);
    void RelocateRay(UnkEffectElementData6 *data, std::uintptr_t base);
    void RelocateLocus(UnkEffectElementData7 *data, std::uintptr_t base);
    void RelocateGlobalParam(UnkEffectElementData8 *data, std::uintptr_t base);
    void RelocateLensFlare(UnkEffectElementData9 *data, std::uintptr_t base);
    void RelocateShimmer(UnkEffectElementData10 *data, std::uintptr_t base);

    /* 0x04 */ boost::shared_ptr<EffectElement> m_updateHead;
    /* 0x0C */ boost::shared_ptr<EffectElement> m_updateTail;
    /* 0x14 */ boost::shared_ptr<EffectElement> m_renderHead;
    /* 0x1C */ boost::shared_ptr<EffectElement> m_renderTail;
    /* Two switches for all effects together (names inferred): Render draws none of them, and Update
     * removes those that have ended but updates none. The constructor clears both, and nothing in
     * the game sets them. */
    /* 0x24 */ bool m_hidden;
    /* 0x25 */ bool m_paused;
    /* Last error from Create / RelocateEffectFile. */
    /* 0x28 */ ErrorCode m_lastError;
};
CHECK_SIZEOF(EffectManager, 0x2C);

} // namespace System
} // namespace Effect

#endif
