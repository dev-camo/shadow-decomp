/* Loaded groups hold consecutive 16-bit resource IDs. A group comes from a file image or
 * a single item. Moving it to ARAM replaces the items with addresses and sizes. Readers
 * then share a reference-counted copy of each requested item in main memory.
 *
 * The original filename is unknown. Names are inferred from the code. */
#include <cstdint>
#include <cstring>
#include <dolphin/ar.h>

#include "Game/fn_804110EC_allocator_hooks.h"
#include "Game/fn_80410630_pack.h"
#include "Game/fn_80411714_resource_groups.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/MotionRange.h"
#include "Game/fn_8042_byte_order.h"
#include "Game/fn_8042_name_registry.h"

static ResourceGroup *s_groupHead;
static ResourceRecord *s_lastRecord;
static unsigned short s_queryMotionId;
static unsigned short s_enumeratedMotionId;

/* These two IDs are only checked and cleared when releasing instances. */
static unsigned short lbl_805F13BC;
static unsigned short lbl_805F13BE;

/* Each ARAM group has one ResourceSource per item immediately after this header. */
struct AramResourceGroup {
    /* 0x00 */ ResourceGroup header;
    /* 0x14 */ unsigned int aramAddress;
    /* 0x18 */ ResourceInstance *instances;
};
CHECK_SIZEOF(AramResourceGroup, 0x1C);

/* A window record (flag 0x8000) applies between two frames. A frame record (0x4000) applies at one
 * frame. A negative window endpoint stands for the corresponding endpoint of the item's range.
 * MotionResourceRelocateGroup swaps only the first two 16-bit words of a window and the first word
 * of a frame, even though both formats store frame numbers as floats. */
struct ResourceWindowRecord {
    /* 0x00 */ ResourceRecord header;
    /* 0x04 */ float startFrame;
    /* 0x08 */ float endFrame;
};
CHECK_SIZEOF(ResourceWindowRecord, 0xC);

struct ResourceFrameRecord {
    /* 0x00 */ ResourceRecord header;
    /* 0x04 */ float frame;
};
CHECK_SIZEOF(ResourceFrameRecord, 0x8);

static inline void AdvanceRecord(ResourceRecord *&record, unsigned short size) {
    record = reinterpret_cast<ResourceRecord *>(reinterpret_cast<char *>(record) + size);
}

/* Matching workaround: use a signed ID for the range test. Using the unsigned short
 * directly adds a branch and return at MotionResourceNextBlock+0x118. An int parameter moves the
 * masked ID from r4 to r3. Revisit when the original ID types are known. */
static inline ResourceItem *FindItem(unsigned short id) {
    ResourceGroup *group = s_groupHead;

    /* As in FindEntry, the original checks the head before the loop (MotionResourceGetName+0x20).
     */
    if (group == 0) {
        return 0;
    }

    const int idValue = id;
    for (; group != 0; group = group->next) {
        const int firstId = group->firstId;
        if (firstId <= idValue && firstId + group->count > idValue) {
            const int offset = id - firstId;

            if (group->hasInstances) {
                AramResourceGroup *aram = reinterpret_cast<AramResourceGroup *>(group);
                ResourceInstance *instance;

                for (instance = aram->instances; instance != 0; instance = instance->next) {
                    if (instance->id == id) {
                        return &instance->item;
                    }
                }
                return 0;
            }
            return &group->items[offset];
        }
    }
    return 0;
}

/* Drops one reference to the copy of an id's item and frees the copy with its last reference. */
static inline void ReleaseInstance(unsigned short id) {
    ResourceGroup *group = s_groupHead;

    if (id == 0) {
        return;
    }
    for (; group != 0; group = group->next) {
        if (group->firstId <= id && id < group->firstId + group->count) {
            ResourceInstance *previous;
            ResourceInstance *instance;

            if (!group->hasInstances) {
                return;
            }
            AramResourceGroup *aram = reinterpret_cast<AramResourceGroup *>(group);
            previous = 0;
            for (instance = aram->instances; instance != 0; instance = instance->next) {
                if (instance->id == id) {
                    if (--instance->referenceCount == 0) {
                        if (previous != 0) {
                            previous->next = instance->next;
                        } else {
                            aram->instances = instance->next;
                        }
                        MotionFree(instance);
                    }
                    return;
                }
                previous = instance;
            }
            return;
        }
    }
}

/* Convert data written in the opposite byte order. Versions below 3 are left untouched. */
static inline int FixDataHeader(ResourceData *data) {
    ResourceBlock *block;

    if (data->version >= 3) {
        if (NEEDS_BYTE_SWAP(data->byteOrderFlag)) {
            MotionSwapBytes32(&data->entryId, &data->entryId, 1);
            MotionSwapBytes32(&data->size, &data->size, 1);
            MotionSwapBytes16(&data->unknown10, &data->unknown10, 1);
            MotionSwapBytes16(&data->unknown12, &data->unknown12, 1);

            block = &data->firstBlock;
            while (block != 0) {
                int elementBytes;

                MotionSwapBytes32(&block->size, &block->size, 1);
                MotionSwapBytes16(&block->count, &block->count, 1);
                /* An int, so that the division is signed. */
                elementBytes = block->size - sizeof(ResourceBlock);
                if (data->flags & 1) {
                    MotionSwapBytes16(block + 1, block + 1, elementBytes / 2);
                } else {
                    MotionSwapBytes32(block + 1, block + 1, elementBytes / 4);
                }
                if (block->hasNext) {
                    block = reinterpret_cast<ResourceBlock *>(reinterpret_cast<char *>(block) +
                                                              block->size);
                } else {
                    block = 0;
                }
            }
        }
        return 1;
    }
    return 0;
}

