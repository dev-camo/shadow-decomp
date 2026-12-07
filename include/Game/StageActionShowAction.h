#ifndef GAME_STAGEACTIONSHOWACTION_H
#define GAME_STAGEACTIONSHOWACTION_H

#include "Game/StageAction.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class UnkLayer_8004DFB0;
class RednerDrawArgs;

namespace Chao {
namespace CSD {
class CProject;
}
} // namespace Chao

namespace StageAction {

class ShowAction : public IAction {
  public:
    /* Sets lbl_8057D6A0.field_0xA8 flag, pauses sound in mode 1 (requires live sound manager),
     * clears lbl_8057D6A0.field_0x60.field_0x0 and field_0xD1, registers OnDraw on layer level 21
     * (requires fn_80046178() and its level-21 layer non-null), loads "CsdFiles/2P_Start", clears
     * field_0x148, and stops BGM via fn_801D522C. */
    ShowAction();
    /* Resumes sound (requires live sound manager), sets field_0xD1 = 1, deletes m_project, sets
     * field_0x148 = 1, and starts "sng_stg0800.adx" via fn_801D524C. */
    ~ShowAction();

    /* Drives the 5-state 2P intro sequence (0..4): plays P1 intro event + "1P" CSD motion, then
     * P2 intro event + "2P" CSD motion, then fades in and plays "Start" CSD motion before
     * requesting stage action 3. Requires live sound manager, non-null fn_801723E0() (with
     * non-null field_0x0 immediately after fn_8017430C in states 0 and 1), non-null m_project,
     * non-null m_project->GetScene("Start") in state 3 when m_sceneStarted is true, and non-null
     * fn_80074470() in state 4. */
    virtual void fn_8017458C(); /* 0x8034897C */

    /* Draws m_project when m_project is non-null and m_sceneStarted is set (name inferred). */
    void OnDraw(RednerDrawArgs &args); /* 0x8034893C */
    /* Plays the 2P intro voice for player (0 or 1) based on lbl_8057D6A0.field_0x130 and
     * field_0x144 (requires live sound manager). */
    void fn_8034888C(int player); /* 0x8034888C */

    /* 0x04 */ s32 m_state;                                  /* name inferred; 0..4 */
    /* 0x08 */ boost::shared_ptr<UnkLayer_8004DFB0> m_layer; /* name inferred */
    /* 0x10 */ Chao::CSD::CProject *m_project;               /* name inferred */
    /* 0x14 */ bool m_sceneStarted;                          /* name inferred */

  private:
    ShowAction(const ShowAction &);
    ShowAction &operator=(const ShowAction &);
};
CHECK_SIZEOF(ShowAction, 0x18);

} // namespace StageAction

#endif
