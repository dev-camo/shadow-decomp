/* RenderWare user data plugin (plugin ID 0x11F): the user data arrays of geometries, world sectors,
 * frames, cameras, lights, materials and textures, their streams and accessors, and the attachment
 * of the plugin. A debug build of another GameCube game with this version of the library has most
 * of these functions in rpusrdat.c. */
#include "rw/rpusrdat.h"
#include <string.h>
#include "layout_check.h"

#define rwMEMHINT_USERDATA (rwMEMHINTDUR_EVENT | rpID_USERDATAPLUGIN)
#define rwMEMHINT_STRING (rwMEMHINTDUR_EVENT | rwID_STRING)

/* duplicates a string, or gives NULL for NULL */
#define rwstrdup(result, string)                                                                   \
    do {                                                                                           \
        (result) = NULL;                                                                           \
        if ((string) != NULL) {                                                                    \
            (result) = RwMalloc((rwstrlen(string) + 1) * sizeof(RwChar), rwMEMHINT_STRING);        \
            if ((result) != NULL) {                                                                \
                rwstrcpy((result), (string));                                                      \
            }                                                                                      \
        }                                                                                          \
    } while (0)

/* The plugin's globals, declared in reverse address order (the compiler places them in .sbss
 * last first): the user data module's registration, then the plugin offsets of the user data list
 * and its stream extension per object type */
RwModuleInfo userDataModule;
static RwInt32 userDataTextureStreamOffset;
static RwInt32 userDataTextureOffset;
static RwInt32 userDataMaterialStreamOffset;
static RwInt32 userDataMaterialOffset;
static RwInt32 userDataLightStreamOffset;
static RwInt32 userDataLightOffset;
static RwInt32 userDataCameraStreamOffset;
static RwInt32 userDataCameraOffset;
static RwInt32 userDataFrameStreamOffset;
static RwInt32 userDataFrameOffset;
static RwInt32 userDataWorldSectorStreamOffset;
static RwInt32 userDataWorldSectorOffset;
static RwInt32 userDataGeometryStreamOffset;
static RwInt32 userDataGeometryOffset;

#define USERDATALIST(object, offset) RWPLUGINOFFSET(RpUserDataList, object, offset)

/* engine plugin constructor */
static void *UserDataOpen(void *instance, RwInt32 offset, RwInt32 size) {
    userDataModule.numInstances++;
    return instance;
}

/* engine plugin destructor */
static void *UserDataClose(void *instance, RwInt32 offset, RwInt32 size) {
    userDataModule.numInstances--;
    return instance;
}

/* The compiler expanded the static inline functions for an array and for a list of arrays in their
 * callers. A debug build of another GameCube game with this version of the library has each of them
 * as a function of its own, with these names, parameters and variables. The PS2 release
 * (SLUS-21261) keeps the array copy (0x001E1538) and the list's stream size (0x001E1CA0) as
 * functions. */

/* Frees a user data array's name, strings and data */
static inline void UserDataDestruct(RpUserDataArray *userData) {
    RwInt32 i;
    RwChar **charData;

    if (userData->name != NULL) {
        RwFree(userData->name);
        userData->name = NULL;
    }
    if (userData->format == rpSTRINGUSERDATA) {
        charData = userData->data;
        for (i = 0; i < userData->numElements; i++) {
            if (charData[i] != NULL) {
                RwFree(charData[i]);
            }
        }
    }
    if (userData->data != NULL) {
        RwFree(userData->data);
        userData->data = NULL;
    }
}

/* Copies a user data array, duplicating its name, strings and data */
static inline void UserDataCopy(RpUserDataArray *dstUserData, RpUserDataArray *srcUserData) {
    RwInt32 dataSize;
    RwInt32 i;
    RwChar **srcCharData;
    RwChar **dstCharData;

#ifndef SHADOW_MATCHING
    //! @bug The original skips absent fields, leaving cleanup to read uninitialized pointers.
    dstUserData->name = NULL;
    dstUserData->data = NULL;
#endif
    dstUserData->format = srcUserData->format;
    dstUserData->numElements = srcUserData->numElements;
    if (srcUserData->name != NULL) {
        rwstrdup(dstUserData->name, srcUserData->name);
    }
    if (srcUserData->data != NULL) {
        dataSize = dstUserData->numElements * RpUserDataGetFormatSize(dstUserData->format);
        dstUserData->data = RwMalloc(dataSize, rwMEMHINT_USERDATA);
        if (dstUserData->format == rpSTRINGUSERDATA) {
            srcCharData = srcUserData->data;
            dstCharData = dstUserData->data;
            for (i = 0; i < dstUserData->numElements; i++) {
                if (srcCharData[i] == NULL) {
                    dstCharData[i] = NULL;
                } else {
                    rwstrdup(dstCharData[i], srcCharData[i]);
                }
            }
        } else {
            memcpy(dstUserData->data, srcUserData->data, dataSize);
        }
    }
}

