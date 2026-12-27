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
    /* Last error from Create / RelocateEffectFile: 0 none (also when the launch information has
     * no file data), 1 null info, 2 bad signature, 3 unsupported version, 4 id not found,
     * 5 element creation failed or inactive. */
    /* 0x28 */ unsigned int m_lastError;
};
CHECK_SIZEOF(EffectManager, 0x2C);

} // namespace System
} // namespace Effect

#endif
