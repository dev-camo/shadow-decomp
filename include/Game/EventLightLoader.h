#ifndef GAME_EVENTLIGHTLOADER_H
#define GAME_EVENTLIGHTLOADER_H

#include "Game/UnkCameraResource_80011CE8.h"
#include "Game/UnkLightAnim_80048A44.h"
#include <dolphin/types.h>
#include "layout_check.h"

class TOneFile;

/* Loads and updates an event scene's .SNN light animation (class, method, and field names
 * inferred; the original class name is unknown). 0x54-byte extent bounded by
 * TPjsEventActionScene's constructor (USA (GUPE8P) 0x80171A68) placing this member at 0x1E0 and the
 * next member at 0x234, with a 0x40-byte filename buffer at 0x12 plus 2 bytes of tail alignment
 * padding. In the North American Xbox release, IsLoading (0x22C2A0), Load (0x22C380), SetFrame
 * (0x22C410), and Unload (0x22C460) receive this in ecx, Load checks m_data == NULL with an
 * assertion message for multiple lights in one scene (0x46E66C), and OnLoaded (0x22C2B0) logs
 * "%08x %s .. Light CB".
 *
 * Preconditions and unchecked failure paths: Load requires a valid archive/index
 * (TOneFile::GetEntry non-null) and a name fitting in m_fileName[0x40]; TOneFile::OneFileLoadData
 * retains this until the asynchronous read completes, so the object must remain live until
 * OnLoaded runs. If TOneFile::OneFileLoadData invokes OnLoaded with null data after a failed read,
 * data is passed unchecked to fn_80010648; if UnkLightAnim_80048A44 allocation fails, m_lightAnim
 * is stored as null and Update is still called, passing null to UnkLightAnim_80048A44::Update
 * whenever m_frame >= 0. When m_motion is null (no NSML chunk found), the light animation is
 * created without values (see Game/UnkLightAnim_80048A44.h). Update requires non-zero
 * g_gameState.refreshRate when m_frame >= 0. */
struct EventLightLoader {
    /* Clears the members and the file name. */
    EventLightLoader();
    /* Releases the loaded light animation and file buffer (Unload). */
    ~EventLightLoader();

    void Unload();
    bool Load(TOneFile *archive, int index);
    bool IsLoading() const;
    void SetFrame(float frame);
    void Update();
    static void OnLoaded(void *data, void *user);

    /* 0x00 */ const UnkCameraMotion_80012510 *m_motion;
    /* 0x04 */ void *m_data;
    /* 0x08 */ UnkLightAnim_80048A44 *m_lightAnim;
    /* 0x0C */ float m_frame;
    /* 0x10 */ bool m_finished;
    /* 0x11 */ bool m_loading;
    /* 0x12 */ char m_fileName[0x40];
};
CHECK_OFFSETOF(EventLightLoader, m_fileName, 0x12);
CHECK_SIZEOF(EventLightLoader, 0x54);

/* ".SNN" (name inferred; defined in Game/EventLightLoader.cpp and also used by
 * TPjsEventActionScene). */
extern const char kSnnExtension[];

#endif
