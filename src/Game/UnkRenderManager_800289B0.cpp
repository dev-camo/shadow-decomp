/* The render manager's lights and lighting entries (USA (GUPE8P) 0x80047780..0x8004883C; original
 * file name unknown, named after the manager's placeholder class). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). The out-of-line copy of
 * ApplySelectedEntry (0x800477BC) follows RestoreDefaultEntry, the first function that calls it. */
#include "Game/UnkRenderManager_800289B0.h"
#include "Game/CreateEmptyWorld.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/fn_80043C58.h"
#include "rw/rpworld.h"
#include <cstdio>
#include <cstring>

/* A light of the manager (placeholder name, after its constructor; it has no RTTI; member and
 * function names inferred): a RenderWare light, which has a frame of its own unless it is the
 * ambient light, and the values last set on it. */
class UnkLight_80047D10 {
  public:
    /* Creates the light of the scene's light index: the ambient light for 0, the directional
     * light for 1, none for the others. */
    UnkLight_80047D10(s8 index);
    /* Creates a light from params; index is the manager's slot. */
    UnkLight_80047D10(s8 index, UnkLightParams_80047848 *params);
    ~UnkLight_80047D10();

    /* Replace the RenderWare light with a new one of type and return it, or return NULL when the
     * light or its frame cannot be created. Create(type) also returns NULL, keeping the light it
     * has, when type is out of range; Create(params) does not check params->type. */
    RpLight *Create(s8 type);
    RpLight *Create(UnkLightParams_80047848 *params);
    /* Sets the light's colour; false without a light. */
    bool SetColor(RwRGBAReal *color);

    /* The functions below are expanded where they are called. */
    /* Removes the light from its world, destroys its frame and the light, and sets m_type to -1.
     * m_light keeps pointing to the destroyed light. */
    void Destroy();
    /* The setters return false, changing nothing, without a light or for a type that does not
     * use the value. A point light is placed at m_position; the other lights are turned by
     * m_angleX about the x axis, then by m_angleY about the y axis, and moved to m_position,
     * except the directional light, which is only turned. */
    bool SetPosition(RwV3d *position);
    bool SetAngles(f32 angleX, f32 angleY);
    bool SetRadius(f32 radius);
    bool SetConeAngle(f32 angle);
    /* Remove the light from the world it is in, if any; AddToWorld then adds it to world and
     * records world in m_world. Both do nothing without a light. */
    void RemoveFromWorld();
    void AddToWorld(RpWorld *world);

    /* UnkLightType_80047D10; -1 before a light is created and after Destroy. */
    /* 0x00 */ s8 m_type;
    /* 0x01 */ s8 m_index;
    /* Set to 3 by both constructors; not read by any recovered function. */
    /* 0x04 */ s32 field_0x4;
    /* 0x08 */ RpLight *m_light;
    /* Set by UnkRenderManager_800289B0::AddLightToWorld; not read by any recovered function. */
    /* 0x0C */ RpWorld *m_world;
    /* 0x10 */ u8 field_0x10[4];
    /* 0x14 */ RwRGBAReal m_color;
    /* 0x24 */ f32 m_angleX;
    /* 0x28 */ f32 m_angleY;
    /* 0x2C */ RwV3d m_position;
    /* 0x38 */ f32 m_radius;
    /* 0x3C */ f32 m_coneAngle;
};
CHECK_SIZEOF(UnkLight_80047D10, 0x40);

static RwV3d s_xAxis = {1.0f, 0.0f, 0.0f};
static RwV3d s_yAxis = {0.0f, 1.0f, 0.0f};

/* The entries that ResetEntries copies: dim grey ambient light with a white directional light,
 * and for entry 16 white ambient light alone. */
