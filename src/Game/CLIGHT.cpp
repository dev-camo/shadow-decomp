/* The scene's lights and the table of their settings (USA (GUPE8P) 0x80047780..0x8004883C; original
 * file name unknown, named after its class). Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). The out-of-line copy of SetLightCurrent
 * (0x800477BC) follows SetLightDefault, the first function that calls it. */
#include "Game/CLIGHT.h"
#include "Game/CreateEmptyWorld.h"
#include "Game/AllocateMemory.h"
#include "Game/FileManager.h"
#include "Game/ByteOrder.h"
#include "rw/rpworld.h"
#include <cstdio>
#include <cstring>

/* One of the scene's lights: a RenderWare light, which has a frame of its own unless it is the
 * ambient light, and the values last set on it. The class has no RTTI; its name and those of its
 * functions, and the names of the five objects below it, are known from the binary of Sonic Heroes
 * that Game/CLIGHT.h names; the member names are inferred. */
class RP_Light {
  public:
    /* Creates the light of the scene's light index: the ambient light for 0, the directional
     * light for 1, none for the others. */
    RP_Light(s8 index);
    /* Creates a light from info; index is its place among the scene's lights. */
    RP_Light(s8 index, RP_LightInfo *info);
    ~RP_Light();

    /* Replace the RenderWare light with a new one of type and return it, or return NULL when the
     * light or its frame cannot be created. CreateLight also returns NULL, keeping the light it
     * has, when type is out of range; CreateLightFromTable does not check info->type. */
    RpLight *CreateLight(s8 type);
    RpLight *CreateLightFromTable(RP_LightInfo *info);
    /* Sets the light's colour; false without a light. */
    bool SetColor(RwRGBAReal *color);

    /* The functions below are expanded where they are called. */
    /* Removes the light from its world, destroys its frame and the light, and sets m_type to -1.
     * m_light keeps pointing to the destroyed light. */
    void DestroyLight();
    /* The setters return false, changing nothing, without a light or for a type that does not
     * use the value. A point light is placed at m_position; the other lights are turned by
     * m_angleX about the x axis, then by m_angleY about the y axis, and moved to m_position,
     * except the directional light, which is only turned. */
    bool SetPosition(RwV3d *position);
    bool SetAngle(f32 angleX, f32 angleY);
    bool SetRadius(f32 radius);
    bool SetConeAngle(f32 angle);
    /* Remove the light from the world it is in, if any; Enable then adds it to world and
     * records world in m_world. Both do nothing without a light. */
    void Disable();
    void Enable(RpWorld *world);
    /* Sets the flags (RpLightFlag) of the RenderWare light; false without a light. */
    bool SetFlag(RwUInt32 flag);

    /* UnkLightType_80047D10; -1 before a light is created and after DestroyLight. */
    /* 0x00 */ s8 m_type;
    /* 0x01 */ s8 m_index;
    /* The flags (RpLightFlag) that SetFlag gave the RenderWare light last. Both constructors set
     * the two flags here, without passing them on. */
    /* 0x04 */ RwUInt32 m_flag;
    /* 0x08 */ RpLight *m_light;
    /* The world that Enable put the light into last, for CLIGHT::RestoreAll. */
    /* 0x0C */ RpWorld *m_world;
    /* 0x10 */ u8 field_0x10[4];
    /* 0x14 */ RwRGBAReal m_color;
    /* 0x24 */ f32 m_angleX;
    /* 0x28 */ f32 m_angleY;
    /* 0x2C */ RwV3d m_position;
    /* 0x38 */ f32 m_radius;
    /* 0x3C */ f32 m_coneAngle;
};
CHECK_SIZEOF(RP_Light, 0x40);

static RwV3d Xaxis = {1.0f, 0.0f, 0.0f};
static RwV3d Yaxis = {0.0f, 1.0f, 0.0f};

/* The entries that InitRegTable copies: dim grey ambient light with a white directional light,
 * and for entry 16 white ambient light alone. */
