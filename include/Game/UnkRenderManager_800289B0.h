#ifndef GAME_UNKRENDERMANAGER_800289B0_H
#define GAME_UNKRENDERMANAGER_800289B0_H

#include "Game/Singleton.h"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpWorld;
class UnkLight_80047D10;

/* The light types of the manager's lights (names inferred from the RenderWare light type that
 * each one creates, through the table in Game/UnkRenderManager_800289B0.cpp). Lights 0 and 1 are
 * the scene's ambient and directional light; the others are added from parameters. */
enum UnkLightType_80047D10 {
    UNK_LIGHT_AMBIENT = 0,
    UNK_LIGHT_DIRECTIONAL = 1,
    UNK_LIGHT_POINT = 2,
    UNK_LIGHT_SPOT = 3,
    UNK_LIGHT_SOFT_SPOT = 4,
    UNK_LIGHT_TYPE_COUNT = 5
};

/* The description of a light that UnkRenderManager_800289B0::AddLight creates (placeholder name;
 * member names inferred from the light members they set). The angles are in degrees, for
 * RwFrameRotate. */
struct UnkLightParams_80047848 {
    /* 0x00 */ s8 type; /* UnkLightType_80047D10 */
    /* 0x04 */ RwRGBAReal color;
    /* 0x14 */ f32 angleX;
    /* 0x18 */ f32 angleY;
    /* 0x1C */ RwV3d position;
    /* 0x28 */ f32 radius;
    /* 0x2C */ f32 coneAngle; /* in radians, for RpLightSetConeAngle */
};
CHECK_SIZEOF(UnkLightParams_80047848, 0x30);

/* One of the manager's lighting entries (placeholder name; member names inferred): the colours of
 * the ambient and the directional light and the directional light's angles in whole degrees. A
 * stage's light file holds up to 16 of them; fn_80043C58 swaps their bytes with the format
 * "xxxxxxxxxxxii" (eleven floats and two integers). The angles are one two-element member: a copy
 * of an entry (ResetEntries) moves their two words together, as it does the colours' words. */
struct UnkLightEntry_80047F34 {
    /* 0x00 */ RwRGBAReal ambient;
    /* 0x10 */ RwRGBAReal directional;
    /* Not read by any recovered function; both default entries hold (0, 0, 1). */
    /* 0x20 */ f32 field_0x20[3];
    /* 0x2C */ s32 angle[2]; /* about the x axis, then about the y axis */
};
CHECK_SIZEOF(UnkLightEntry_80047F34, 0x34);

/* The object that UnkRenderManagerSingleton_800289B0::Instance() returns (placeholder name; it has
 * no RTTI): the scene's lights, the lighting entries and the world that the scene's cameras are
 * added to. Its functions are in Game/UnkRenderManager_800289B0.cpp; their names and the member
 * names are inferred from their bodies.
 *
 * The drawing code selects an entry with SelectEntry and applies it with ApplySelectedEntry, then
 * goes back to the default entry with RestoreDefaultEntry. Besides the RING gadget and
 * ScatteringRing::OnDraw, eight functions (fn_800382DC, fn_800383B4, fn_800384F4, fn_800386C4,
 * fn_80038AB8, fn_801641EC, fn_80238A98 and fn_80357BF4) follow SelectEntry with the same three
 * instructions (call Instance(), load m_selectedEntry, call ApplyEntry), which suggests the inline
 * below. Game/UnkRenderManager_800289B0.cpp calls its out-of-line copy (USA (GUPE8P) 0x800477BC):
 * there ApplyEntry is defined in the same file, which keeps the compiler from expanding it. */
class UnkRenderManager_800289B0 : public Sonicteam::System::Singleton<UnkRenderManager_800289B0> {
  public:
    /* The number of lights, of lighting entries and of entries that a light file can replace. */
    enum { LIGHT_COUNT = 8, ENTRY_COUNT = 17, FILE_ENTRY_COUNT = 16 };

    /* Stores in m_world the empty world that RpWorldCreate creates for a box 10^7 units across in
     * each direction from the origin (USA (GUPE8P) 0x800487E4). */
    UnkRenderManager_800289B0();
    /* Destroys that world (RpWorldDestroy) when there is one (USA (GUPE8P) 0x80048790). */
    ~UnkRenderManager_800289B0();

