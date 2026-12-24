/* RenderWare GameCube lights: loading the world's directional and ambient lights and an object's
 * local lights into the GX hardware lights, and the light plugin that holds a light's GX distance
 * attenuation. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include "layout_check.h"

/* the GX hardware lights */
#define rwGAMECUBEMAXLIGHTS 8

/* The light plugin data: GX attenuation coefficients that replace the default attenuation when
 * enabled; nothing in the game enables them (inferred) */
typedef struct _rwDlLightExt {
    /* 0x00 */ RwUInt32 flags; /* nonzero: use these coefficients */
    /* 0x04 */ RwReal a0;      /* angle attenuation */
    /* 0x08 */ RwReal a1;
    /* 0x0C */ RwReal a2;
    /* 0x10 */ RwReal k0; /* distance attenuation */
    /* 0x14 */ RwReal k1;
    /* 0x18 */ RwReal k2;
} _rwDlLightExt;
CHECK_SIZEOF(_rwDlLightExt, 0x1C);

#define LIGHTATTENUATION(light) RWPLUGINOFFSET(_rwDlLightExt, light, _RwDlLightExtOffset)

/* The light of a link in the world's directional light list */
#define LIGHTFROMWORLDLINK(link) ((RpLight *)((RwUInt8 *)(link) - offsetof(RpLight, inWorld)))

static GXLightObj _RwGCLightObjs[rwGAMECUBEMAXLIGHTS];

RwInt32 _RwDlLightExtOffset; /* the light plugin's offset */