/* Transfers start on an ARAM block boundary and cover whole blocks. */
static inline void AlignTransferBase(char *&address) {
    const std::uintptr_t excess = reinterpret_cast<std::uintptr_t>(address) % ARQ_DMA_ALIGNMENT;

    if (excess != 0) {
        address -= excess;
    }
}

static inline void AlignTransferSize(int &size) {
    if (size % ARQ_DMA_ALIGNMENT != 0) {
        size += ARQ_DMA_ALIGNMENT - size % ARQ_DMA_ALIGNMENT;
    }
}

/* Fixes the byte order of the data and returns whether it is valid: it has a supported version and
 * the three lowest flags set. */
int MotionResourceValidateData(ResourceData *data) {
    int valid = 1;

    if (!FixDataHeader(data)) {
        return 0;
    }
    if (!(data->flags & 1)) {
        valid = 0;
    }
    if (!(data->flags & 2)) {
        valid = 0;
    }
    if (!(data->flags & 4)) {
        valid = 0;
    }
    return valid;
}

/* Move the items to one ARAM block and replace the group in the list. The new group keeps
 * the address and length of each part so a reader can copy one item back to main memory.
 * On failure the original group stays in the list. */
ResourceGroup *MotionResourceMoveGroupToAram(ResourceGroup *group) {
    unsigned int dataOffset;
    AramResourceGroup *converted;
    ResourceSource *sources;
    ResourceGroup *other;
    void (*release)(void *);
    int index;

    converted = static_cast<AramResourceGroup *>(
        MotionCalloc(1, group->count * sizeof(ResourceSource) + sizeof(AramResourceGroup)));
    if (converted == 0) {
        return group;
    }
    sources = reinterpret_cast<ResourceSource *>(converted + 1);

    if (group->ownsGroup) {
        /* A separately registered item stores its name and data in separate allocations. */
        char *nameBase;
        char *dataBase;
        int nameBytes;
        int dataBytes;

        /* The original returns here without freeing the new group. */
        if (group->count != 1) {
            return group;
        }
        nameBase = group->items->name;
        AlignTransferBase(nameBase);
        sources->nameSize = std::strlen(group->items->name) + 1;
        sources->nameAddress = group->items->name - nameBase;
        nameBytes = group->items->name + sources->nameSize - nameBase;
        AlignTransferSize(nameBytes);

        dataBase = reinterpret_cast<char *>(group->items->data);
        AlignTransferBase(dataBase);
        sources->dataSize = group->items->data->size;
        /* The data starts after the padded name, so its offset is the first transfer's size. */
        dataOffset = nameBytes;
        sources->dataAddress =
            dataOffset + (reinterpret_cast<char *>(group->items->data) - dataBase);
        dataBytes = reinterpret_cast<char *>(group->items->data) + sources->dataSize - dataBase;
        AlignTransferSize(dataBytes);

        converted->aramAddress = MotionAramAlloc(nameBytes + dataBytes);
        if (converted->aramAddress == 0) {
            MotionFree(converted);
            return group;
        }
        MotionAramWrite(converted->aramAddress, nameBase, dataOffset);
        MotionAramWrite(converted->aramAddress + dataOffset, dataBase, dataBytes);
    } else {
        /* The image holds all parts together. Track the highest end address in bytes.
         * The initial zero is an address sentinel, so the comparison uses integers. */
        char *base = group->items[0].name;
        std::uintptr_t end;

        AlignTransferBase(base);
        const std::uintptr_t start = reinterpret_cast<std::uintptr_t>(base);

        for (index = 0, end = 0; index < group->count; index++) {
            if (group->items[index].name != 0) {
                sources[index].nameSize = std::strlen(group->items[index].name) + 1;
                sources[index].nameAddress =
                    reinterpret_cast<std::uintptr_t>(group->items[index].name) - start;
                const std::uintptr_t nameEnd =
                    reinterpret_cast<std::uintptr_t>(group->items[index].name) +
                    sources[index].nameSize;
                if (end < nameEnd) {
                    end = nameEnd;
                }
            }
            if (group->items[index].data != 0) {
                sources[index].dataSize = group->items[index].data->size;
                sources[index].dataAddress =
                    reinterpret_cast<std::uintptr_t>(group->items[index].data) - start;
                const std::uintptr_t dataEnd =
                    reinterpret_cast<std::uintptr_t>(group->items[index].data) +
                    sources[index].dataSize;
                if (end < dataEnd) {
                    end = dataEnd;
                }
            }
            if (group->items[index].records != 0) {
                ResourceRecord *record = group->items[index].records;

                sources[index].recordsSize = sizeof(ResourceRecord);
                while (static_cast<short>(record->size) != -1) {
                    sources[index].recordsSize += record->size;
                    AdvanceRecord(record, record->size);
                }
                sources[index].recordsAddress =
                    reinterpret_cast<std::uintptr_t>(group->items[index].records) - start;
                const std::uintptr_t recordsEnd =
                    reinterpret_cast<std::uintptr_t>(group->items[index].records) +
                    sources[index].recordsSize;
                if (end < recordsEnd) {
                    end = recordsEnd;
                }
            }
        }

        int bytes = end - start;
        AlignTransferSize(bytes);
        converted->aramAddress = MotionAramAlloc(bytes);
        if (converted->aramAddress == 0) {
            MotionFree(converted);
            return group;
        }
        MotionAramWrite(converted->aramAddress, base, bytes);
    }

    /* Preserve the ID range and list link. The new group owns its ARAM block and copies. */
    converted->header = *group;
    converted->header.items = 0;
    converted->header.hasInstances = 1;
    converted->header.ownsGroup = 0;
    converted->header.release = MotionFree;

    /* Turn the offsets in the sources into ARAM addresses (a records offset of 0 means no
     * records). */
    for (index = 0; index < converted->header.count; index++) {
        sources[index].nameAddress = converted->aramAddress + sources[index].nameAddress;
        sources[index].dataAddress = converted->aramAddress + sources[index].dataAddress;
        if (sources[index].recordsAddress != 0) {
            sources[index].recordsAddress = converted->aramAddress + sources[index].recordsAddress;
        }
    }

    for (other = s_groupHead; other != 0; other = other->next) {
        if (other->next == group) {
            other->next = &converted->header;
            break;
        }
    }
    if (s_groupHead == group) {
        s_groupHead = &converted->header;
    }

    release = group->release;
    if (group->ownsGroup) {
        if (release != 0) {
            release(group->items->data);
        }
        MotionFree(group);
    } else if (release != 0) {
        release(group);
    }
    return &converted->header;
}