static REGLIGHT_STRUCT NormalLight = {
    {0.4f, 0.4f, 0.4f, 0.2f}, {1.0f, 1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {0, 0}};
static REGLIGHT_STRUCT IgnoreLight = {
    {1.0f, 1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0, 0}};

/* The RenderWare light type of each UnkLightType_80047D10, sign-extended when it is passed on:
 * RpLightCreate keeps only the low byte. */
static s8 RPLightType[UNK_LIGHT_TYPE_COUNT] = {
    rpLIGHTAMBIENT, rpLIGHTDIRECTIONAL, static_cast<s8>(rpLIGHTPOINT), static_cast<s8>(rpLIGHTSPOT),
    static_cast<s8>(rpLIGHTSPOTSOFT)};

inline void RP_Light::DestroyLight() {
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

inline bool RP_Light::SetPosition(RwV3d *position) {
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
        RwFrameRotate(frame, &Xaxis, m_angleX, rwCOMBINEREPLACE);
        RwFrameRotate(frame, &Yaxis, m_angleY, rwCOMBINEPOSTCONCAT);
        RwFrameTranslate(frame, pos, rwCOMBINEPOSTCONCAT);
    }
    return true;
}

inline bool RP_Light::SetAngle(f32 angleX, f32 angleY) {
    if (m_light == NULL) {
        return false;
    }
    if (m_type == UNK_LIGHT_AMBIENT || m_type == UNK_LIGHT_POINT) {
        return false;
    }
    m_angleX = angleX;
    m_angleY = angleY;
    RwFrame *frame = RpLightGetFrame(m_light);
    RwFrameRotate(frame, &Xaxis, angleX, rwCOMBINEREPLACE);
    RwFrameRotate(frame, &Yaxis, angleY, rwCOMBINEPOSTCONCAT);
    if (m_type != UNK_LIGHT_DIRECTIONAL) {
        RwFrameTranslate(frame, &m_position, rwCOMBINEPOSTCONCAT);
    }
    return true;
}

inline bool RP_Light::SetRadius(f32 radius) {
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

inline bool RP_Light::SetConeAngle(f32 angle) {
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

inline void RP_Light::Disable() {
    if (m_light != NULL) {
        RpWorld *world = RpLightGetWorld(m_light);
        if (world != NULL) {
            RpWorldRemoveLight(world, m_light);
        }
    }
}

inline void RP_Light::Enable(RpWorld *world) {
    if (m_light != NULL) {
        RpWorld *oldWorld = RpLightGetWorld(m_light);
        if (oldWorld != NULL) {
            RpWorldRemoveLight(oldWorld, m_light);
        }
        RpWorldAddLight(world, m_light);
        m_world = world;
    }
}

inline bool RP_Light::SetFlag(RwUInt32 flag) {
    if (m_light == NULL) {
        return false;
    }
    m_flag = flag;
    m_light->object.object.flags = m_flag;
    return true;
}

CLIGHT::CLIGHT() {
    m_world = CreateEmptyWorld();
}

CLIGHT::~CLIGHT() {
    if (m_world != NULL) {
        RpWorldDestroy(m_world);
    }
}

bool CLIGHT::LoadStageLights(int stageNumber) {
    char path[32];

    /* Unchecked: the 32 bytes hold the path for a stage number of up to seven characters. */
    sprintf(path, "stg%04d/stg%04d_light.bin", stageNumber, stageNumber);
    if (LoadLightData(NULL, path)) {
        /* LoadLightData has filled m_regTable itself, so this copies nothing. */
        AssignData(NULL);
        return true;
    }
    return false;
}

bool CLIGHT::LoadLightData(REGLIGHT_STRUCT *entries, char *path) {
    u32 size;

    if (entries == NULL) {
        entries = m_regTable;
    }
    void *data = FileManager::Instance()->Load(path, &size);
    if (data != NULL) {
        if (size >= sizeof(REGLIGHT_STRUCT) * FILE_ENTRY_COUNT) {
            memcpy(entries, data, sizeof(REGLIGHT_STRUCT) * FILE_ENTRY_COUNT);
            SwapRecords(entries, "xxxxxxxxxxxii", FILE_ENTRY_COUNT);
        } else {
            memcpy(entries, data, size);
            SwapRecords(entries, "xxxxxxxxxxxii", size / sizeof(REGLIGHT_STRUCT));
        }
        FreeMemory(data);
        return true;
    }
    return false;
}

inline void CLIGHT::AssignData(REGLIGHT_STRUCT *data) {
    if (data == NULL) {
        data = m_regTable;
    }
    if (data != m_regTable) {
        memcpy(m_regTable, data, sizeof(REGLIGHT_STRUCT) * FILE_ENTRY_COUNT);
    }
}

bool CLIGHT::CreateRegularLight() {
    RP_Light *light = new RP_Light(UNK_LIGHT_AMBIENT);
    if (light != NULL) {
        m_lights[0] = light;
    } else {
        return false;
    }

    light = new RP_Light(UNK_LIGHT_DIRECTIONAL);
    if (light != NULL) {
        m_lights[1] = light;
    } else {
        DestroyLight(0);
        return false;
    }

    m_defaultNum = 4;
    SetCurrentNum(m_defaultNum);
    SetLightCurrent();
    ClearNumPlayer();
    ChangeWorld(NULL);
    return true;
}

void CLIGHT::ClearNumPlayer() {
    for (u8 i = 0; i < 2; i++) {
        m_currentNumPlayer[i] = 0;
        m_defaultNumPlayer[i] = 0;
    }
}

s8 CLIGHT::CreateSpecialLight(RP_LightInfo *info) {
    for (s8 i = 2; i < LIGHT_COUNT; i++) {
        if (m_lights[i] == NULL) {
            RP_Light *light = new RP_Light(i, info);
            if (light != NULL) {
                m_lights[i] = light;
                return i;
            }
            return -1;
        }
    }
    return -1;
}

void CLIGHT::DestroyLight(s8 index) {
    if (m_lights[index] != NULL) {
        delete m_lights[index];
        m_lights[index] = NULL;
    }
}

void CLIGHT::DestroyRegularLight() {
    DestroyLight(0);
    DestroyLight(1);
}

void CLIGHT::DestroyAllSPLight() {
    for (s8 i = 2; i < LIGHT_COUNT; i++) {
        DestroyLight(i);
    }
}

void CLIGHT::SetCurrentNum(s8 index) {
    if (index < 0 || index >= ENTRY_COUNT) {
        return;
    }
    m_currentNum = index;
}

void CLIGHT::SetLightRegular(s8 index) {
    if (index != m_appliedNum) {
        REGLIGHT_STRUCT *entry = &m_regTable[index];
        SetColor(0, &entry->ambient);
        SetColor(1, &entry->directional);
        SetAngle(1, entry->angle[0], entry->angle[1]);
        m_appliedNum = index;
    }
}

void CLIGHT::SetRegTableColor(s8 index, RwRGBAReal *color) {
    m_regTable[index].directional = *color;
}

void CLIGHT::SetRegTableAngle(s8 index, f32 angleX, f32 angleY) {
    m_regTable[index].angle[0] = static_cast<s32>(angleX);
    m_regTable[index].angle[1] = static_cast<s32>(angleY);
}

bool CLIGHT::SetColor(s8 index, RwRGBAReal *color) {
    RP_Light *light = m_lights[index];
    if (light != NULL) {
        return light->SetColor(color);
    }
    return false;
}

bool CLIGHT::SetAngle(s8 index, f32 angleX, f32 angleY) {
    RP_Light *light = m_lights[index];
    if (light != NULL) {
        return light->SetAngle(angleX, angleY);
    }
    return false;
}

bool CLIGHT::SetPosition(s8 index, RwV3d *position) {
    RP_Light *light = m_lights[index];
    if (light != NULL) {
        return light->SetPosition(position);
    }
    return false;
}

void CLIGHT::InitRegTable() {
    for (s8 i = 0; i < ENTRY_COUNT; i++) {
        if (i == ENTRY_COUNT - 1) {
            m_regTable[i] = IgnoreLight;
        } else {
            m_regTable[i] = NormalLight;
        }
    }
}

void CLIGHT::Enable(s8 index, RpWorld *world) {
    RP_Light *light = m_lights[index];
    if (light != NULL) {
        light->Enable(world);
    }
}

void CLIGHT::RestoreAll() {
    for (s8 i = 0; i < LIGHT_COUNT; i++) {
        RP_Light *light = m_lights[i];
        if (light != NULL) {
            light->Enable(light->m_world);
        }
    }
}

void CLIGHT::Disable(s8 index) {
    RP_Light *light = m_lights[index];
    if (light != NULL) {
        light->Disable();
    }
}

void CLIGHT::ChangeWorld(RpWorld *world) {
    for (s8 i = 0; i < LIGHT_COUNT; i++) {
        if (world == NULL) {
            Disable(i);
        } else {
            Enable(i, world);
            SetLightDefault();
        }
    }
}

void CLIGHT::SetCurrentNumPlayer(s8 player, s8 index) {
    if (index < 0 || index >= ENTRY_COUNT) {
        return;
    }
    m_currentNumPlayer[player] = index;
}

RP_Light::RP_Light(s8 index) {
    m_index = index;
    m_type = -1;
    m_light = NULL;
    if (m_index == UNK_LIGHT_AMBIENT) {
        CreateLight(UNK_LIGHT_AMBIENT);
    } else if (m_index == UNK_LIGHT_DIRECTIONAL) {
        CreateLight(UNK_LIGHT_DIRECTIONAL);
    }
    m_flag = rpLIGHTLIGHTATOMICS | rpLIGHTLIGHTWORLD;
}

RP_Light::RP_Light(s8 index, RP_LightInfo *info) {
    m_index = index;
    m_type = -1;
    m_light = NULL;
    CreateLightFromTable(info);
    m_flag = rpLIGHTLIGHTATOMICS | rpLIGHTLIGHTWORLD;
}

RP_Light::~RP_Light() {
    if (m_light != NULL) {
        DestroyLight();
    }
}

RpLight *RP_Light::CreateLight(s8 type) {
    if (type >= UNK_LIGHT_TYPE_COUNT || type < 0) {
        return NULL;
    }
    if (m_light != NULL) {
        DestroyLight();
    }
    m_light = RpLightCreate(RPLightType[type]);
    if (m_light != NULL) {
        if (type != UNK_LIGHT_AMBIENT) {
            RwFrame *frame = RwFrameCreate();
            if (frame == NULL) {
                //! @bug DestroyLight leaves m_light pointing to the destroyed light, and the caller
                //! keeps the object: the members that test m_light, except SetConeAngle, use it
                //! again.
                DestroyLight();
                return NULL;
            }
            _rwObjectHasFrameSetFrame(m_light, frame);
        }
        m_type = type;
        return m_light;
    }
    return NULL;
}

RpLight *RP_Light::CreateLightFromTable(RP_LightInfo *info) {
    if (m_light != NULL) {
        DestroyLight();
    }
    m_light = RpLightCreate(RPLightType[info->type]);
    if (m_light != NULL) {
        if (info->type != UNK_LIGHT_AMBIENT) {
            RwFrame *frame = RwFrameCreate();
            if (frame == NULL) {
                //! @bug DestroyLight leaves m_light pointing to the destroyed light, and the caller
                //! keeps the object: the members that test m_light, except SetConeAngle, use it
                //! again.
                DestroyLight();
                return NULL;
            }
            _rwObjectHasFrameSetFrame(m_light, frame);
        }
        m_type = info->type;
        SetColor(&info->color);
        SetPosition(&info->position);
        SetAngle(info->angleX, info->angleY);
        SetRadius(info->radius);
        SetConeAngle(info->coneAngle);
        return m_light;
    }
    return NULL;
}

bool RP_Light::SetColor(RwRGBAReal *color) {
    if (m_light != NULL) {
        RwRGBAReal *lightColor = &m_color;
        *lightColor = *color;
        RpLightSetColor(m_light, lightColor);
    } else {
        return false;
    }
    return true;
}

void CLIGHT::SetFlag(s8 index, RwUInt32 flag) {
    RP_Light *light = m_lights[index];
    if (light != NULL) {
        light->SetFlag(flag);
    }
}

void CLIGHT::EndIgnoreLight(RpWorld *world) {
    SetLightDefault();
    SetFlag(0, rpLIGHTLIGHTATOMICS | rpLIGHTLIGHTWORLD);
    RestoreAll();
}
