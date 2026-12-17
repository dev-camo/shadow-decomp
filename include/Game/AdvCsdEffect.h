#ifndef GAME_ADVCSDEFFECT_H
#define GAME_ADVCSDEFFECT_H

#include "Game/CSD/CTexList.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "layout_check.h"

namespace AdvReal {

/* AdvReal::AdvCsdEffect (class name from the RTTI of its boost::checked_deleter; defined in
 * Game/AdvCsdEffect.cpp): two looping scenes of a CSD scene list that the Option phase keeps in a
 * boost::shared_ptr. The members' behaviour is read from their bodies; the method names are
 * placeholders and the parameter forms are inferred from the callers. */
class AdvCsdEffect {
  public:
    /* 0x80356044: constructs both scenes empty, then passes a copy of sceneList to fn_80355DAC,
     * which looks up the two scenes by the names at 0x805EDA6C (USA). */
    AdvCsdEffect(Chao::CSD::RCPtr<Chao::CSD::CSceneList> sceneList);
    /* 0x80355FE4: pauses and releases both scenes (fn_80355D0C), then destroys them. */
    ~AdvCsdEffect();

    /* Pauses each scene that is set and resets it to the null scene (lbl_805EE118). */
    void fn_80355D0C();
    /* Looks up the scenes named "Loop" and "Loop/Loop" in sceneList; each one that is found gets
     * the "Loop" motion and is resumed. Returns whether any was found. sceneList must be set. */
    bool fn_80355DAC(Chao::CSD::RCPtr<Chao::CSD::CSceneList> sceneList);
    /* Passes texList to virtual slot 0x24 of each scene that is set. */
    void fn_80355EB0(const Chao::CSD::RCPtr<Chao::CSD::CTexList> &texList);
    /* Calls fn_80366F9C on each scene that is set. */
    void fn_80355F54();

    /* 0x0 */ Chao::CSD::RCPtr<Chao::CSD::CScene> m_scenes[2]; /* name inferred */
};
CHECK_SIZEOF(AdvCsdEffect, 0x8);

} // namespace AdvReal

#endif