static UnkLightEntry_80047F34 s_defaultEntry = {
    {0.4f, 0.4f, 0.4f, 0.2f}, {1.0f, 1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {0, 0}};
static UnkLightEntry_80047F34 s_lastEntry = {
    {1.0f, 1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0, 0}};

/* The RenderWare light type of each UnkLightType_80047D10, sign-extended when it is passed on:
 * RpLightCreate keeps only the low byte. */
static s8 s_rwLightTypes[UNK_LIGHT_TYPE_COUNT] = {
    rpLIGHTAMBIENT, rpLIGHTDIRECTIONAL, static_cast<s8>(rpLIGHTPOINT), static_cast<s8>(rpLIGHTSPOT),
    static_cast<s8>(rpLIGHTSPOTSOFT)};

inline void UnkLight_80047D10::Destroy() {
    if (m_light != NULL) {
        RpWorld *world = RpLightGetWorld(m_light);
        RwFrame *frame = RpLightGetFrame(m_light);
        if (world != NULL) {
            RpWorldRemoveLight(world, m_light);
        }
        if (frame != NULL) {
            _rwObjectHasFrameSetFrame(m_light, NULL);
            RwFrameDestroy(frame);
        }
        RpLightDestroy(m_light);
    }
    m_type = -1;
}

inline bool UnkLight_80047D10::SetPosition(RwV3d *position) {
    if (m_light == NULL) {
        return false;
    }
    if (m_type == UNK_LIGHT_AMBIENT || m_type == UNK_LIGHT_DIRECTIONAL) {
        return false;
    }
    /* Copied member by member: a struct assignment calls RwV3d's implicit operator=, and at
     * this file's inline depth such a call would keep SetPosition from being expanded in its
     * callers, where the original has it. */
    RwV3d *pos = &m_position;
    pos->x = position->x;
    pos->y = position->y;
    pos->z = position->z;
    RwFrame *frame = RpLightGetFrame(m_light);
    if (m_type == UNK_LIGHT_POINT) {
        RwFrameTranslate(frame, pos, rwCOMBINEREPLACE);
    } else {
        RwFrameRotate(frame, &s_xAxis, m_angleX, rwCOMBINEREPLACE);
        RwFrameRotate(frame, &s_yAxis, m_angleY, rwCOMBINEPOSTCONCAT);
        RwFrameTranslate(frame, pos, rwCOMBINEPOSTCONCAT);
    }
    return true;
}

inline bool UnkLight_80047D10::SetAngles(f32 angleX, f32 angleY) {
    if (m_light == NULL) {
        return false;
    }
    if (m_type == UNK_LIGHT_AMBIENT || m_type == UNK_LIGHT_POINT) {
        return false;
    }
    m_angleX = angleX;
    m_angleY = angleY;
    RwFrame *frame = RpLightGetFrame(m_light);
    RwFrameRotate(frame, &s_xAxis, angleX, rwCOMBINEREPLACE);
    RwFrameRotate(frame, &s_yAxis, angleY, rwCOMBINEPOSTCONCAT);
    if (m_type != UNK_LIGHT_DIRECTIONAL) {
        RwFrameTranslate(frame, &m_position, rwCOMBINEPOSTCONCAT);
    }
    return true;
}

inline bool UnkLight_80047D10::SetRadius(f32 radius) {
    if (m_light == NULL) {
        return false;
    }
    if (m_type == UNK_LIGHT_AMBIENT || m_type == UNK_LIGHT_DIRECTIONAL) {
        return false;
    }
    m_radius = radius;
    RpLightSetRadius(m_light, m_radius);
    return true;
}

inline bool UnkLight_80047D10::SetConeAngle(f32 angle) {
    if (m_light == NULL) {
        return false;
    }
    if (m_type == UNK_LIGHT_SPOT || m_type == UNK_LIGHT_SOFT_SPOT) {
        m_coneAngle = angle;
        RpLightSetConeAngle(m_light, m_coneAngle);
        return true;
    }
    return false;
}

inline void UnkLight_80047D10::RemoveFromWorld() {
    if (m_light != NULL) {
        RpWorld *world = RpLightGetWorld(m_light);
        if (world != NULL) {
            RpWorldRemoveLight(world, m_light);
        }
    }
}

inline void UnkLight_80047D10::AddToWorld(RpWorld *world) {
    if (m_light != NULL) {
        RpWorld *oldWorld = RpLightGetWorld(m_light);
        if (oldWorld != NULL) {
            RpWorldRemoveLight(oldWorld, m_light);
        }
        RpWorldAddLight(world, m_light);
        m_world = world;
    }
}

UnkRenderManager_800289B0::UnkRenderManager_800289B0() {
    m_world = CreateEmptyWorld();
}

UnkRenderManager_800289B0::~UnkRenderManager_800289B0() {
    if (m_world != NULL) {
        RpWorldDestroy(m_world);
    }
}

bool UnkRenderManager_800289B0::LoadStageLights(int stage) {
    char path[32];

    /* Unchecked: the 32 bytes hold the path for a stage number of up to seven characters. */
    sprintf(path, "stg%04d/stg%04d_light.bin", stage, stage);
    if (LoadLightFile(NULL, path)) {
        /* LoadLightFile has filled m_entries itself, so this check (USA (GUPE8P) 0x8004875C, and
         * 0x46AD74 in the PS2 release (SLUS-21261)) always skips the copy.
         *
         * Matching workaround: the local entries stands in for what the original compared, which is
         * not known. If m_entries is compared with itself, the compiler drops the comparison and
         * 16 of 32 words differ. An inline function that copies the table to a destination other
         * than the table itself gives the same object when it is called with the table, but no copy
         * of one is known. Revisit if the original's statement is found. */
        UnkLightEntry_80047F34 *entries = m_entries;
        if (entries != m_entries) {
            memcpy(entries, m_entries, sizeof(UnkLightEntry_80047F34) * FILE_ENTRY_COUNT);
        }
        return true;
    }
    return false;
}

bool UnkRenderManager_800289B0::LoadLightFile(UnkLightEntry_80047F34 *entries, const char *path) {
    u32 size;

    if (entries == NULL) {
        entries = m_entries;
    }
    void *data = UnkFileManager_800371D8::Instance()->Load(path, &size);
    if (data != NULL) {
        if (size >= sizeof(UnkLightEntry_80047F34) * FILE_ENTRY_COUNT) {
            memcpy(entries, data, sizeof(UnkLightEntry_80047F34) * FILE_ENTRY_COUNT);
            fn_80043C58(entries, "xxxxxxxxxxxii", FILE_ENTRY_COUNT);
        } else {
            memcpy(entries, data, size);
            fn_80043C58(entries, "xxxxxxxxxxxii", size / sizeof(UnkLightEntry_80047F34));
        }
        fn_80049B34(data);
        return true;
    }
    return false;
}

bool UnkRenderManager_800289B0::CreateLights() {
    UnkLight_80047D10 *light = new UnkLight_80047D10(UNK_LIGHT_AMBIENT);
    if (light != NULL) {
        m_lights[0] = light;
    } else {
        return false;
    }

    light = new UnkLight_80047D10(UNK_LIGHT_DIRECTIONAL);
    if (light != NULL) {
        m_lights[1] = light;
    } else {
        RemoveLight(0);
        return false;
    }

    m_defaultEntry = 4;
    SelectEntry(m_defaultEntry);
    ApplySelectedEntry();
    ClearSlots();
    SetWorld(NULL);
    return true;
}

void UnkRenderManager_800289B0::ClearSlots() {
    for (u8 i = 0; i < 2; i++) {
        m_slotEntries[i] = 0;
        field_0x459[i] = 0;
    }
}

s8 UnkRenderManager_800289B0::AddLight(UnkLightParams_80047848 *params) {
    for (s8 i = 2; i < LIGHT_COUNT; i++) {
        if (m_lights[i] == NULL) {
            UnkLight_80047D10 *light = new UnkLight_80047D10(i, params);
            if (light != NULL) {
                m_lights[i] = light;
                return i;
            }
            return -1;
        }
    }
    return -1;
}

void UnkRenderManager_800289B0::RemoveLight(s8 index) {
    if (m_lights[index] != NULL) {
        delete m_lights[index];
        m_lights[index] = NULL;
    }
}

void UnkRenderManager_800289B0::RemoveSceneLights() {
    RemoveLight(0);
    RemoveLight(1);
}

void UnkRenderManager_800289B0::RemoveAddedLights() {
    for (s8 i = 2; i < LIGHT_COUNT; i++) {
        RemoveLight(i);
    }
}

void UnkRenderManager_800289B0::SelectEntry(s8 index) {
    if (index < 0 || index >= ENTRY_COUNT) {
        return;
    }
    m_selectedEntry = index;
}

void UnkRenderManager_800289B0::ApplyEntry(s8 index) {
    if (index != m_appliedEntry) {
        UnkLightEntry_80047F34 *entry = &m_entries[index];
        SetLightColor(0, &entry->ambient);
        SetLightColor(1, &entry->directional);
        SetLightAngles(1, entry->angle[0], entry->angle[1]);
        m_appliedEntry = index;
    }
}

void UnkRenderManager_800289B0::SetEntryDirectional(s8 index, RwRGBAReal *color) {
    m_entries[index].directional = *color;
}

void UnkRenderManager_800289B0::SetEntryAngles(s8 index, f32 angleX, f32 angleY) {
    m_entries[index].angle[0] = static_cast<s32>(angleX);
    m_entries[index].angle[1] = static_cast<s32>(angleY);
}

bool UnkRenderManager_800289B0::SetLightColor(s8 index, RwRGBAReal *color) {
    UnkLight_80047D10 *light = m_lights[index];
    if (light != NULL) {
        return light->SetColor(color);
    }
    return false;
}

bool UnkRenderManager_800289B0::SetLightAngles(s8 index, f32 angleX, f32 angleY) {
    UnkLight_80047D10 *light = m_lights[index];
    if (light != NULL) {
        return light->SetAngles(angleX, angleY);
    }
    return false;
}

bool UnkRenderManager_800289B0::SetLightPosition(s8 index, RwV3d *position) {
    UnkLight_80047D10 *light = m_lights[index];
    if (light != NULL) {
        return light->SetPosition(position);
    }
    return false;
}

void UnkRenderManager_800289B0::ResetEntries() {
    for (s8 i = 0; i < ENTRY_COUNT; i++) {
        if (i == ENTRY_COUNT - 1) {
            m_entries[i] = s_lastEntry;
        } else {
            m_entries[i] = s_defaultEntry;
        }
    }
}

void UnkRenderManager_800289B0::AddLightToWorld(s8 index, RpWorld *world) {
    UnkLight_80047D10 *light = m_lights[index];
    if (light != NULL) {
        light->AddToWorld(world);
    }
}

void UnkRenderManager_800289B0::RemoveLightFromWorld(s8 index) {
    UnkLight_80047D10 *light = m_lights[index];
    if (light != NULL) {
        light->RemoveFromWorld();
    }
}

void UnkRenderManager_800289B0::SetWorld(RpWorld *world) {
    for (s8 i = 0; i < LIGHT_COUNT; i++) {
        if (world == NULL) {
            RemoveLightFromWorld(i);
        } else {
            AddLightToWorld(i, world);
            RestoreDefaultEntry();
        }
    }
}

void UnkRenderManager_800289B0::SetSlotEntry(s8 slot, s8 index) {
    if (index < 0 || index >= ENTRY_COUNT) {
        return;
    }
    m_slotEntries[slot] = index;
}

UnkLight_80047D10::UnkLight_80047D10(s8 index) {
    m_index = index;
    m_type = -1;
    m_light = NULL;
    if (m_index == UNK_LIGHT_AMBIENT) {
        Create(UNK_LIGHT_AMBIENT);
    } else if (m_index == UNK_LIGHT_DIRECTIONAL) {
        Create(UNK_LIGHT_DIRECTIONAL);
    }
    field_0x4 = 3;
}

UnkLight_80047D10::UnkLight_80047D10(s8 index, UnkLightParams_80047848 *params) {
    m_index = index;
    m_type = -1;
    m_light = NULL;
    Create(params);
    field_0x4 = 3;
}

UnkLight_80047D10::~UnkLight_80047D10() {
    if (m_light != NULL) {
        Destroy();
    }
}

RpLight *UnkLight_80047D10::Create(s8 type) {
    if (type >= UNK_LIGHT_TYPE_COUNT || type < 0) {
        return NULL;
    }
    if (m_light != NULL) {
        Destroy();
    }
    m_light = RpLightCreate(s_rwLightTypes[type]);
    if (m_light != NULL) {
        if (type != UNK_LIGHT_AMBIENT) {
            RwFrame *frame = RwFrameCreate();
            if (frame == NULL) {
                //! @bug Destroy leaves m_light pointing to the destroyed light, and the caller keeps
                //! the object: the members that test m_light, except SetConeAngle, use it again.
                Destroy();
                return NULL;
            }
            _rwObjectHasFrameSetFrame(m_light, frame);
        }
        m_type = type;
        return m_light;
    }
    return NULL;
}

RpLight *UnkLight_80047D10::Create(UnkLightParams_80047848 *params) {
    if (m_light != NULL) {
        Destroy();
    }
    m_light = RpLightCreate(s_rwLightTypes[params->type]);
    if (m_light != NULL) {
        if (params->type != UNK_LIGHT_AMBIENT) {
            RwFrame *frame = RwFrameCreate();
            if (frame == NULL) {
                //! @bug Destroy leaves m_light pointing to the destroyed light, and the caller keeps
                //! the object: the members that test m_light, except SetConeAngle, use it again.
                Destroy();
                return NULL;
            }
            _rwObjectHasFrameSetFrame(m_light, frame);
        }
        m_type = params->type;
        SetColor(&params->color);
        SetPosition(&params->position);
        SetAngles(params->angleX, params->angleY);
        SetRadius(params->radius);
        SetConeAngle(params->coneAngle);
        return m_light;
    }
    return NULL;
}

bool UnkLight_80047D10::SetColor(RwRGBAReal *color) {
    if (m_light != NULL) {
        RwRGBAReal *lightColor = &m_color;
        *lightColor = *color;
        RpLightSetColor(m_light, lightColor);
    } else {
        return false;
    }
    return true;
}

void UnkRenderManager_800289B0::RestoreDefaultEntry() {
    SelectEntry(m_defaultEntry);
    ApplySelectedEntry();
}