/* Acquire a reference to an item in ARAM. The first reference copies the name, data and
 * optional event records into one allocation in main memory. */
void MotionResourceAcquireInstance(unsigned short id) {
    unsigned int recordsOffset;
    ResourceGroup *group = s_groupHead;

    if (id == 0) {
        return;
    }
    for (; group != 0; group = group->next) {
        if (group->firstId > id || id >= group->firstId + group->count) {
            continue;
        }

        if (!group->hasInstances) {
            return;
        }

        AramResourceGroup *aram = reinterpret_cast<AramResourceGroup *>(group);
        ResourceInstance *previous = 0;
        const ResourceSource *sources = reinterpret_cast<const ResourceSource *>(aram + 1);
        ResourceInstance *instance = aram->instances;
        for (; instance != 0; instance = instance->next) {
            if (instance->id == id) {
                instance->referenceCount++;
                return;
            }
            previous = instance;
        }

        const ResourceSource *source = sources + (id - group->firstId);

        /* Each transfer starts at the preceding block boundary. Include the bytes before
         * each part in the transfer size and skip them when setting the item pointers. */
        const unsigned int nameOffset = source->nameAddress % ARQ_DMA_ALIGNMENT;
        int nameSize = static_cast<int>(nameOffset) + source->nameSize;
        const unsigned int dataOffset = source->dataAddress % ARQ_DMA_ALIGNMENT;
        int dataSize = static_cast<int>(dataOffset) + source->dataSize;

        /* Matching workaround: take the optional records address modulo the block size in
         * place. A single remainder expression loses the branch at +0xC0. Revisit if the
         * original handling of optional records becomes known. */
        if (source->recordsAddress != 0) {
            recordsOffset = source->recordsAddress;
            recordsOffset %= ARQ_DMA_ALIGNMENT;
        } else {
            recordsOffset = 0;
        }
        int recordsSize =
            source->recordsSize != 0 ? static_cast<int>(recordsOffset) + source->recordsSize : 0;
        AlignTransferSize(nameSize);
        AlignTransferSize(dataSize);
        AlignTransferSize(recordsSize);

        /* Reserve one extra block to align the first transfer after the instance header. */
        instance = static_cast<ResourceInstance *>(MotionCalloc(
            1, sizeof(ResourceInstance) + ARQ_DMA_ALIGNMENT + nameSize + dataSize + recordsSize));
        if (instance == 0) {
            return;
        }
        instance->referenceCount = 1;
        instance->id = id;

        char *part;
        char *nameBase = reinterpret_cast<char *>(instance + 1);
        const std::uintptr_t excess =
            reinterpret_cast<std::uintptr_t>(nameBase) % ARQ_DMA_ALIGNMENT;
        if (excess != 0) {
            nameBase += ARQ_DMA_ALIGNMENT - excess;
        }
        MotionAramRead(nameBase, source->nameAddress - nameOffset, nameSize);
        instance->item.name = nameBase + nameOffset;

        part = nameBase + nameSize;
        MotionAramRead(part, source->dataAddress - dataOffset, dataSize);
        instance->item.data = reinterpret_cast<ResourceData *>(part + dataOffset);

        unsigned int recordsAddress = source->recordsAddress;
        if (recordsAddress != 0) {
            part += dataSize;
            recordsAddress -= recordsOffset;
            MotionAramRead(part, recordsAddress, recordsSize);
            instance->item.records = reinterpret_cast<ResourceRecord *>(part + recordsOffset);
        }

        if (previous != 0) {
            previous->next = instance;
        } else {
            aram->instances = instance;
        }
        return;
    }
}

/* Drops one reference to the copy of an id's item. */
void MotionResourceReleaseInstance(unsigned short id) {
    ReleaseInstance(id);
}