/* Reads a user data array from a stream */
static RwStream *UserDataStreamRead(RpUserDataArray *userData, RwStream *stream) {
    RwInt32 i;
    RwInt32 length;
    RwChar **charData;

    if (RwStreamReadInt32(stream, &length, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
#ifndef SHADOW_MATCHING
    //! @bug For an absent name the original leaves the pointer unset, but cleanup tests it.
    userData->name = NULL;
#endif
    if (length > 0) {
        userData->name = RwMalloc(length, rwMEMHINT_USERDATA);
        if (userData->name == NULL) {
            return NULL;
        }
        if (RwStreamRead(stream, userData->name, length) == 0) {
            return NULL;
        }
    }
    if (RwStreamReadInt32(stream, (RwInt32 *)&userData->format, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, &userData->numElements, sizeof(RwInt32)) == NULL) {
        return NULL;
    }

    switch (userData->format) {
    case rpINTUSERDATA:
        userData->data = RwMalloc(userData->numElements * sizeof(RwInt32), rwMEMHINT_USERDATA);
        if (userData->data == NULL) {
            return NULL;
        }
        if (RwStreamReadInt32(stream, userData->data, userData->numElements * sizeof(RwInt32)) ==
            NULL) {
            return NULL;
        }
        break;
    case rpREALUSERDATA:
        userData->data = RwMalloc(userData->numElements * sizeof(RwReal), rwMEMHINT_USERDATA);
        if (userData->data == NULL) {
            return NULL;
        }
        if (RwStreamReadReal(stream, userData->data, userData->numElements * sizeof(RwReal)) ==
            NULL) {
            return NULL;
        }
        break;
    case rpSTRINGUSERDATA:
        userData->data = RwMalloc(userData->numElements * sizeof(RwChar *), rwMEMHINT_USERDATA);
        if (userData->data == NULL) {
            return NULL;
        }
        charData = userData->data;
        for (i = 0; i < userData->numElements; i++) {
            if (RwStreamReadInt32(stream, &length, sizeof(RwInt32)) == NULL) {
                return NULL;
            }
            if (length > 0) {
                charData[i] = RwMalloc(length, rwMEMHINT_USERDATA);
                if (charData[i] == NULL) {
                    return NULL;
                }
                if (RwStreamRead(stream, charData[i], length) == 0) {
                    return NULL;
                }
            } else {
                charData[i] = NULL;
            }
        }
        break;
    default:
        return NULL;
    }
    return stream;
}

/* Writes a user data array to a stream */
static RwStream *UserDataStreamWrite(RpUserDataArray *userData, RwStream *stream) {
    RwInt32 i;
    RwInt32 length;
    RwChar **charData;

    length = userData->name != NULL ? rwstrlen(userData->name) + 1 : 0;
    if (RwStreamWriteInt32(stream, &length, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (length > 0 && RwStreamWrite(stream, userData->name, length) == NULL) {
        return NULL;
    }
    if (RwStreamWriteInt32(stream, (RwInt32 *)&userData->format, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (RwStreamWriteInt32(stream, &userData->numElements, sizeof(RwInt32)) == NULL) {
        return NULL;
    }

    switch (userData->format) {
    case rpINTUSERDATA:
        if (RwStreamWriteInt32(stream, userData->data, userData->numElements * sizeof(RwInt32)) ==
            NULL) {
            return NULL;
        }
        break;
    case rpREALUSERDATA:
        if (RwStreamWriteReal(stream, userData->data, userData->numElements * sizeof(RwReal)) ==
            NULL) {
            return NULL;
        }
        break;
    case rpSTRINGUSERDATA:
        charData = userData->data;
        for (i = 0; i < userData->numElements; i++) {
            length = charData[i] != NULL ? rwstrlen(charData[i]) + 1 : 0;
            if (RwStreamWriteInt32(stream, &length, sizeof(RwInt32)) == NULL) {
                return NULL;
            }
            if (length > 0 && RwStreamWrite(stream, charData[i], length) == NULL) {
                return NULL;
            }
        }
        break;
    default:
        return NULL;
    }
    return stream;
}

/* The stream size of a user data array */
static inline RwInt32 UserDataGetSize(RpUserDataArray *userData) {
    RwInt32 i;
    RwInt32 length;
    RwInt32 size = 0;
    RwChar **charData;

    if (userData != NULL) {
        /* the name length, then the name with its terminator */
        size = sizeof(RwInt32);
        if (userData->name != NULL) {
            length = rwstrlen(userData->name) + 1;
            size += length;
        }
        /* the format and the number of elements */
        size += sizeof(RwInt32) + sizeof(RwInt32);

        switch (userData->format) {
        case rpINTUSERDATA:
            size += userData->numElements * sizeof(RwInt32);
            break;
        case rpREALUSERDATA:
            size += userData->numElements * sizeof(RwReal);
            break;
        case rpSTRINGUSERDATA:
            charData = userData->data;
            for (i = 0; i < userData->numElements; i++) {
                size += sizeof(RwInt32);
                if (charData[i] != NULL) {
                    length = rwstrlen(charData[i]) + 1;
                    size += length;
                }
            }
            break;
        }
    }
    return size;
}

/* Makes an empty user data list */
static inline void UserDataListConstruct(RpUserDataList *userDataList) {
    userDataList->numElements = 0;
    userDataList->userData = NULL;
}

/* Frees the arrays of a user data list and empties it */
static inline void UserDataListDestruct(RpUserDataList *userDataList) {
    RwInt32 i;

    if (userDataList->userData != NULL) {
        for (i = 0; i < userDataList->numElements; i++) {
            UserDataDestruct(&userDataList->userData[i]);
        }
        RwFree(userDataList->userData);
    }
    userDataList->userData = NULL;
    userDataList->numElements = 0;
}

/* Copies a user data list over another */
static void UserDataListCopy(RpUserDataList *dstList, const RpUserDataList *srcList) {
    RwInt32 i;

    UserDataListDestruct(dstList);
    dstList->numElements = srcList->numElements;
    if (dstList->numElements > 0) {
        dstList->userData =
            RwMalloc(dstList->numElements * sizeof(RpUserDataArray), rwMEMHINT_USERDATA);
        for (i = 0; i < dstList->numElements; i++) {
            UserDataCopy(&dstList->userData[i], &srcList->userData[i]);
        }
    }
}

/* Reads a user data list from a stream: the number of arrays, then the arrays */
static inline RwStream *UserDataListStreamRead(RpUserDataList *list, RwStream *stream) {
    RwInt32 i;
    RwInt32 numElements;

    if (list != NULL && RwStreamReadInt32(stream, &numElements, sizeof(RwInt32)) != NULL) {
        list->numElements = numElements;
        list->userData = RwMalloc(list->numElements * sizeof(RpUserDataArray), rwMEMHINT_USERDATA);
        for (i = 0; i < list->numElements; i++) {
            stream = UserDataStreamRead(&list->userData[i], stream);
        }
    }
    return stream;
}

/* Writes a user data list to a stream: the number of arrays with a format, then those arrays */
static inline RwStream *UserDataListStreamWrite(const RpUserDataList *list, RwStream *stream) {
    RwInt32 i;
    RwUInt32 numElementsToStream; /* compared unsigned */

    if (list != NULL && list->numElements > 0) {
        numElementsToStream = 0;
        for (i = 0; i < list->numElements; i++) {
            if (list->userData[i].format != rpNAUSERDATAFORMAT) {
                numElementsToStream++;
            }
        }
        if (numElementsToStream != 0 &&
            RwStreamWriteInt32(stream, (RwInt32 *)&numElementsToStream, sizeof(RwInt32)) != NULL) {
            for (i = 0; i < list->numElements; i++) {
                if (list->userData[i].format != rpNAUSERDATAFORMAT) {
                    stream = UserDataStreamWrite(&list->userData[i], stream);
                }
            }
        }
    }
    return stream;
}

/* The stream size of a user data list: the arrays with a format and, if there are any, their
 * count */
static inline RwInt32 UserDataListGetSize(const RpUserDataList *list) {
    RwInt32 i;
    RwInt32 size = 0;

    if (list != NULL && list->numElements > 0) {
        for (i = 0; i < list->numElements; i++) {
            if (list->userData[i].format != rpNAUSERDATAFORMAT) {
                size += UserDataGetSize(&list->userData[i]);
            }
        }
        if (size > 0) {
            size += sizeof(RwInt32);
        }
    }
    return size;
}

/* The number of a user data list's arrays with data */
static inline RwInt32 UserDataListGetNumElements(const RpUserDataList *list) {
    RwInt32 numElements = 0;
    RwInt32 i;

    for (i = 0; i < list->numElements; i++) {
        if (list->userData[i].data != NULL) {
            numElements++;
        }
    }
    return numElements;
}

/* object plugin constructor: an empty list */
static void *UserDataObjectConstruct(void *object, RwInt32 offset, RwInt32 size) {
    RpUserDataList *userDataList = USERDATALIST(object, offset);

    UserDataListConstruct(userDataList);
    return object;
}

/* object plugin destructor */
static void *UserDataObjectDestruct(void *object, RwInt32 offset, RwInt32 size) {
    RpUserDataList *userDataList = USERDATALIST(object, offset);

    UserDataListDestruct(userDataList);
    return object;
}

/* object plugin copy */
static void *UserDataObjectCopy(void *destinationObject, const void *sourceObject, RwInt32 offset,
                                RwInt32 size) {
    RpUserDataList *dstUserDataList = USERDATALIST(destinationObject, offset);
    const RpUserDataList *srcUserDataList = USERDATALIST(sourceObject, offset);

    UserDataListCopy(dstUserDataList, srcUserDataList);
    return destinationObject;
}

/* object stream read */
static RwStream *UserDataObjectStreamRead(RwStream *stream, RwInt32 length, void *object,
                                          RwInt32 offset, RwInt32 size) {
    RpUserDataList *userDataList = USERDATALIST(object, offset);

    UserDataListStreamRead(userDataList, stream);
    return stream;
}

/* object stream write */
static RwStream *UserDataObjectStreamWrite(RwStream *stream, RwInt32 length, const void *object,
                                           RwInt32 offset, RwInt32 size) {
    const RpUserDataList *userDataList = USERDATALIST(object, offset);

    UserDataListStreamWrite(userDataList, stream);
    return stream;
}

/* object stream size */
static RwInt32 UserDataObjectGetSize(const void *object, RwInt32 offsetInObject,
                                     RwInt32 sizeInObject) {
    const RpUserDataList *userDataList = USERDATALIST(object, offsetInObject);

    return UserDataListGetSize(userDataList);
}

RwInt32 RpGeometryGetUserDataArrayCount(const RpGeometry *geometry) {
    const RpUserDataList *userDataList = USERDATALIST(geometry, userDataGeometryOffset);

    return UserDataListGetNumElements(userDataList);
}

RpUserDataArray *RpGeometryGetUserDataArray(const RpGeometry *geometry, RwInt32 index) {
    const RpUserDataList *userDataList = USERDATALIST(geometry, userDataGeometryOffset);

    if (index < userDataList->numElements) {
        return &userDataList->userData[index];
    }
    return NULL;
}

RwInt32 fn_80452C04(RpWorldSector *sector) {
    const RpUserDataList *userDataList = USERDATALIST(sector, userDataWorldSectorOffset);

    return UserDataListGetNumElements(userDataList);
}

RpUserDataArray *fn_80452C4C(RpWorldSector *sector, RwInt32 index) {
    const RpUserDataList *userDataList = USERDATALIST(sector, userDataWorldSectorOffset);

    if (index < userDataList->numElements) {
        return &userDataList->userData[index];
    }
    return NULL;
}

RwChar *RpUserDataArrayGetName(RpUserDataArray *array) {
    return array->name;
}

RwInt32 fn_80452C80(RpUserDataArray *array) {
    return array->format;
}

RwInt32 fn_80452C88(RpUserDataArray *array, RwInt32 index) {
    return ((RwInt32 *)array->data)[index];
}

RwInt32 RpUserDataGetFormatSize(RpUserDataFormat format) {
    switch (format) {
    case rpINTUSERDATA:
        return sizeof(RwInt32);
    case rpREALUSERDATA:
        return sizeof(RwReal);
    case rpSTRINGUSERDATA:
        return sizeof(RwChar *);
    }
    return 0;
}

RwBool RpUserDataPluginAttach(void) {
    if (RwEngineRegisterPlugin(0, rpID_USERDATAPLUGIN, UserDataOpen, UserDataClose) < 0) {
        return FALSE;
    }

    userDataGeometryOffset = RpGeometryRegisterPlugin(sizeof(RpUserDataList), rpID_USERDATAPLUGIN,
                                                      UserDataObjectConstruct,
                                                      UserDataObjectDestruct, UserDataObjectCopy);
    if (userDataGeometryOffset < 0) {
        return FALSE;
    }
    userDataGeometryStreamOffset =
        RpGeometryRegisterPluginStream(rpID_USERDATAPLUGIN, UserDataObjectStreamRead,
                                       UserDataObjectStreamWrite, UserDataObjectGetSize);
    if (userDataGeometryStreamOffset < 0) {
        return FALSE;
    }

    /* the original checks the geometry offsets again here, not the world sector ones */
    userDataWorldSectorOffset = RpWorldSectorRegisterPlugin(
        sizeof(RpUserDataList), rpID_USERDATAPLUGIN, UserDataObjectConstruct,
        UserDataObjectDestruct, UserDataObjectCopy);
    if (userDataGeometryOffset < 0) {
        return FALSE;
    }
    userDataWorldSectorStreamOffset =
        RpWorldSectorRegisterPluginStream(rpID_USERDATAPLUGIN, UserDataObjectStreamRead,
                                          UserDataObjectStreamWrite, UserDataObjectGetSize);
    if (userDataGeometryStreamOffset < 0) {
        return FALSE;
    }

    userDataFrameOffset =
        RwFrameRegisterPlugin(sizeof(RpUserDataList), rpID_USERDATAPLUGIN, UserDataObjectConstruct,
                              UserDataObjectDestruct, UserDataObjectCopy);
    if (userDataFrameOffset < 0) {
        return FALSE;
    }
    userDataFrameStreamOffset =
        RwFrameRegisterPluginStream(rpID_USERDATAPLUGIN, UserDataObjectStreamRead,
                                    UserDataObjectStreamWrite, UserDataObjectGetSize);
    if (userDataFrameStreamOffset < 0) {
        return FALSE;
    }

    userDataCameraOffset =
        RwCameraRegisterPlugin(sizeof(RpUserDataList), rpID_USERDATAPLUGIN, UserDataObjectConstruct,
                               UserDataObjectDestruct, UserDataObjectCopy);
    if (userDataCameraOffset < 0) {
        return FALSE;
    }
    userDataCameraStreamOffset =
        RwCameraRegisterPluginStream(rpID_USERDATAPLUGIN, UserDataObjectStreamRead,
                                     UserDataObjectStreamWrite, UserDataObjectGetSize);
    if (userDataCameraStreamOffset < 0) {
        return FALSE;
    }

    userDataLightOffset =
        RpLightRegisterPlugin(sizeof(RpUserDataList), rpID_USERDATAPLUGIN, UserDataObjectConstruct,
                              UserDataObjectDestruct, UserDataObjectCopy);
    if (userDataLightOffset < 0) {
        return FALSE;
    }
    userDataLightStreamOffset =
        RpLightRegisterPluginStream(rpID_USERDATAPLUGIN, UserDataObjectStreamRead,
                                    UserDataObjectStreamWrite, UserDataObjectGetSize);
    if (userDataLightStreamOffset < 0) {
        return FALSE;
    }

    userDataMaterialOffset = RpMaterialRegisterPlugin(sizeof(RpUserDataList), rpID_USERDATAPLUGIN,
                                                      UserDataObjectConstruct,
                                                      UserDataObjectDestruct, UserDataObjectCopy);
    if (userDataMaterialOffset < 0) {
        return FALSE;
    }
    userDataMaterialStreamOffset =
        RpMaterialRegisterPluginStream(rpID_USERDATAPLUGIN, UserDataObjectStreamRead,
                                       UserDataObjectStreamWrite, UserDataObjectGetSize);
    if (userDataMaterialStreamOffset < 0) {
        return FALSE;
    }

    userDataTextureOffset = RwTextureRegisterPlugin(sizeof(RpUserDataList), rpID_USERDATAPLUGIN,
                                                    UserDataObjectConstruct, UserDataObjectDestruct,
                                                    UserDataObjectCopy);
    if (userDataTextureOffset < 0) {
        return FALSE;
    }
    userDataTextureStreamOffset =
        RwTextureRegisterPluginStream(rpID_USERDATAPLUGIN, UserDataObjectStreamRead,
                                      UserDataObjectStreamWrite, UserDataObjectGetSize);
    if (userDataTextureStreamOffset < 0) {
        return FALSE;
    }
    return TRUE;
}
