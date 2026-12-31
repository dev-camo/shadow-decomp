#ifndef GAME_ADVERTISE_ADVCSDEFFECT_H
#define GAME_ADVERTISE_ADVCSDEFFECT_H

#include "Game/CSD/csdTexList.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "layout_check.h"

namespace AdvReal {

/* AdvReal::AdvCsdEffect (class name from the RTTI of its boost::checked_deleter; defined in
 * AdvCsdEffect.cpp): two looping scenes of a CSD scene list that the Option, StoryLibrary
 * and Title phases keep in a boost::shared_ptr. The method names and parameter forms are inferred
 * from their bodies and callers. */
class AdvCsdEffect {
  public:
    /* 0x80356044: constructs both scenes empty, then passes a copy of sceneList to Load, which
     * looks up the two scenes by the names at USA (GUPE8P) 0x805EDA6C. */
    AdvCsdEffect(Chao::CSD::RCPtr<Chao::CSD::CSceneList> sceneList);
    /* 0x80355FE4: pauses and releases both scenes (Clear), then destroys them. */
    ~AdvCsdEffect();

    /* Pauses each scene that is set and resets it to the null scene (g_nullScene). */
    void Clear();
    /* Looks up the scenes named "Loop" and "Loop/Loop" in sceneList; each one that is found gets
     * the "Loop" motion and is resumed. Returns whether any was found. sceneList must be set. */
    bool Load(Chao::CSD::RCPtr<Chao::CSD::CSceneList> sceneList);
    /* Draws each scene that is set with texList. */
    void Draw(const Chao::CSD::RCPtr<Chao::CSD::CTexList> &texList);
    /* Updates each scene that is set by the default step. */
    void Update();

    /* 0x0 */ Chao::CSD::RCPtr<Chao::CSD::CScene> m_scenes[2]; /* name inferred */
};
CHECK_SIZEOF(AdvCsdEffect, 0x8);

} // namespace AdvReal

#endif