/* Register a group and resolve each item's pack ID by name. A zero first ID requests
 * the first available range. Return zero if registration fails. */
unsigned short MotionResourceRegisterGroup(ResourceGroup *group) {
    ResourceGroup *last;
    ResourceGroup *other;
    int index;

    if (s_groupHead != 0) {
        for (last = s_groupHead; last != 0; last = last->next) {
            if (last == group) {
                return 0;
            }
        }
    }

    if (group->firstId != 0) {
        if (s_groupHead != 0) {
            last = s_groupHead;
            for (other = s_groupHead; other != 0; other = other->next) {
                last = other;
                if (other->firstId > group->firstId &&
                    other->firstId - group->count < group->firstId) {
                    return 0;
                }
                if (other->firstId < group->firstId &&
                    other->firstId + other->count > group->firstId) {
                    return 0;
                }
            }
            last->next = group;
        } else {
            s_groupHead = group;
        }
    } else if (s_groupHead != 0) {
        unsigned short end;

        /* Skip occupied ID ranges until the gap following end holds the entire group. */
        for (index = 1, end = 0;; index++) {
            for (other = s_groupHead; other != 0; other = other->next) {
                if (other->firstId <= index && other->firstId + other->count > index) {
                    end = other->firstId + other->count - 1;
                    index = end;
                    break;
                }
            }
            if (other == 0 && index - end >= group->count) {
                group->firstId = end + 1;
                break;
            }
            if (index == 0xFFFF) {
                return 0;
            }
        }
        for (last = s_groupHead; last->next != 0; last = last->next) {
        }
        last->next = group;
    } else {
        group->firstId = 1;
        s_groupHead = group;
    }

    for (index = 0; index < group->count; index++) {
        group->items[index].data->entryId = PackFindEntryIdByName(group->items[index].data->name);
    }
    return MotionResourceMoveGroupToAram(group)->firstId;
}

/* The original swaps only the leading halfwords of a window or frame payload. */
static inline void SwapRecordChain(ResourceRecord *record) {
    MotionSwapBytes16(record, record, 2);
    while (static_cast<short>(record->size) != -1) {
        if (record->flags & 0x8000) {
            MotionSwapBytes16(record + 1, record + 1, 2);
        } else if (record->flags & 0x4000) {
            MotionSwapBytes16(record + 1, record + 1, 1);
        }
        record =
            reinterpret_cast<ResourceRecord *>(reinterpret_cast<char *>(record) + record->size);
        MotionSwapBytes16(record, record, 2);
    }
}

/* Relocate a group in place. The 32-bit file offsets occupy the slots that become pointers.
 * On hosts with wider pointers, MotionResourceLoadGroup expands the table separately. */
void MotionResourceRelocateGroup(ResourceGroup *group) {
    int index;
    int swap = 0;

    if (NEEDS_BYTE_SWAP(group->byteOrderFlag)) {
        swap = 1;
        MotionSwapBytes16(&group->firstId, &group->firstId, 1);
        MotionSwapBytes16(&group->count, &group->count, 1);
        MotionSwapBytes32(&group->items, &group->items, 1);
    }

    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(group);
    group->items =
        reinterpret_cast<ResourceItem *>(reinterpret_cast<std::uintptr_t>(group->items) + base);

    for (index = 0; index < group->count; index++) {
        if (swap) {
            MotionSwapBytes32(&group->items[index].name, &group->items[index].name, 1);
            MotionSwapBytes32(&group->items[index].data, &group->items[index].data, 1);
            MotionSwapBytes32(&group->items[index].records, &group->items[index].records, 1);
        }
        group->items[index].name = reinterpret_cast<char *>(
            base + reinterpret_cast<std::uintptr_t>(group->items[index].name));
        group->items[index].data = reinterpret_cast<ResourceData *>(
            base + reinterpret_cast<std::uintptr_t>(group->items[index].data));

        FixDataHeader(group->items[index].data);

        if (group->items[index].records != 0) {
            group->items[index].records = reinterpret_cast<ResourceRecord *>(
                base + reinterpret_cast<std::uintptr_t>(group->items[index].records));
            if (swap) {
                SwapRecordChain(group->items[index].records);
            }
        }
    }
}

/* Loads one block of data as a group of a single item, named like the last component of the path
 * up to its first '.'. Returns the id of the item, or 0 when the data is not valid. */
unsigned short MotionResourceLoadItem(void *data, const char *path, void (*release)(void *),
                                      int assignId) {
    const char *separator = "/";
    const char *position;
    ResourceGroup *group;
    int size;
    const char *name;
    unsigned short id;

    if (!MotionResourceValidateData(static_cast<ResourceData *>(data))) {
        if (release != 0) {
            release(data);
        }
        return 0;
    }

    name = path;
    position = strstr(name, separator);
    while (position != 0) {
        name = position + std::strlen(separator);
        position = strstr(name, separator);
    }

    position = strstr(name, ".");
    if (position != 0) {
        size = position - name + 1;
    } else {
        size = std::strlen(name) + 1;
    }

    /* The original reserves four extra bytes when the name size is already aligned. */
    group = static_cast<ResourceGroup *>(
        MotionCalloc(1, size + (4 - size % 4) + sizeof(ResourceGroup) + sizeof(ResourceItem)));
    group->count = 1;
    group->ownsGroup = 1;
    group->release = release;
    /* On GameCube the item starts at 0x14 and the name at 0x20. */
    group->items = reinterpret_cast<ResourceItem *>(group + 1);
    group->items->name = reinterpret_cast<char *>(group->items + 1);
    group->items->data = static_cast<ResourceData *>(data);
    std::strncpy(group->items->name, name, size - 1);
    if (assignId) {
        group->firstId = 0;
    }

    id = MotionResourceRegisterGroup(group);
    if (id == 0) {
        if (release != 0) {
            release(data);
        }
        MotionFree(group);
    }
    return id;
}

