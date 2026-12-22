/* csdAccess.cpp (original name from the library's allocation calls): the lookups in a project's
 * file data (csdAccess.h). Function, variable and helper names are inferred. Definitions are in
 * reverse address order (deferred inlining emits the last definition first). */
#include "Game/CSD/csdAccess.h"
#include "Game/CSD/Matrix.h"
#include "Game/CSD/csdBase.h"
/* Matching workaround: nothing here uses <cmath>, which the original probably included through one of
 * its own headers. GC/2.7 shares one base address for a section's data only when the section's first
 * object is not weak. The header's inline sqrtf has two weak constants, which come first in .rodata,
 * so ResetEntry addresses each of its five floats separately. Revisit if the original header is
 * known. */
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace Chao {
namespace CSD {

/* The default values of the channels (zero until SetUpChannelDefaults). */
static int s_defaultsReady;
static ChannelValue s_defaults[kEntryChannelCount];

/* The last request of FindStoredIndex: the number of stored channels below the channel, for the
 * mask. A request for the same mask and the same or a later channel resumes counting there. */
static int s_cachedCount;
static int s_cachedChannel;
static u32 s_cachedMask;

/* The mask of all channels, built when the defaults are set up. */
static u32 s_fullChannelMask;

/* Functions that are used above their definition. */
static SceneData *FindScene(const char *name, const SceneFolder *folder, const char **foundName);
static SceneData *FindSceneByPath(char *path, const SceneFolder *folder, const char **foundName);
static SceneFolder *FindFolderByName(const char *name, const SceneFolder *folder);
static SceneFolder *FindFolderByPath(char *path, const SceneFolder *folder);
static void RemoveFirstComponent(char *path);

static inline void SetUpChannelDefaults() {
    if (s_defaultsReady) {
        return;
    }
    s_defaults[0].integer = 0;
    s_defaults[1].number = 0.0f;
    s_defaults[2].number = 0.0f;
    s_defaults[3].number = 0.0f;
    s_defaults[4].number = 1.0f;
    s_defaults[5].number = 1.0f;
    s_defaults[6].number = 0.0f;
    s_defaults[7].integer = -1;
    s_defaults[8].integer = -1;
    s_defaults[9].integer = -1;
    s_defaults[10].integer = -1;
    s_defaults[11].integer = -1;
    s_defaults[12].integer = 0;
    s_defaults[13].integer = 0;
    s_defaults[14].integer = 0;
    s_defaultsReady = 1;
    for (int channel = 0; channel < kEntryChannelCount; channel++) {
        s_fullChannelMask |= 1 << channel;
    }
}

u32 GetFullChannelMask() {
    return s_fullChannelMask;
}

/* Returns the position of the channel's value among the stored values, or -1 if the channel is
 * not stored. */
static inline int FindStoredIndex(int channel, u32 channelMask) {
    if (channelMask == 0) {
        return -1;
    }

    int index = 0;
    int bit = 0;
    if (s_cachedMask == channelMask && s_cachedChannel <= channel) {
        index = s_cachedCount;
        bit = s_cachedChannel;
    }
    for (; bit < kEntryChannelCount; bit++) {
        if (bit == channel) {
            s_cachedCount = index;
            s_cachedChannel = channel;
            s_cachedMask = channelMask;
            if (channelMask & (1 << bit)) {
                return index;
            }
            return -1;
        }
        if (channelMask & (1 << bit)) {
            index++;
        }
    }
    s_cachedMask = 0;
    return -1;
}

ChannelValue GetChannelValue(int channel, u32 channelMask, const ChannelValue *values) {
    int index = FindStoredIndex(channel, channelMask);

    if (index < 0) {
        SetUpChannelDefaults();
        return s_defaults[channel];
    }
    return values[index];
}

static int CompareNodeNames(const void *a, const void *b) {
    return strcmp(static_cast<const UnkNodeEntry_80366640 *>(a)->name,
                  static_cast<const UnkNodeEntry_80366640 *>(b)->name);
}

int CompareNames(const void *a, const void *b) {
    return strcmp(static_cast<const NameEntry *>(a)->name, static_cast<const NameEntry *>(b)->name);
}

void ResetEntry(MotionPaletteEntry *entry) {
    SetUpChannelDefaults();
    memset(entry, 0, sizeof(MotionPaletteEntry));
    SetMatrixIdentity(&entry->matrix);
    entry->field_0x24 = -1;
    EntryChannelValues &values = entry->channels.named;
    values.tint = -1;
    values.scale.x = 1.0f;
    values.scale.y = 1.0f;
    values.pattern = -100000.0f;
    values.colors[0] = values.colors[1] = values.colors[2] = values.colors[3] = -1;
    entry->textWidth = -1.0f;
    entry->charSpacing = -1000000.0f;
}

SceneData *GetSceneByName(const char *name, const Project *project, const char **foundName) {
    if (foundName != NULL) {
        *foundName = NULL;
    }
    return FindScene(name, project->root, foundName);
}

static SceneData *FindScene(const char *name, const SceneFolder *folder, const char **foundName) {
    NameEntry key;
    key.name = name;
    key.index = -1;
    const NameEntry *entry = static_cast<const NameEntry *>(
        bsearch(&key, folder->sceneNames, folder->sceneCount, sizeof(NameEntry), CompareNames));

    if (entry != NULL) {
        if (foundName != NULL) {
            *foundName = entry->name;
        }
        return folder->scenes[entry->index];
    }
    for (int i = 0; i < folder->folderCount; i++) {
        SceneData *scene = FindScene(name, &folder->folders[i], foundName);
        if (scene != NULL) {
            return scene;
        }
    }
    return NULL;
}

const UnkNodeEntry_80366640 *FindNode(const char *name, const SceneData *scene) {
    UnkNodeEntry_80366640 key;
    key.name = name;
    key.layer = -1;
    key.element = -1;
    const UnkNodeEntry_80366640 *entry = static_cast<const UnkNodeEntry_80366640 *>(bsearch(
        &key, scene->nodes, scene->nodeCount, sizeof(UnkNodeEntry_80366640), CompareNodeNames));
    /* Matching workaround: the test gives the original's 0x5C bytes; revisit on a natural form. */
    if (entry != NULL) {
        return entry;
    }
    return NULL;
}

SceneData *GetSceneByPath(const char *path, const Project *project, const char **foundName) {
    if (foundName != NULL) {
        *foundName = NULL;
    }
    /* The path is copied because the lookup removes its components. The copy is not released when
     * the first component is not the project's name. */
    char *copy = static_cast<char *>(Alloc(strlen(path) + 1, __FILE__, __LINE__));
    strcpy(copy, path);
    const char *separator = strchr(copy, '/');
    if (strncmp(copy, project->name, separator - copy) != 0) {
        return NULL;
    }
    RemoveFirstComponent(copy);
    SceneData *scene = FindSceneByPath(copy, project->root, foundName);
    Free(copy);
    return scene;
}

/* Copies the path up to its first '/'. The callers have checked that it has one. */
static void CopyFirstComponent(char *buffer, char *path) {
    /* Matching workaround: the original computes the length twice. MWCC does that when the two
     * differences have different types, here through the pointer to const. With one type it keeps
     * the first result (seven words differ). Revisit if the original expression is found. */
    const char *component = path;
    char *separator = strchr(path, '/');

    strncpy(buffer, component, separator - component);
    buffer[separator - path] = '\0';
}

/* Remove the first component and its slash. The original allocates and frees an unused
 * copy of the path and empties the path if that allocation fails. */
static void RemoveFirstComponent(char *path) {
    char *copy = static_cast<char *>(Alloc(strlen(path) + 1, __FILE__, __LINE__));

    if (copy == NULL) {
        strcpy(path, "");
        return;
    }
    strcpy(copy, path);
    //! @bug The original strcpy has undefined behavior when the suffix overlaps its destination.
#ifndef SHADOW_MATCHING
    const char *suffix = strchr(path, '/') + 1;
    memmove(path, suffix, strlen(suffix) + 1);
#else
    strcpy(path, strchr(path, '/') + 1);
#endif
    Free(copy);
}

static int HasSeparator(char *path) {
    return strchr(path, '/') != NULL;
}

static SceneData *FindSceneByPath(char *path, const SceneFolder *folder, const char **foundName) {
    if (HasSeparator(path)) {
        char *component = static_cast<char *>(Alloc(strlen(path) + 1, __FILE__, __LINE__));
        if (component == NULL) {
            return NULL;
        }
        CopyFirstComponent(component, path);
        NameEntry key;
        key.name = component;
        key.index = -1;
        const NameEntry *entry = static_cast<const NameEntry *>(bsearch(
            &key, folder->folderNames, folder->folderCount, sizeof(NameEntry), CompareNames));
        Free(component);
        if (entry != NULL) {
            RemoveFirstComponent(path);
            return FindSceneByPath(path, &folder->folders[entry->index], foundName);
        }
        return NULL;
    }

    NameEntry key;
    key.name = path;
    key.index = -1;
    const NameEntry *entry = static_cast<const NameEntry *>(
        bsearch(&key, folder->sceneNames, folder->sceneCount, sizeof(NameEntry), CompareNames));
    if (entry != NULL) {
        if (foundName != NULL) {
            *foundName = folder->sceneNames[entry->index].name;
        }
        return folder->scenes[entry->index];
    }
    return NULL;
}

SceneFolder *GetFolderByName(const char *name, const Project *project) {
    return FindFolderByName(name, project->root);
}

SceneFolder *GetFolderByPath(const char *path, const Project *project) {
    /* The path is copied because the lookup removes its components. The copy is not released when
     * the first component is not the project's name. */
    char *copy = static_cast<char *>(Alloc(strlen(path) + 1, __FILE__, __LINE__));
    strcpy(copy, path);
    const char *separator = strchr(copy, '/');
    if (strncmp(copy, project->name, separator - copy) != 0) {
        return NULL;
    }
    RemoveFirstComponent(copy);
    SceneFolder *folder = FindFolderByPath(copy, project->root);
    Free(copy);
    return folder;
}

static SceneFolder *FindFolderByName(const char *name, const SceneFolder *folder) {
    NameEntry key;
    key.name = name;
    key.index = -1;
    const NameEntry *entry = static_cast<const NameEntry *>(
        bsearch(&key, folder->folderNames, folder->folderCount, sizeof(NameEntry), CompareNames));

    if (entry != NULL) {
        return &folder->folders[entry->index];
    }
    for (int i = 0; i < folder->folderCount; i++) {
        SceneFolder *found = FindFolderByName(name, &folder->folders[i]);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

static SceneFolder *FindFolderByPath(char *path, const SceneFolder *folder) {
    if (HasSeparator(path)) {
        char *component = static_cast<char *>(Alloc(strlen(path) + 1, __FILE__, __LINE__));
        if (component == NULL) {
            return NULL;
        }
        CopyFirstComponent(component, path);
        NameEntry key;
        key.name = component;
        key.index = -1;
        const NameEntry *entry = static_cast<const NameEntry *>(bsearch(
            &key, folder->folderNames, folder->folderCount, sizeof(NameEntry), CompareNames));
        Free(component);
        if (entry != NULL) {
            RemoveFirstComponent(path);
            return FindFolderByPath(path, &folder->folders[entry->index]);
        }
        return NULL;
    }

    NameEntry key;
    key.name = path;
    key.index = -1;
    const NameEntry *entry = static_cast<const NameEntry *>(
        bsearch(&key, folder->folderNames, folder->folderCount, sizeof(NameEntry), CompareNames));
    if (entry != NULL) {
        return &folder->folders[entry->index];
    }
    return NULL;
}

int FindNameIndex(const NameEntry *names, int count, const char *name) {
    NameEntry key;
    key.name = name;
    key.index = -1;
    const NameEntry *entry = static_cast<const NameEntry *>(
        bsearch(&key, names, count, sizeof(NameEntry), CompareNames));

    if (entry != NULL) {
        return entry->index;
    }
    return -1;
}

} // namespace CSD
} // namespace Chao