/* Loads a directional light into a hardware light */
static void _rpGCHWLightingApplyDirectionalLight(const RpLight *light, RwInt32 lightNum) {
    RwV3d at;
    GXColor color;
    const RwRGBAReal *lightColor;
    const _rwDlLightExt *lightExt;

    RwV3dTransformVector(&at, &RwFrameGetLTM(light->object.object.parent)->at, &_RwDlInvCamLTM);

    lightExt = LIGHTATTENUATION(light);
    if (!lightExt->flags) {
        GXInitLightAttn(&_RwGCLightObjs[lightNum], 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
    } else {
        GXInitLightAttn(&_RwGCLightObjs[lightNum], lightExt->a0, lightExt->a1, lightExt->a2,
                        lightExt->k0, lightExt->k1, lightExt->k2);
    }

    /* a directional light is a point light far away against its direction: 2^20 units away, with
     * the x and z components of the light's direction negated and y kept, as for the positions and
     * directions of the other lights (the axis convention is not established) */
    GXInitLightPos(&_RwGCLightObjs[lightNum], -1048576.0f * -at.x, -1048576.0f * at.y,
                   -1048576.0f * -at.z);

    lightColor = &light->color;
    color.r = 255.0f * lightColor->red;
    color.g = 255.0f * lightColor->green;
    color.b = 255.0f * lightColor->blue;
    color.a = 0;
    GXInitLightColor(&_RwGCLightObjs[lightNum], color);
    GXLoadLightObjImm(&_RwGCLightObjs[lightNum], 1 << lightNum);
}

/* Loads the world's directional lights with the given flags into the next hardware lights, and
 * adds its ambient lights to the ambient colour. Light directions and positions are transformed by
 * the current camera's view transform. */
void _rwGCLightsGlobalEnable(RpLightFlag lightFlags, RxGameCubePipeData *pipeData) {
    RpWorld *world = RwEngineInstance->curWorld;
    RwLLLink *cur = world->directionalLightList.link.next;
    RwLLLink *end = &world->directionalLightList.link;

    while (cur != end) {
        const RwRGBAReal *color;
        RpLight *light = LIGHTFROMWORLDLINK(cur);

        if (light != NULL && (light->object.object.flags & (RwUInt8)lightFlags)) {
            if (RpLightGetType(light) == rpLIGHTDIRECTIONAL) {
                _rpGCHWLightingApplyDirectionalLight(light, pipeData->numLights);
                pipeData->lightMask |= 1 << pipeData->numLights;
                pipeData->numLights++;
            } else {
                color = &light->color;
                pipeData->ambientLightColor.red += color->red;
                pipeData->ambientLightColor.green += color->green;
                pipeData->ambientLightColor.blue += color->blue;
                pipeData->ambientLight = TRUE;
            }
        }
        cur = cur->next;
    }
}

/* Loads a point or spot light into the next hardware light, while one is free */
void _rwGCLightsLocalEnable(const RpLight *light, RxGameCubePipeData *pipeData) {
    if (pipeData->numLights < rwGAMECUBEMAXLIGHTS) {
        RwV3d at;
        RwV3d pos;
        GXColor color;
        RwMatrix *matrix;
        const RwRGBAReal *lightColor;
        const _rwDlLightExt *lightExt;

        lightColor = &light->color;
        color.r = 255.0f * lightColor->red;
        color.g = 255.0f * lightColor->green;
        color.b = 255.0f * lightColor->blue;
        color.a = 0;
        GXInitLightColor(&_RwGCLightObjs[pipeData->numLights], color);

        matrix = RwFrameGetLTM(light->object.object.parent);
        RwV3dTransformPoint(&pos, &matrix->pos, &_RwDlInvCamLTM);
        GXInitLightPos(&_RwGCLightObjs[pipeData->numLights], -pos.x, pos.y, -pos.z);

        lightExt = LIGHTATTENUATION(light);
        switch (light->object.object.subType) {
        case rpLIGHTDIRECTIONAL:
        case rpLIGHTAMBIENT:
            break;
        case rpLIGHTPOINT:
            if (!lightExt->flags) {
                GXInitLightAttnA(&_RwGCLightObjs[pipeData->numLights], 1.0f, 0.0f, 0.0f);
                GXInitLightDistAttn(&_RwGCLightObjs[pipeData->numLights], 0.5f * light->radius,
                                    0.5f, GX_DA_MEDIUM);
            } else {
                GXInitLightAttn(&_RwGCLightObjs[pipeData->numLights], lightExt->a0, lightExt->a1,
                                lightExt->a2, lightExt->k0, lightExt->k1, lightExt->k2);
            }
            break;
        case rpLIGHTSPOT:
            RwV3dTransformVector(&at, &matrix->at, &_RwDlInvCamLTM);
            GXInitLightDir(&_RwGCLightObjs[pipeData->numLights], -at.x, at.y, -at.z);
            if (!lightExt->flags) {
                /* 57.29578 is degrees per radian: the cone angle is in radians */
                GXInitLightSpot(&_RwGCLightObjs[pipeData->numLights],
                                57.29578f * RpLightGetConeAngle(light), GX_SP_FLAT);
                GXInitLightDistAttn(&_RwGCLightObjs[pipeData->numLights], 0.5f * light->radius,
                                    0.5f, GX_DA_MEDIUM);
            } else {
                GXInitLightAttn(&_RwGCLightObjs[pipeData->numLights], lightExt->a0, lightExt->a1,
                                lightExt->a2, lightExt->k0, lightExt->k1, lightExt->k2);
            }
            break;
        case rpLIGHTSPOTSOFT:
            RwV3dTransformVector(&at, &matrix->at, &_RwDlInvCamLTM);
            GXInitLightDir(&_RwGCLightObjs[pipeData->numLights], -at.x, at.y, -at.z);
            if (!lightExt->flags) {
                GXInitLightSpot(&_RwGCLightObjs[pipeData->numLights],
                                57.29578f * RpLightGetConeAngle(light), GX_SP_COS);
                GXInitLightDistAttn(&_RwGCLightObjs[pipeData->numLights], 0.5f * light->radius,
                                    0.5f, GX_DA_MEDIUM);
            } else {
                GXInitLightAttn(&_RwGCLightObjs[pipeData->numLights], lightExt->a0, lightExt->a1,
                                lightExt->a2, lightExt->k0, lightExt->k1, lightExt->k2);
            }
            break;
        }

        GXLoadLightObjImm(&_RwGCLightObjs[pipeData->numLights], 1 << pipeData->numLights);
        pipeData->lightMask |= 1 << pipeData->numLights;
        pipeData->numLights++;
    }
}

/* light plugin constructor, destructor and copy */
static void *rwDlLightExtCnst(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject) {
    _rwDlLightExt *lightExt = LIGHTATTENUATION(object);

    lightExt->flags = FALSE;
    return object;
}

static void *rwDlLightExtDest(void *object, RwInt32 offsetInObject, RwInt32 sizeInObject) {
    return object;
}

static void *rwDlLightExtCopy(void *dstObject, const void *srcObject, RwInt32 offsetInObject,
                              RwInt32 sizeInObject) {
    return dstObject;
}

/* Attaches the light plugin: TRUE on success */
RwBool _rpDlLightPluginAttach(void) {
    _RwDlLightExtOffset =
        RpLightRegisterPlugin(sizeof(_rwDlLightExt), rwID_LIGHTMODULE, rwDlLightExtCnst,
                              rwDlLightExtDest, rwDlLightExtCopy);
    return _RwDlLightExtOffset >= 0;
}