#if defined(UINTPTR_MAX) && UINTPTR_MAX > UINT32_MAX
/* The .MTP header and item table contain 32-bit offsets. Keep the native pointers in a
 * separate allocation and pass the original image to the caller's release function. */
struct ExpandedResourceGroup {
    ResourceGroup group;
    void *image;
    void (*releaseImage)(void *);
};

static void ReleaseExpandedGroup(void *memory) {
    ExpandedResourceGroup *expanded = static_cast<ExpandedResourceGroup *>(memory);
    if (expanded->releaseImage != 0) {
        expanded->releaseImage(expanded->image);
    }
    MotionFree(expanded);
}

static ResourceGroup *ExpandGroupImage(void *image, void (*release)(void *)) {
    char *bytes = static_cast<char *>(image);
    ResourceGroup header = {};
    std::uint32_t tableOffset;

    /* The first eight bytes precede the release and next pointers in both layouts. */
    std::memcpy(&header, bytes, 8);
    std::memcpy(&tableOffset, bytes + 0x10, sizeof(tableOffset));
    const bool swap = NEEDS_BYTE_SWAP(header.byteOrderFlag);
    if (swap) {
        MotionSwapBytes16(&header.firstId, &header.firstId, 1);
        MotionSwapBytes16(&header.count, &header.count, 1);
        MotionSwapBytes32(&tableOffset, &tableOffset, 1);
    }

    ExpandedResourceGroup *expanded = static_cast<ExpandedResourceGroup *>(
        MotionCalloc(1, sizeof(ExpandedResourceGroup) + header.count * sizeof(ResourceItem)));
    if (expanded == 0) {
        return 0;
    }
    expanded->group = header;
    expanded->image = image;
    expanded->releaseImage = release;
    expanded->group.items = reinterpret_cast<ResourceItem *>(expanded + 1);

    const char *entry = bytes + tableOffset;
    for (int index = 0; index < header.count; index++) {
        std::uint32_t offsets[3]; /* name, data, optional record chain */
        if (swap) {
            MotionSwapBytes32(offsets, entry, 3);
        } else {
            std::memcpy(offsets, entry, sizeof(offsets));
        }
        entry += sizeof(offsets);

        ResourceItem &item = expanded->group.items[index];
        item.name = bytes + offsets[0];
        item.data = reinterpret_cast<ResourceData *>(bytes + offsets[1]);
        FixDataHeader(item.data);
        if (offsets[2] != 0) {
            item.records = reinterpret_cast<ResourceRecord *>(bytes + offsets[2]);
            if (swap) {
                SwapRecordChain(item.records);
            }
        }
    }
    return &expanded->group;
}
#endif

/* Loads a file image whose header is a group; returns the first id of the group, or 0. A true
 * assignId makes the group take the first free ids instead of the ones in the file. The image is
 * handed to its release function when the group cannot be listed. */
unsigned short MotionResourceLoadGroup(void *image, void (*release)(void *), int assignId) {
    ResourceGroup *group = static_cast<ResourceGroup *>(image);
    unsigned short id;

    if (group == 0) {
        return 0;
    }

#if defined(UINTPTR_MAX) && UINTPTR_MAX > UINT32_MAX
    group = ExpandGroupImage(image, release);
    if (group == 0) {
        if (release != 0) {
            release(image);
        }
        return 0;
    }
    /* Registration failure and normal unloading must release the same allocation. */
    image = group;
    release = ReleaseExpandedGroup;
#else
    MotionResourceRelocateGroup(group);
#endif
    group->release = release;
    if (assignId) {
        group->firstId = 0;
    }

    id = MotionResourceRegisterGroup(group);
    if (id == 0 && release != 0) {
        release(image);
    }
    return id;
}

/* Unloads the group whose first id is the given one: unlists it, releases the ARAM block and frees
 * the copies of a group with copies (forgetting the current ids in its range), and hands the group
 * to its release function (the data of its item when MotionResourceLoadItem allocated the group,
 * otherwise the group itself). */