    /* Loads the light file of stage ("stg%04d/stg%04d_light.bin") into the first 16 entries and
     * returns whether it was read. */
    bool LoadStageLights(int stage);
    /* Reads the light file at path into entries, or into m_entries when entries is null: at most
     * 16 entries, fewer when the file is shorter. Returns false when the file cannot be read. */
    bool LoadLightFile(UnkLightEntry_80047F34 *entries, const char *path);
    /* Creates the ambient and the directional light, selects entry 4 as the default and applies
     * it, clears the slot entries and removes the lights from any world. Returns false, keeping no
     * light, when either light cannot be allocated. */
    bool CreateLights();
    /* Clears both slot entries and both of the second set of slot bytes. */
    void ClearSlots();
    /* Creates a light from params in the first free slot from 2 on and returns its index, or -1
     * when no slot is free or the allocation fails. */
    s8 AddLight(UnkLightParams_80047848 *params);
    /* Deletes light index, if any (index is not checked). */
    void RemoveLight(s8 index);
    /* Deletes the ambient and the directional light. */
    void RemoveSceneLights();
    /* Deletes lights 2 to 7. */
    void RemoveAddedLights();
    /* Selects entry index when it lies in 0..16. */
    void SelectEntry(s8 index);
    /* Unless entry index is the one applied last, sets the colours of lights 0 and 1 and the
     * angles of light 1 from it (index is not checked). */
    void ApplyEntry(s8 index);
    /* Sets the directional colour of entry index (index is not checked). */
    void SetEntryDirectional(s8 index, RwRGBAReal *color);
    /* Sets the angles of entry index, truncated to whole degrees (index is not checked). */
    void SetEntryAngles(s8 index, f32 angleX, f32 angleY);
    /* The functions below pass a call to light index (index is not checked) and return false when
     * there is no such light or the light rejects the call. */
    bool SetLightColor(s8 index, RwRGBAReal *color);
    bool SetLightAngles(s8 index, f32 angleX, f32 angleY);
    bool SetLightPosition(s8 index, RwV3d *position);
    /* Resets every entry to the default entry, entry 16 to plain white ambient light. */
    void ResetEntries();
    /* Moves light index's RenderWare light into world (index is not checked). */
    void AddLightToWorld(s8 index, RpWorld *world);
    /* Removes light index's RenderWare light from its world (index is not checked). */
    void RemoveLightFromWorld(s8 index);
    /* With a world, moves every light into it and applies the default entry; without one,
     * removes every light from its world. */
    void SetWorld(RpWorld *world);
    /* Stores index as the entry of slot when it lies in 0..16 (slot is not checked). Called with
     * slot 0 by LightColli. */
    void SetSlotEntry(s8 slot, s8 index);
    /* Selects the default entry and applies it. */
    void RestoreDefaultEntry();

    void ApplySelectedEntry() {
        ApplyEntry(m_selectedEntry);
    }

    /* Accessors for a light, an entry and a light's description. index is not checked.
     * Matching workaround: three inferred inline members (names inferred); no release has a copy.
     * UnkLightAnim_80048A44's constructor reads the index before it calls Instance() (USA (GUPE8P)
     * 0x80048C1C, 0x80048C44 and 0x80048CC0), as the compiler does for the argument of an inline
     * function but not in the plain form, an index of the array itself. Revisit when a release with
     * copies turns up. */
    UnkLight_80047D10 *GetLight(int index) {
        return m_lights[index];
    }
    UnkLightEntry_80047F34 *GetEntry(s8 index) {
        return &m_entries[index];
    }
    UnkLightParams_80047848 *GetLightParams(s8 index) {
        return &field_0x394[index];
    }

    /* 0x000 */ UnkLight_80047D10 *m_lights[LIGHT_COUNT];
    /* 0x020 */ UnkLightEntry_80047F34 m_entries[ENTRY_COUNT];
    /* Not written by any recovered function. UnkLightAnim_80048A44's constructor (USA (GUPE8P)
     * 0x80048A44) reads element n as the description of light n: when the element's type is the
     * light type of the animation's kind, it copies the element's colour and its angles or
     * position. A light index is at most 7, and the constructor does not check n: an n above 3
     * reads past this member. The element type is inferred from the 0x30-byte stride, the signed
     * type byte at offset 0 and those copies. */
    /* 0x394 */ UnkLightParams_80047848 field_0x394[4];
    /* 0x454 */ s8 m_appliedEntry;
    /* 0x455 */ s8 m_defaultEntry;
    /* 0x456 */ s8 m_selectedEntry;
    /* 0x457 */ s8 m_slotEntries[2];
    /* Cleared with m_slotEntries; not otherwise accessed by any recovered function. */
    /* 0x459 */ s8 field_0x459[2];
    /* When it is not null, CameraRender::Update adds UnkSingleton_8000DCC0's camera to this world
     * and CameraRenderClose::Update removes it. */
    /* 0x45C */ RpWorld *m_world;
};
CHECK_OFFSETOF(UnkRenderManager_800289B0, m_entries, 0x20);
CHECK_OFFSETOF(UnkRenderManager_800289B0, field_0x394, 0x394);
CHECK_OFFSETOF(UnkRenderManager_800289B0, m_appliedEntry, 0x454);
CHECK_OFFSETOF(UnkRenderManager_800289B0, m_selectedEntry, 0x456);
CHECK_OFFSETOF(UnkRenderManager_800289B0, m_slotEntries, 0x457);
CHECK_OFFSETOF(UnkRenderManager_800289B0, m_world, 0x45C);
/* The singleton's static object fills 0x460 bytes of .bss (USA (GUPE8P) 0x80570D18 to the end of
 * the section's part for that file, 0x80571178). */
CHECK_SIZEOF(UnkRenderManager_800289B0, 0x460);

/* The accessor and its creating function are expanded into one out-of-line copy (USA (GUPE8P)
 * 0x800289B0), as for the other classes with out-of-line constructors in Game/Singleton.h; that
 * the manager uses these templates is inferred from that code. It derives from Singleton because
 * a file that does not call the accessor has the first copy of the instance pointer (0x805EE090,
 * see Game/EffectSystemUSA.cpp). */
typedef Sonicteam::System::Singleton<UnkRenderManager_800289B0,
                                     Sonicteam::System::CreateStatic<UnkRenderManager_800289B0> >
    UnkRenderManagerSingleton_800289B0;

#endif