void MotionResourceUnloadGroup(unsigned short id) {
    ResourceGroup *group;
    ResourceGroup *previous;

    if (s_groupHead == 0) {
        return;
    }
    for (group = s_groupHead, previous = 0; group != 0; previous = group, group = group->next) {
        void (*release)(void *);

        if (group->firstId != id) {
            continue;
        }

        if (previous != 0) {
            previous->next = group->next;
        } else {
            s_groupHead = group->next;
        }
        release = group->release;

        if (group->hasInstances) {
            AramResourceGroup *aram = reinterpret_cast<AramResourceGroup *>(group);
            ResourceInstance *instance = aram->instances;

            MotionAramFree(aram->aramAddress);
            while (instance != 0) {
                ResourceInstance *next = instance->next;

                MotionFree(instance);
                instance = next;
            }
            if (s_queryMotionId >= group->firstId &&
                s_queryMotionId < group->firstId + group->count) {
                s_queryMotionId = 0;
            }
            if (s_enumeratedMotionId >= group->firstId &&
                s_enumeratedMotionId < group->firstId + group->count) {
                s_enumeratedMotionId = 0;
            }
            if (lbl_805F13BC >= group->firstId && lbl_805F13BC < group->firstId + group->count) {
                lbl_805F13BC = 0;
            }
            if (lbl_805F13BE >= group->firstId && lbl_805F13BE < group->firstId + group->count) {
                lbl_805F13BE = 0;
            }
        }

        if (group->ownsGroup) {
            if (release != 0) {
                release(group->items->data);
            }
            MotionFree(group);
        } else if (release != 0) {
            release(group);
        }
        return;
    }
}

/* Returns the data of an id's item, or 0. */
ResourceData *MotionResourceGetData(unsigned short id) {
    ResourceItem *item = FindItem(id);

    if (item != 0) {
        return item->data;
    }
    return 0;
}

/* Returns a copy of the name of an id's item in a buffer that the next call overwrites. It makes,
 * or adds a reference to, the copy of an item in ARAM and does not drop it. */
const char *MotionResourceGetName(unsigned short id) {
    static char nameBuffer[256];

    const char *name = 0;
    ResourceItem *item;

    MotionResourceAcquireInstance(id);
    item = FindItem(id);
    if (item != 0) {
        name = item->name;
    }
    if (name != 0) {
        std::strcpy(nameBuffer, name);
        name = nameBuffer;
    }
    return name;
}

/* Returns the id of the item with the given name, or 0. */
unsigned short MotionResourceFindIdByName(const char *name) {
    int index;
    ResourceGroup *group;

    if (name == 0) {
        return 0;
    }
    if (s_groupHead == 0) {
        return 0;
    }
    for (group = s_groupHead; group != 0; group = group->next) {
        for (index = 0; index < group->count; index++) {
            if (group->hasInstances) {
                if (std::strcmp(name, MotionResourceGetName(group->firstId + index)) == 0) {
                    return index + group->firstId;
                }
            } else {
                if (std::strcmp(name, group->items[index].name) == 0) {
                    return index + group->firstId;
                }
            }
        }
    }
    return 0;
}

/* Sets the start and current frames from the value at 0x10 and the end frame from 0x12.
 * Leaves the speed unchanged and returns whether the item has data. */
int MotionResourceGetRange(MotionRange *range, unsigned short id) {
    ResourceData *data;
    int found = 0;

    MotionResourceAcquireInstance(id);
    data = MotionResourceGetData(id);
    if (data != 0) {
        found = 1;
        range->startFrame = range->currentFrame = data->unknown10;
        range->endFrame = data->unknown12;
    }
    ReleaseInstance(id);
    return found;
}

/* Steps through the blocks of an item's data: with an id it returns the first block, with 0 the one
 * that follows the block returned last. Returns 0 at the end. */
ResourceBlock *MotionResourceNextBlock(unsigned short id) {
    static ResourceBlock *currentBlock = 0;

    if (id != 0) {
        ResourceItem *item = FindItem(id);

        if (item != 0) {
            currentBlock = &item->data->firstBlock;
        } else {
            currentBlock = 0;
        }
    } else if (currentBlock != 0) {
        if (currentBlock->hasNext) {
            currentBlock = reinterpret_cast<ResourceBlock *>(
                reinterpret_cast<char *>(currentBlock) + currentBlock->size);
        } else {
            currentBlock = 0;
        }
    }
    return currentBlock;
}

/* Returns the entry id of the data of an id's item (0 for an id without an item). */
unsigned int MotionResourceGetEntryId(unsigned short id) {
    ResourceData *data;
    unsigned int entryId = 0;

    MotionResourceAcquireInstance(id);
    data = MotionResourceGetData(id);
    if (data != 0) {
        entryId = data->entryId;
    }
    ReleaseInstance(id);
    return entryId;
}

static inline void WindowBounds(const ResourceWindowRecord *window, const MotionRange &itemRange,
                                float &start, float &end) {
    if (window->startFrame < 0.0f) {
        start = itemRange.startFrame;
    } else {
        start = window->startFrame;
    }
    if (window->endFrame < 0.0f) {
        end = itemRange.endFrame;
    } else {
        end = window->endFrame;
    }
}

/* Like MotionResourceNextEvent, with a separate cursor and an event ID filter. Copy the next
 * matching record's payload when both the payload and destination exist. */
int MotionResourceFindEvent(unsigned short motionId, unsigned short eventId,
                            const MotionRange *range, void *destination, int stopped) {
    static ResourceRecord *nextRecord;
    static MotionRange itemRange;

    ResourceRecord *record;
    int found = 0;

    s_lastRecord = 0;
    if (motionId != 0) {
        ResourceItem *item;

        nextRecord = 0;
        MotionResourceAcquireInstance(motionId);
        item = FindItem(motionId);
        if (item != 0) {
            MotionResourceGetRange(&itemRange, motionId);
            nextRecord = item->records;
            ReleaseInstance(s_queryMotionId);
            s_queryMotionId = motionId;
        }
    }
    if (nextRecord == 0) {
        return 0;
    }

    record = nextRecord;
    while (static_cast<short>(record->size) != -1) {
        if (record->flags == eventId) {
            if (eventId & 0x8000) {
                const ResourceWindowRecord *window =
                    reinterpret_cast<const ResourceWindowRecord *>(record);
                if (range == 0) {
                    break;
                }
                float start;
                float end;
                WindowBounds(window, itemRange, start, end);
                if (range->currentFrame >= start && range->currentFrame <= end) {
                    if (record->size != sizeof(ResourceWindowRecord) && destination != 0) {
                        std::memcpy(destination,
                                    reinterpret_cast<char *>(nextRecord) +
                                        sizeof(ResourceWindowRecord),
                                    record->size - sizeof(ResourceWindowRecord));
                    }
                    s_lastRecord = nextRecord;
                    found = 1;
                    AdvanceRecord(nextRecord, record->size);
                    break;
                }
            } else if (eventId & 0x4000) {
                const ResourceFrameRecord *frameRecord =
                    reinterpret_cast<const ResourceFrameRecord *>(record);
                int hit;

                if (range == 0) {
                    break;
                }
                hit = 0;
                if (fn_8000A980(range->speed) <= 0.0f) {
                    if (stopped &&
                        fn_8000A980(range->currentFrame - frameRecord->frame) < 0.0001f) {
                        hit = 1;
                    }
                } else if (range->speed > 0.0f) {
                    if (range->speed >= range->endFrame - range->startFrame) {
                        if (range->startFrame <= frameRecord->frame &&
                            range->endFrame >= frameRecord->frame) {
                            hit = 1;
                        }
                    } else {
                        float previous = range->currentFrame - range->speed;

                        if (previous < range->startFrame) {
                            if (range->startFrame <= frameRecord->frame &&
                                range->currentFrame >= frameRecord->frame) {
                                hit = 1;
                            } else {
                                float wrapped = range->endFrame - (range->startFrame - previous);

                                if (wrapped < frameRecord->frame &&
                                    range->endFrame >= frameRecord->frame) {
                                    hit = 1;
                                }
                            }
                        } else if (previous < frameRecord->frame &&
                                   range->currentFrame >= frameRecord->frame) {
                            hit = 1;
                        }
                    }
                } else {
                    if (range->speed <= range->startFrame - range->endFrame) {
                        if (range->startFrame <= frameRecord->frame &&
                            range->endFrame >= frameRecord->frame) {
                            hit = 1;
                        }
                    } else {
                        float previous = range->currentFrame - range->speed;

                        if (previous > range->endFrame) {
                            if (range->currentFrame <= frameRecord->frame &&
                                range->endFrame >= frameRecord->frame) {
                                hit = 1;
                            } else {
                                float wrapped = range->startFrame + (previous - range->endFrame);

                                if (range->startFrame <= frameRecord->frame &&
                                    wrapped > frameRecord->frame) {
                                    hit = 1;
                                }
                            }
                        } else if (range->currentFrame <= frameRecord->frame &&
                                   previous > frameRecord->frame) {
                            hit = 1;
                        }
                    }
                }
                if (hit) {
                    if (record->size != sizeof(ResourceFrameRecord) && destination != 0) {
                        std::memcpy(destination,
                                    reinterpret_cast<char *>(nextRecord) +
                                        sizeof(ResourceFrameRecord),
                                    record->size - sizeof(ResourceFrameRecord));
                    }
                    s_lastRecord = nextRecord;
                    found = 1;
                    AdvanceRecord(nextRecord, record->size);
                    break;
                }
            } else {
                if (record->size != sizeof(ResourceRecord) && destination != 0) {
                    std::memcpy(destination,
                                reinterpret_cast<char *>(nextRecord) + sizeof(ResourceRecord),
                                record->size - sizeof(ResourceRecord));
                }
                s_lastRecord = nextRecord;
                found = 1;
                AdvanceRecord(nextRecord, record->size);
                break;
            }
        }
        AdvanceRecord(nextRecord, record->size);
        record = nextRecord;
    }

    if (!found) {
        nextRecord = 0;
        ReleaseInstance(s_queryMotionId);
        s_queryMotionId = 0;
    }
    return found;
}

/* Steps through the records of a motion's item (behaviour inferred): with a motion id it starts at
 * the first record, with 0 it goes on after the record returned last, storing the flags of each
 * record it reaches in eventId. Returns 1 at the next record that applies to the range, with its
 * payload (0 when it has none) in payload. A window record applies while the current frame lies in
 * its window, a frame record when the range passed its frame (or, with a zero speed after a stop,
 * when the current frame lies within 0.0001 of it), any other record always. Returns 0 at the end
 * of the chain, or at a window or frame record when there is no range; it then forgets its
 * position and drops the copy of the item. */
int MotionResourceNextEvent(unsigned short motionId, unsigned short *eventId,
                            const MotionRange *range, void **payload, int stopped) {
    static ResourceRecord *nextRecord;
    static MotionRange itemRange;

    ResourceRecord *record;
    int found = 0;

    s_lastRecord = 0;
    if (motionId != 0) {
        ResourceItem *item;

        nextRecord = 0;
        MotionResourceAcquireInstance(motionId);
        item = FindItem(motionId);
        if (item != 0) {
            MotionResourceGetRange(&itemRange, motionId);
            nextRecord = item->records;
            ReleaseInstance(s_enumeratedMotionId);
            s_enumeratedMotionId = motionId;
        }
    }
    if (nextRecord == 0) {
        return 0;
    }

    record = nextRecord;
    while (static_cast<short>(record->size) != -1) {
        *eventId = record->flags;
        if (*eventId & 0x8000) {
            const ResourceWindowRecord *window =
                reinterpret_cast<const ResourceWindowRecord *>(record);
            if (range == 0) {
                break;
            }
            float start;
            float end;
            WindowBounds(window, itemRange, start, end);
            if (range->currentFrame >= start && range->currentFrame <= end) {
                *payload = 0;
                if (record->size != sizeof(ResourceWindowRecord)) {
                    *payload = reinterpret_cast<char *>(nextRecord) + sizeof(ResourceWindowRecord);
                }
                s_lastRecord = nextRecord;
                found = 1;
                AdvanceRecord(nextRecord, record->size);
                break;
            }
        } else if (*eventId & 0x4000) {
            const ResourceFrameRecord *frameRecord =
                reinterpret_cast<const ResourceFrameRecord *>(record);
            int hit;

            if (range == 0) {
                break;
            }
            hit = 0;
            if (fn_8000A980(range->speed) <= 0.0f) {
                if (stopped && fn_8000A980(range->currentFrame - frameRecord->frame) < 0.0001f) {
                    hit = 1;
                }
            } else if (range->speed > 0.0f) {
                if (range->speed >= range->endFrame - range->startFrame) {
                    if (range->startFrame <= frameRecord->frame &&
                        range->endFrame >= frameRecord->frame) {
                        hit = 1;
                    }
                } else {
                    float previous = range->currentFrame - range->speed;

                    if (previous < range->startFrame) {
                        if (range->startFrame <= frameRecord->frame &&
                            range->currentFrame >= frameRecord->frame) {
                            hit = 1;
                        } else {
                            float wrapped = range->endFrame - (range->startFrame - previous);

                            if (wrapped < frameRecord->frame &&
                                range->endFrame >= frameRecord->frame) {
                                hit = 1;
                            }
                        }
                    } else if (previous < frameRecord->frame &&
                               range->currentFrame >= frameRecord->frame) {
                        hit = 1;
                    }
                }
            } else {
                if (range->speed <= range->startFrame - range->endFrame) {
                    if (range->startFrame <= frameRecord->frame &&
                        range->endFrame >= frameRecord->frame) {
                        hit = 1;
                    }
                } else {
                    float previous = range->currentFrame - range->speed;

                    if (previous > range->endFrame) {
                        if (range->currentFrame <= frameRecord->frame &&
                            range->endFrame >= frameRecord->frame) {
                            hit = 1;
                        } else {
                            float wrapped = range->startFrame + (previous - range->endFrame);

                            if (range->startFrame <= frameRecord->frame &&
                                wrapped > frameRecord->frame) {
                                hit = 1;
                            }
                        }
                    } else if (range->currentFrame <= frameRecord->frame &&
                               previous > frameRecord->frame) {
                        hit = 1;
                    }
                }
            }
            if (hit) {
                *payload = 0;
                if (record->size != sizeof(ResourceFrameRecord)) {
                    *payload = reinterpret_cast<char *>(nextRecord) + sizeof(ResourceFrameRecord);
                }
                s_lastRecord = nextRecord;
                found = 1;
                AdvanceRecord(nextRecord, record->size);
                break;
            }
        } else {
            *payload = 0;
            if (record->size != sizeof(ResourceRecord)) {
                *payload = reinterpret_cast<char *>(nextRecord) + sizeof(ResourceRecord);
            }
            s_lastRecord = nextRecord;
            found = 1;
            AdvanceRecord(nextRecord, record->size);
            break;
        }
        AdvanceRecord(nextRecord, record->size);
        record = nextRecord;
    }

    if (!found) {
        nextRecord = 0;
        ReleaseInstance(s_enumeratedMotionId);
        s_enumeratedMotionId = 0;
    }
    return found;
}

/* Frees the copies of every group and forgets the current ids that lie in a group with copies. */
void MotionResourceReleaseAllInstances(void) {
    ResourceGroup *group;

    for (group = s_groupHead; group != 0; group = group->next) {
        ResourceInstance *instance;

        if (!group->hasInstances) {
            continue;
        }
        AramResourceGroup *aram = reinterpret_cast<AramResourceGroup *>(group);
        for (instance = aram->instances; instance != 0;) {
            ResourceInstance *next = instance->next;

            MotionFree(instance);
            instance = next;
        }
        aram->instances = 0;

        if (s_queryMotionId >= group->firstId && s_queryMotionId < group->firstId + group->count) {
            s_queryMotionId = 0;
        }
        if (s_enumeratedMotionId >= group->firstId &&
            s_enumeratedMotionId < group->firstId + group->count) {
            s_enumeratedMotionId = 0;
        }
        if (lbl_805F13BC >= group->firstId && lbl_805F13BC < group->firstId + group->count) {
            lbl_805F13BC = 0;
        }
        if (lbl_805F13BE >= group->firstId && lbl_805F13BE < group->firstId + group->count) {
            lbl_805F13BE = 0;
        }
    }
}
