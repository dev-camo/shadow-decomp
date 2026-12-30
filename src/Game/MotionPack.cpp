/* The packs of motions (the original file name is unknown; the names are inferred). The loaded
 * packs form a list, in which their motions have consecutive ids.
 *
 * On the GameCube a loaded pack moves to ARAM. Main memory keeps a list of the addresses, and who
 * needs a motion gets a copy of it, which all its users share. In the North American Xbox release
 * the packs stay in main memory. It has the functions of this file that are not about ARAM
 * (0x3773B0 to 0x378D40), without the lines for the copies, and their structure follows it. */
#include <cmath>
#include <cstdint>
#include <cstring>
#include <dolphin/ar.h>

#include "Game/Bone.h"
#include "Game/MotionAram.h"
#include "Game/MotionByteOrder.h"
#include "Game/MotionMemory.h"
#include "Game/MotionPack.h"

static MotionPack *s_motionPacks;
static MotionEventRecord *s_lastEvent;
/* The motions whose events the four functions go through. A function holds the copy of its motion
 * until it gets another motion or a search of the list finds nothing (without a list there is no
 * search). MotionNextEventFrames gives its copy back after a find instead, see the note there. */
static unsigned short s_findEventMotionId;
static unsigned short s_nextEventMotionId;
static unsigned short s_findEventFramesMotionId;
static unsigned short s_nextEventFramesMotionId;

/* What lies size bytes behind an event or a curve. */
#define EVENT_BEHIND(event, size)                                                                  \
    reinterpret_cast<MotionEventRecord *>(reinterpret_cast<char *>(event) + (size))
#define CURVE_BEHIND(curve, size)                                                                  \
    reinterpret_cast<MotionCurve *>(reinterpret_cast<char *>(curve) + (size))

/* The size of an event without data. */
#define EVENT_SIZE sizeof(MotionEventRecord)
#define FRAME_EVENT_SIZE (sizeof(MotionEventRecord) + sizeof(float))
#define WINDOW_EVENT_SIZE (sizeof(MotionEventRecord) + 2 * sizeof(float))

/* A transfer starts at a block of ARAM and covers whole blocks. These two helpers are ours: the
 * functions of the Xbox release have no such code. */
static inline void AlignTransferStart(char *&address) {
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

/* Returns the parts of a motion, those of its copy for a motion in ARAM, or 0. */
static MotionPackEntry *FindEntry(unsigned short id) {
    MotionPack *pack;
    int index;

    if (s_motionPacks == 0) {
        return 0;
    }
    pack = s_motionPacks;
    while (pack != 0) {
        index = pack->firstId;
        if (index <= id && index + pack->count > id) {
            index = id - index;
            if (pack->inAram) {
                MotionAramPack *aramPack = reinterpret_cast<MotionAramPack *>(pack);
                MotionCopy *copy;

                for (copy = aramPack->copies; copy != 0; copy = copy->next) {
                    if (copy->id == id) {
                        return &copy->entry;
                    }
                }
                return 0;
            }
            return &pack->entries[index];
        }
        pack = pack->next;
    }
    return 0;
}

/* Brings the numbers of a motion in the other byte order into ours. Returns 0 for a version below
 * 3. */
static int FixByteOrder(MotionData *data) {
    MotionCurve *curve;
    int keyBytes;

    if (data->version >= 3) {
        if (NEEDS_BYTE_SWAP(data->byteOrderFlag)) {
            MotionSwapBytes32(&data->boneId, &data->boneId, 1);
            MotionSwapBytes32(&data->size, &data->size, 1);
            MotionSwapBytes16(&data->startFrame, &data->startFrame, 1);
            MotionSwapBytes16(&data->endFrame, &data->endFrame, 1);

            curve = &data->firstCurve;
            while (curve != 0) {
                MotionSwapBytes32(&curve->size, &curve->size, 1);
                MotionSwapBytes16(&curve->keyCount, &curve->keyCount, 1);
                keyBytes = curve->size - sizeof(MotionCurve);
                /* Bit 0x1 stands for keys of 16-bit values. */
                if (data->flags & 1) {
                    MotionSwapBytes16(curve + 1, curve + 1, keyBytes / 2);
                } else {
                    MotionSwapBytes32(curve + 1, curve + 1, keyBytes / 4);
                }
                if (curve->hasNext) {
                    curve = CURVE_BEHIND(curve, curve->size);
                } else {
                    curve = 0;
                }
            }
        }
        return 1;
    }
    return 0;
}

static int MotionValidateData(MotionData *data) {
    int valid = 1;

    if (!FixByteOrder(data)) {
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

/* Moves a pack to ARAM and puts a MotionAramPack in its place in the list. Without room the pack
 * stays where it is. */
static MotionPack *MotionMovePackToAram(MotionPack *pack) {
    unsigned int dataOffset;
    MotionAramPack *aramPack;
    MotionAramEntry *aramEntries;
    MotionPack *other;
    void (*release)(void *);
    int index;

    aramPack = static_cast<MotionAramPack *>(
        MotionCalloc(1, pack->count * sizeof(MotionAramEntry) + sizeof(MotionAramPack)));
    if (aramPack == 0) {
        return pack;
    }
    aramEntries = reinterpret_cast<MotionAramEntry *>(aramPack + 1);

    if (pack->ownsHeader) {
        /* The name and the data of a single motion are two allocations and take two transfers. */
        char *nameStart;
        char *dataStart;
        int nameBytes;
        int dataBytes;

        //! @bug The new header is not freed here. No pack of this kind has another count, though.
        if (pack->count != 1) {
            return pack;
        }
        nameStart = pack->entries->name;
        AlignTransferStart(nameStart);
        aramEntries->nameSize = std::strlen(pack->entries->name) + 1;
        aramEntries->nameAddress = pack->entries->name - nameStart;
        nameBytes = pack->entries->name + aramEntries->nameSize - nameStart;
        AlignTransferSize(nameBytes);

        dataStart = reinterpret_cast<char *>(pack->entries->data);
        AlignTransferStart(dataStart);
        aramEntries->dataSize = pack->entries->data->size;
        dataOffset = nameBytes;
        aramEntries->dataAddress =
            dataOffset + (reinterpret_cast<char *>(pack->entries->data) - dataStart);
        dataBytes =
            reinterpret_cast<char *>(pack->entries->data) + aramEntries->dataSize - dataStart;
        AlignTransferSize(dataBytes);

        aramPack->address = MotionAramAlloc(nameBytes + dataBytes);
        if (aramPack->address == 0) {
            MotionFree(aramPack);
            return pack;
        }
        MotionAramWrite(aramPack->address, nameStart, dataOffset);
        MotionAramWrite(aramPack->address + dataOffset, dataStart, dataBytes);
    } else {
        /* A file is one allocation. The first name lies in front of all other parts, and the end of
         * the last part is the end of the transfer. */
        char *start = pack->entries[0].name;
        std::uintptr_t end;
        int bytes;

        AlignTransferStart(start);
        for (index = 0, end = 0; index < pack->count; index++) {
            if (pack->entries[index].name != 0) {
                aramEntries[index].nameSize = std::strlen(pack->entries[index].name) + 1;
                aramEntries[index].nameAddress = pack->entries[index].name - start;
                if (end < reinterpret_cast<std::uintptr_t>(pack->entries[index].name) +
                              aramEntries[index].nameSize) {
                    end = reinterpret_cast<std::uintptr_t>(pack->entries[index].name) +
                          aramEntries[index].nameSize;
                }
            }
            if (pack->entries[index].data != 0) {
                aramEntries[index].dataSize = pack->entries[index].data->size;
                aramEntries[index].dataAddress =
                    reinterpret_cast<char *>(pack->entries[index].data) - start;
                if (end < reinterpret_cast<std::uintptr_t>(pack->entries[index].data) +
                              aramEntries[index].dataSize) {
                    end = reinterpret_cast<std::uintptr_t>(pack->entries[index].data) +
                          aramEntries[index].dataSize;
                }
            }
            if (pack->entries[index].events != 0) {
                MotionEventRecord *event = pack->entries[index].events;

                aramEntries[index].eventsSize = EVENT_SIZE;
                while (static_cast<short>(event->size) != -1) {
                    aramEntries[index].eventsSize += event->size;
                    event = EVENT_BEHIND(event, event->size);
                }
                aramEntries[index].eventsAddress =
                    reinterpret_cast<char *>(pack->entries[index].events) - start;
                if (end < reinterpret_cast<std::uintptr_t>(pack->entries[index].events) +
                              aramEntries[index].eventsSize) {
                    end = reinterpret_cast<std::uintptr_t>(pack->entries[index].events) +
                          aramEntries[index].eventsSize;
                }
            }
        }

        bytes = end - reinterpret_cast<std::uintptr_t>(start);
        AlignTransferSize(bytes);
        aramPack->address = MotionAramAlloc(bytes);
        if (aramPack->address == 0) {
            MotionFree(aramPack);
            return pack;
        }
        MotionAramWrite(aramPack->address, start, bytes);
    }

    aramPack->header = *pack;
    aramPack->header.entries = 0;
    aramPack->header.inAram = 1;
    aramPack->header.ownsHeader = 0;
    aramPack->header.release = MotionFree;

    /* So far the addresses count from the start of the transfer. */
    for (index = 0; index < aramPack->header.count; index++) {
        aramEntries[index].nameAddress = aramPack->address + aramEntries[index].nameAddress;
        aramEntries[index].dataAddress = aramPack->address + aramEntries[index].dataAddress;
        if (aramEntries[index].eventsAddress != 0) {
            aramEntries[index].eventsAddress = aramPack->address + aramEntries[index].eventsAddress;
        }
    }

    for (other = s_motionPacks; other != 0; other = other->next) {
        if (other->next == pack) {
            other->next = &aramPack->header;
            break;
        }
    }
    if (s_motionPacks == pack) {
        s_motionPacks = &aramPack->header;
    }

    release = pack->release;
    if (pack->ownsHeader) {
        if (release != 0) {
            release(pack->entries->data);
        }
        MotionFree(pack);
    } else if (release != 0) {
        release(pack);
    }
    return &aramPack->header;
}

void MotionAcquireCopy(unsigned short id) {
    unsigned int eventsOffset;
    MotionPack *pack = s_motionPacks;

    if (id == 0) {
        return;
    }
    for (; pack != 0; pack = pack->next) {
        if (pack->firstId > id || id >= pack->firstId + pack->count) {
            continue;
        }

        if (!pack->inAram) {
            return;
        }

        MotionAramPack *aramPack = reinterpret_cast<MotionAramPack *>(pack);
        MotionCopy *previous = 0;
        const MotionAramEntry *entries = reinterpret_cast<const MotionAramEntry *>(aramPack + 1);
        MotionCopy *copy = aramPack->copies;
        for (; copy != 0; copy = copy->next) {
            if (copy->id == id) {
                copy->referenceCount++;
                return;
            }
            previous = copy;
        }

        const MotionAramEntry *entry = entries + (id - pack->firstId);

        /* Each transfer starts at the block that the part starts in, and the part keeps its place
         * in the block. */
        const unsigned int nameOffset = entry->nameAddress % ARQ_DMA_ALIGNMENT;
        int nameSize = static_cast<int>(nameOffset) + entry->nameSize;
        const unsigned int dataOffset = entry->dataAddress % ARQ_DMA_ALIGNMENT;
        int dataSize = static_cast<int>(dataOffset) + entry->dataSize;

        /* Matching workaround: the address of the events is taken modulo the size of a block in two
         * steps. A single expression loses the branch at +0xC0. Revisit if the original's way to
         * handle a motion without events becomes known. */
        if (entry->eventsAddress != 0) {
            eventsOffset = entry->eventsAddress;
            eventsOffset %= ARQ_DMA_ALIGNMENT;
        } else {
            eventsOffset = 0;
        }
        int eventsSize =
            entry->eventsSize != 0 ? static_cast<int>(eventsOffset) + entry->eventsSize : 0;
        AlignTransferSize(nameSize);
        AlignTransferSize(dataSize);
        AlignTransferSize(eventsSize);

        /* One more block, as the first transfer starts at the next block behind the header. */
        copy = static_cast<MotionCopy *>(MotionCalloc(1, sizeof(MotionCopy) + ARQ_DMA_ALIGNMENT +
                                                             nameSize + dataSize + eventsSize));
        if (copy == 0) {
            return;
        }
        copy->referenceCount = 1;
        copy->id = id;

        char *part;
        char *nameStart = reinterpret_cast<char *>(copy + 1);
        const std::uintptr_t excess =
            reinterpret_cast<std::uintptr_t>(nameStart) % ARQ_DMA_ALIGNMENT;
        if (excess != 0) {
            nameStart += ARQ_DMA_ALIGNMENT - excess;
        }
        MotionAramRead(nameStart, entry->nameAddress - nameOffset, nameSize);
        copy->entry.name = nameStart + nameOffset;

        part = nameStart + nameSize;
        MotionAramRead(part, entry->dataAddress - dataOffset, dataSize);
        copy->entry.data = reinterpret_cast<MotionData *>(part + dataOffset);

        unsigned int eventsAddress = entry->eventsAddress;
        if (eventsAddress != 0) {
            part += dataSize;
            eventsAddress -= eventsOffset;
            MotionAramRead(part, eventsAddress, eventsSize);
            copy->entry.events = reinterpret_cast<MotionEventRecord *>(part + eventsOffset);
        }

        if (previous != 0) {
            previous->next = copy;
        } else {
            aramPack->copies = copy;
        }
        return;
    }
}

void MotionReleaseCopy(unsigned short id) {
    MotionPack *pack = s_motionPacks;

    if (id == 0) {
        return;
    }
    for (; pack != 0; pack = pack->next) {
        if (pack->firstId <= id && id < pack->firstId + pack->count) {
            MotionCopy *copy;
            MotionCopy *previous;

            if (!pack->inAram) {
                return;
            }
            MotionAramPack *aramPack = reinterpret_cast<MotionAramPack *>(pack);
            previous = 0;
            for (copy = aramPack->copies; copy != 0; copy = copy->next) {
                if (copy->id == id) {
                    if (--copy->referenceCount == 0) {
                        if (previous != 0) {
                            previous->next = copy->next;
                        } else {
                            aramPack->copies = copy->next;
                        }
                        MotionFree(copy);
                    }
                    return;
                }
                previous = copy;
            }
            return;
        }
    }
}

/* Puts a pack into the list and looks up the bones of its motions by their name. Returns its first
 * id, or 0 if it is in the list already or its ids are taken. A pack with the first id 0 gets the
 * first free ids. */
static unsigned short MotionRegisterPack(MotionPack *pack) {
    int index;
    MotionPack *last;
    MotionPack *other;
    unsigned short firstId;
    unsigned short end;

    if (s_motionPacks != 0) {
        last = s_motionPacks;
        while (last != 0) {
            if (last == pack) {
                return 0;
            }
            last = last->next;
        }
    }

    if (pack->firstId != 0) {
        if (s_motionPacks != 0) {
            other = s_motionPacks;
            last = other;
            while (other != 0) {
                last = other;
                if (last->firstId > pack->firstId && last->firstId - pack->count < pack->firstId) {
                    return 0;
                }
                if (last->firstId < pack->firstId && last->firstId + last->count > pack->firstId) {
                    return 0;
                }
                other = last->next;
            }
            last->next = pack;
        } else {
            s_motionPacks = pack;
        }
    } else {
        if (s_motionPacks != 0) {
            for (index = 1, end = 0;; index++) {
                last = s_motionPacks;
                while (last != 0) {
                    firstId = last->firstId;
                    if (firstId <= index && firstId + last->count > index) {
                        end = firstId + last->count - 1;
                        index = end;
                        break;
                    }
                    last = last->next;
                }
                if (last == 0 && index - end >= pack->count) {
                    pack->firstId = end + 1;
                    break;
                }
                if (index == 0xFFFF) {
                    return 0;
                }
            }
            last = s_motionPacks;
            while (last->next != 0) {
                last = last->next;
            }
            last->next = pack;
        } else {
            pack->firstId = 1;
            s_motionPacks = pack;
        }
    }

    for (index = 0; index < pack->count; index++) {
        unsigned int id = BoneFindIdByName(pack->entries[index].data->boneName);

        pack->entries[index].data->boneId = id;
    }
    return MotionMovePackToAram(pack)->firstId;
}

/* Brings the events of a motion in the other byte order into ours. */
static void FixEventByteOrder(MotionEventRecord *events) {
    MotionEventRecord *event = events;

    //! @bug The frames are floats, but the function takes them for half-words and exchanges only
    //! the bytes of the first two (one for a single frame).
    MotionSwapBytes16(event, event, 2);
    while (static_cast<short>(event->size) != -1) {
        if (event->id & MOTION_EVENT_KIND_WINDOW) {
            MotionSwapBytes16(event + 1, event + 1, 2);
        } else if (event->id & MOTION_EVENT_KIND_FRAME) {
            MotionSwapBytes16(event + 1, event + 1, 1);
        }
        event = EVENT_BEHIND(event, event->size);
        MotionSwapBytes16(event, event, 2);
    }
}

/* Turns the offsets of a pack, which count from its start, into pointers, after it has brought the
 * file into our byte order. */
static void MotionRelocatePack(MotionPack *pack) {
    int index;
    int swap = 0;

    if (NEEDS_BYTE_SWAP(pack->byteOrderFlag)) {
        swap = 1;
        MotionSwapBytes16(&pack->firstId, &pack->firstId, 1);
        MotionSwapBytes16(&pack->count, &pack->count, 1);
        MotionSwapBytes32(&pack->entries, &pack->entries, 1);
    }

    pack->entries = reinterpret_cast<MotionPackEntry *>(
        reinterpret_cast<std::uintptr_t>(pack->entries) + reinterpret_cast<std::uintptr_t>(pack));
    for (index = 0; index < pack->count; index++) {
        if (swap) {
            MotionSwapBytes32(&pack->entries[index].name, &pack->entries[index].name, 1);
            MotionSwapBytes32(&pack->entries[index].data, &pack->entries[index].data, 1);
            MotionSwapBytes32(&pack->entries[index].events, &pack->entries[index].events, 1);
        }
        pack->entries[index].name =
            reinterpret_cast<char *>(reinterpret_cast<std::uintptr_t>(pack->entries[index].name) +
                                     reinterpret_cast<std::uintptr_t>(pack));
        pack->entries[index].data = reinterpret_cast<MotionData *>(
            reinterpret_cast<std::uintptr_t>(pack->entries[index].data) +
            reinterpret_cast<std::uintptr_t>(pack));
        FixByteOrder(pack->entries[index].data);
        if (pack->entries[index].events != 0) {
            pack->entries[index].events = reinterpret_cast<MotionEventRecord *>(
                reinterpret_cast<std::uintptr_t>(pack->entries[index].events) +
                reinterpret_cast<std::uintptr_t>(pack));
            if (swap) {
                FixEventByteOrder(pack->entries[index].events);
            }
        }
    }
}

unsigned short MotionLoadData(void *data, const char *path, void (*release)(void *), int assignId) {
    const char *separator = "/";
    const char *position;
    MotionPack *pack;
    int size;
    int alignedSize;
    const char *name;
    unsigned short id;

    if (!MotionValidateData(static_cast<MotionData *>(data))) {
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

    /* A size that is a multiple of 4 already gets four bytes more. */
    alignedSize = size + (4 - size % 4);
    pack = static_cast<MotionPack *>(
        MotionCalloc(1, alignedSize + sizeof(MotionPack) + sizeof(MotionPackEntry)));
    pack->count = 1;
    pack->ownsHeader = 1;
    pack->release = release;
    pack->entries = reinterpret_cast<MotionPackEntry *>(pack + 1);
    pack->entries->name = reinterpret_cast<char *>(pack->entries + 1);
    pack->entries->data = static_cast<MotionData *>(data);
    std::strncpy(pack->entries->name, name, size - 1);
    if (assignId) {
        pack->firstId = 0;
    }

    id = MotionRegisterPack(pack);
    if (id == 0) {
        if (release != 0) {
            release(data);
        }
        MotionFree(pack);
    }
    return id;
}

unsigned short MotionLoadPack(void *file, void (*release)(void *), int assignId) {
    MotionPack *pack = static_cast<MotionPack *>(file);
    unsigned short id;

    if (pack == 0) {
        return 0;
    }

    MotionRelocatePack(pack);
    pack->release = release;
    if (assignId) {
        pack->firstId = 0;
    }

    id = MotionRegisterPack(pack);
    if (id == 0 && release != 0) {
        release(file);
    }
    return id;
}

void MotionUnload(unsigned short id) {
    MotionPack *pack;
    MotionPack *previous;
    void (*release)(void *);

    if (s_motionPacks == 0) {
        return;
    }
    pack = s_motionPacks;
    previous = 0;
    while (pack != 0) {
        if (pack->firstId == id) {
            if (previous != 0) {
                previous->next = pack->next;
            } else {
                s_motionPacks = pack->next;
            }
            release = pack->release;

            if (pack->inAram) {
                MotionAramPack *aramPack = reinterpret_cast<MotionAramPack *>(pack);
                MotionCopy *copy = aramPack->copies;

                MotionAramFree(aramPack->address);
                while (copy != 0) {
                    MotionCopy *next = copy->next;

                    MotionFree(copy);
                    copy = next;
                }
                if (s_findEventMotionId >= pack->firstId &&
                    s_findEventMotionId < pack->firstId + pack->count) {
                    s_findEventMotionId = 0;
                }
                if (s_nextEventMotionId >= pack->firstId &&
                    s_nextEventMotionId < pack->firstId + pack->count) {
                    s_nextEventMotionId = 0;
                }
                if (s_findEventFramesMotionId >= pack->firstId &&
                    s_findEventFramesMotionId < pack->firstId + pack->count) {
                    s_findEventFramesMotionId = 0;
                }
                if (s_nextEventFramesMotionId >= pack->firstId &&
                    s_nextEventFramesMotionId < pack->firstId + pack->count) {
                    s_nextEventFramesMotionId = 0;
                }
            }

            if (pack->ownsHeader) {
                if (release != 0) {
                    release(pack->entries->data);
                }
                MotionFree(pack);
            } else if (release != 0) {
                release(pack);
            }
            return;
        }
        previous = pack;
        pack = pack->next;
    }
}

static MotionData *MotionGetData(unsigned short id) {
    MotionPackEntry *entry = FindEntry(id);

    if (entry != 0) {
        return entry->data;
    }
    return 0;
}

const char *MotionGetName(unsigned short id) {
    static char nameBuffer[256];

    const char *name = 0;
    MotionPackEntry *entry;

    MotionAcquireCopy(id);
    entry = FindEntry(id);
    if (entry != 0) {
        name = entry->name;
    }
    if (name != 0) {
        std::strcpy(nameBuffer, name);
        name = nameBuffer;
    }
    return name;
}

unsigned short MotionFindIdByName(const char *name) {
    int index;
    MotionPack *pack;

    if (name == 0) {
        return 0;
    }
    if (s_motionPacks == 0) {
        return 0;
    }
    pack = s_motionPacks;
    while (pack != 0) {
        for (index = 0; index < pack->count; index++) {
            if (pack->inAram) {
                if (std::strcmp(name, MotionGetName(pack->firstId + index)) == 0) {
                    return index + pack->firstId;
                }
            } else {
                if (std::strcmp(name, pack->entries[index].name) == 0) {
                    return index + pack->firstId;
                }
            }
        }
        pack = pack->next;
    }
    return 0;
}

int MotionGetRange(MotionRange *range, unsigned short id) {
    MotionData *data;
    int found = 0;

    MotionAcquireCopy(id);
    data = MotionGetData(id);
    if (data != 0) {
        range->startFrame = range->currentFrame = data->startFrame;
        range->endFrame = data->endFrame;
        found = 1;
    }
    MotionReleaseCopy(id);
    return found;
}

MotionCurve *MotionNextCurve(unsigned short id) {
    static MotionCurve *curve = 0;

    MotionPackEntry *entry;
    MotionData *data;

    if (id != 0) {
        entry = FindEntry(id);
        if (entry != 0) {
            data = entry->data;
            curve = &data->firstCurve;
        } else {
            curve = 0;
        }
    } else if (curve != 0) {
        if (curve->hasNext) {
            curve = CURVE_BEHIND(curve, curve->size);
        } else {
            curve = 0;
        }
    }
    return curve;
}

unsigned int MotionGetBoneId(unsigned short id) {
    MotionData *data;
    unsigned int boneId = 0;

    MotionAcquireCopy(id);
    data = MotionGetData(id);
    if (data != 0) {
        boneId = data->boneId;
    }
    MotionReleaseCopy(id);
    return boneId;
}

int MotionFindEvent(unsigned short motionId, unsigned short eventId, const MotionRange *range,
                    void *data, int stopped) {
    static MotionRange motionRange;
    static MotionEventRecord *nextEvent;

    MotionEventRecord *event;
    MotionPackEntry *entry;
    const float *frames;
    float start;
    float end;
    float previous;
    int hit;
    int found = 0;

    s_lastEvent = 0;
    if (motionId != 0) {
        nextEvent = 0;
        MotionAcquireCopy(motionId);
        entry = FindEntry(motionId);
        if (entry != 0) {
            MotionGetRange(&motionRange, motionId);
            nextEvent = entry->events;
            MotionReleaseCopy(s_findEventMotionId);
            s_findEventMotionId = motionId;
        }
    }
    if (nextEvent == 0) {
        return found;
    }

    event = nextEvent;
    while (static_cast<short>(event->size) != -1) {
        if (event->id == eventId) {
            if (eventId & MOTION_EVENT_KIND_WINDOW) {
                if (range == 0) {
                    break;
                }
                frames = reinterpret_cast<const float *>(event + 1);
                if (frames[0] < 0.0f) {
                    start = motionRange.startFrame;
                } else {
                    start = frames[0];
                }
                if (frames[1] < 0.0f) {
                    end = motionRange.endFrame;
                } else {
                    end = frames[1];
                }
                if (range->currentFrame >= start && range->currentFrame <= end) {
                    if (event->size != WINDOW_EVENT_SIZE && data != 0) {
                        std::memcpy(data, reinterpret_cast<char *>(nextEvent) + WINDOW_EVENT_SIZE,
                                    event->size - WINDOW_EVENT_SIZE);
                    }
                    s_lastEvent = nextEvent;
                    nextEvent = EVENT_BEHIND(nextEvent, event->size);
                    found = 1;
                    break;
                }
            } else if (eventId & MOTION_EVENT_KIND_FRAME) {
                if (range == 0) {
                    break;
                }
                frames = reinterpret_cast<const float *>(event + 1);
                hit = 0;
                if (std::fabs(range->speed) <= 0.0f) {
                    if (stopped && std::fabs(range->currentFrame - frames[0]) < 0.0001f) {
                        hit = 1;
                    }
                } else if (range->speed > 0.0f) {
                    if (range->speed >= range->endFrame - range->startFrame) {
                        if (range->startFrame <= frames[0] && range->endFrame >= frames[0]) {
                            hit = 1;
                        }
                    } else {
                        previous = range->currentFrame - range->speed;
                        if (previous < range->startFrame) {
                            if (range->startFrame <= frames[0] &&
                                range->currentFrame >= frames[0]) {
                                hit = 1;
                            } else {
                                previous = range->endFrame - (range->startFrame - previous);
                                if (previous < frames[0] && range->endFrame >= frames[0]) {
                                    hit = 1;
                                }
                            }
                        } else {
                            if (previous < frames[0] && range->currentFrame >= frames[0]) {
                                hit = 1;
                            }
                        }
                    }
                } else {
                    if (range->speed <= range->startFrame - range->endFrame) {
                        if (range->startFrame <= frames[0] && range->endFrame >= frames[0]) {
                            hit = 1;
                        }
                    } else {
                        previous = range->currentFrame - range->speed;
                        if (previous > range->endFrame) {
                            if (range->currentFrame <= frames[0] && range->endFrame >= frames[0]) {
                                hit = 1;
                            } else {
                                previous = range->startFrame + (previous - range->endFrame);
                                if (range->startFrame <= frames[0] && previous > frames[0]) {
                                    hit = 1;
                                }
                            }
                        } else {
                            if (range->currentFrame <= frames[0] && previous > frames[0]) {
                                hit = 1;
                            }
                        }
                    }
                }
                if (hit) {
                    if (event->size != FRAME_EVENT_SIZE && data != 0) {
                        std::memcpy(data, reinterpret_cast<char *>(nextEvent) + FRAME_EVENT_SIZE,
                                    event->size - FRAME_EVENT_SIZE);
                    }
                    s_lastEvent = nextEvent;
                    nextEvent = EVENT_BEHIND(nextEvent, event->size);
                    found = 1;
                    break;
                }
            } else {
                if (event->size != EVENT_SIZE && data != 0) {
                    std::memcpy(data, reinterpret_cast<char *>(nextEvent) + EVENT_SIZE,
                                event->size - EVENT_SIZE);
                }
                s_lastEvent = nextEvent;
                nextEvent = EVENT_BEHIND(nextEvent, event->size);
                found = 1;
                break;
            }
        }
        nextEvent = EVENT_BEHIND(nextEvent, event->size);
        event = nextEvent;
    }

    if (!found) {
        nextEvent = 0;
        MotionReleaseCopy(s_findEventMotionId);
        s_findEventMotionId = 0;
    }
    return found;
}

int MotionNextEvent(unsigned short motionId, unsigned short *eventId, const MotionRange *range,
                    void **data, int stopped) {
    static MotionRange motionRange;
    static MotionEventRecord *nextEvent;

    MotionEventRecord *event;
    MotionPackEntry *entry;
    const float *frames;
    float start;
    float end;
    float previous;
    int hit;
    int found = 0;

    s_lastEvent = 0;
    if (motionId != 0) {
        nextEvent = 0;
        MotionAcquireCopy(motionId);
        entry = FindEntry(motionId);
        if (entry != 0) {
            MotionGetRange(&motionRange, motionId);
            nextEvent = entry->events;
            MotionReleaseCopy(s_nextEventMotionId);
            s_nextEventMotionId = motionId;
        }
    }
    if (nextEvent == 0) {
        return found;
    }

    event = nextEvent;
    while (static_cast<short>(event->size) != -1) {
        *eventId = event->id;
        if (*eventId & MOTION_EVENT_KIND_WINDOW) {
            if (range == 0) {
                break;
            }
            frames = reinterpret_cast<const float *>(event + 1);
            if (frames[0] < 0.0f) {
                start = motionRange.startFrame;
            } else {
                start = frames[0];
            }
            if (frames[1] < 0.0f) {
                end = motionRange.endFrame;
            } else {
                end = frames[1];
            }
            if (range->currentFrame >= start && range->currentFrame <= end) {
                *data = 0;
                if (event->size != WINDOW_EVENT_SIZE) {
                    *data = reinterpret_cast<char *>(nextEvent) + WINDOW_EVENT_SIZE;
                }
                s_lastEvent = nextEvent;
                nextEvent = EVENT_BEHIND(nextEvent, event->size);
                found = 1;
                break;
            }
        } else if (*eventId & MOTION_EVENT_KIND_FRAME) {
            if (range == 0) {
                break;
            }
            frames = reinterpret_cast<const float *>(event + 1);
            hit = 0;
            if (std::fabs(range->speed) <= 0.0f) {
                if (stopped && std::fabs(range->currentFrame - frames[0]) < 0.0001f) {
                    hit = 1;
                }
            } else if (range->speed > 0.0f) {
                if (range->speed >= range->endFrame - range->startFrame) {
                    if (range->startFrame <= frames[0] && range->endFrame >= frames[0]) {
                        hit = 1;
                    }
                } else {
                    previous = range->currentFrame - range->speed;
                    if (previous < range->startFrame) {
                        if (range->startFrame <= frames[0] && range->currentFrame >= frames[0]) {
                            hit = 1;
                        } else {
                            previous = range->endFrame - (range->startFrame - previous);
                            if (previous < frames[0] && range->endFrame >= frames[0]) {
                                hit = 1;
                            }
                        }
                    } else {
                        if (previous < frames[0] && range->currentFrame >= frames[0]) {
                            hit = 1;
                        }
                    }
                }
            } else {
                if (range->speed <= range->startFrame - range->endFrame) {
                    if (range->startFrame <= frames[0] && range->endFrame >= frames[0]) {
                        hit = 1;
                    }
                } else {
                    previous = range->currentFrame - range->speed;
                    if (previous > range->endFrame) {
                        if (range->currentFrame <= frames[0] && range->endFrame >= frames[0]) {
                            hit = 1;
                        } else {
                            previous = range->startFrame + (previous - range->endFrame);
                            if (range->startFrame <= frames[0] && previous > frames[0]) {
                                hit = 1;
                            }
                        }
                    } else {
                        if (range->currentFrame <= frames[0] && previous > frames[0]) {
                            hit = 1;
                        }
                    }
                }
            }
            if (hit) {
                *data = 0;
                if (event->size != FRAME_EVENT_SIZE) {
                    *data = reinterpret_cast<char *>(nextEvent) + FRAME_EVENT_SIZE;
                }
                s_lastEvent = nextEvent;
                nextEvent = EVENT_BEHIND(nextEvent, event->size);
                found = 1;
                break;
            }
        } else {
            *data = 0;
            if (event->size != EVENT_SIZE) {
                *data = reinterpret_cast<char *>(nextEvent) + EVENT_SIZE;
            }
            s_lastEvent = nextEvent;
            nextEvent = EVENT_BEHIND(nextEvent, event->size);
            found = 1;
            break;
        }
        nextEvent = EVENT_BEHIND(nextEvent, event->size);
        event = nextEvent;
    }

    if (!found) {
        nextEvent = 0;
        MotionReleaseCopy(s_nextEventMotionId);
        s_nextEventMotionId = 0;
    }
    return found;
}

/* The linker dropped this function and the next two. The Xbox release has them (0x3789D0, 0x3789E0
 * and 0x378BA0); the lines for the copies are inferred from the two functions above. */
MotionEventRecord *MotionGetLastEvent() {
    return s_lastEvent;
}

int MotionFindEventFrames(unsigned short motionId, unsigned short eventId, MotionRange *range) {
    static MotionRange motionRange;
    static MotionEventRecord *nextEvent;

    MotionEventRecord *event;
    MotionPackEntry *entry;
    const float *frames;
    int found = 0;

    if (motionId != 0) {
        nextEvent = 0;
        MotionAcquireCopy(motionId);
        entry = FindEntry(motionId);
        if (entry != 0) {
            MotionGetRange(&motionRange, motionId);
            nextEvent = entry->events;
            MotionReleaseCopy(s_findEventFramesMotionId);
            s_findEventFramesMotionId = motionId;
        }
    }
    if (nextEvent == 0) {
        return found;
    }

    event = nextEvent;
    while (static_cast<short>(event->size) != -1) {
        if (event->id == eventId) {
            if (eventId & MOTION_EVENT_KIND_WINDOW) {
                if (range == 0) {
                    break;
                }
                frames = reinterpret_cast<const float *>(event + 1);
                if (frames[0] < 0.0f) {
                    range->startFrame = motionRange.startFrame;
                } else {
                    range->startFrame = frames[0];
                }
                if (frames[1] < 0.0f) {
                    range->endFrame = motionRange.endFrame;
                } else {
                    range->endFrame = frames[1];
                }
                nextEvent = EVENT_BEHIND(nextEvent, event->size);
                found = 1;
                break;
            } else if (eventId & MOTION_EVENT_KIND_FRAME) {
                if (range == 0) {
                    break;
                }
                frames = reinterpret_cast<const float *>(event + 1);
                range->currentFrame = frames[0];
                nextEvent = EVENT_BEHIND(nextEvent, event->size);
                found = 1;
                break;
            } else {
                nextEvent = EVENT_BEHIND(nextEvent, event->size);
                found = 1;
                break;
            }
        }
        nextEvent = EVENT_BEHIND(nextEvent, event->size);
        event = nextEvent;
    }

    if (!found) {
        nextEvent = 0;
        MotionReleaseCopy(s_findEventFramesMotionId);
        s_findEventFramesMotionId = 0;
    }
    return found;
}

int MotionNextEventFrames(unsigned short motionId, unsigned short *eventId, MotionRange *range) {
    static MotionRange motionRange;
    static MotionEventRecord *nextEvent;

    MotionEventRecord *event;
    MotionPackEntry *entry;
    const float *frames;
    int found = 0;

    if (motionId != 0) {
        nextEvent = 0;
        MotionAcquireCopy(motionId);
        entry = FindEntry(motionId);
        if (entry != 0) {
            MotionGetRange(&motionRange, motionId);
            nextEvent = entry->events;
            MotionReleaseCopy(s_nextEventFramesMotionId);
            s_nextEventFramesMotionId = motionId;
        }
    }
    if (nextEvent == 0) {
        return 0;
    }

    event = nextEvent;
    while (static_cast<short>(event->size) != -1) {
        *eventId = event->id;
        if (*eventId & MOTION_EVENT_KIND_WINDOW) {
            if (range == 0) {
                break;
            }
            frames = reinterpret_cast<const float *>(event + 1);
            if (frames[0] < 0.0f) {
                range->startFrame = motionRange.startFrame;
            } else {
                range->startFrame = frames[0];
            }
            if (frames[1] < 0.0f) {
                range->endFrame = motionRange.endFrame;
            } else {
                range->endFrame = frames[1];
            }
            nextEvent = EVENT_BEHIND(nextEvent, event->size);
            found = 1;
            break;
        } else if (*eventId & MOTION_EVENT_KIND_FRAME) {
            if (range == 0) {
                break;
            }
            frames = reinterpret_cast<const float *>(event + 1);
            range->currentFrame = frames[0];
            nextEvent = EVENT_BEHIND(nextEvent, event->size);
            found = 1;
            break;
        } else {
            nextEvent = EVENT_BEHIND(nextEvent, event->size);
            found = 1;
            break;
        }
    }

    //! @bug The condition is the wrong way round: the function forgets its place after an event
    //! that it found, and a call with the id 0 for the motion finds nothing then.
    if (found) {
        nextEvent = 0;
        MotionReleaseCopy(s_nextEventFramesMotionId);
        s_nextEventFramesMotionId = 0;
    }
    return found;
}

void MotionReleaseAllCopies() {
    MotionPack *pack;

    for (pack = s_motionPacks; pack != 0; pack = pack->next) {
        MotionCopy *copy;

        if (!pack->inAram) {
            continue;
        }
        MotionAramPack *aramPack = reinterpret_cast<MotionAramPack *>(pack);
        for (copy = aramPack->copies; copy != 0;) {
            MotionCopy *next = copy->next;

            MotionFree(copy);
            copy = next;
        }
        aramPack->copies = 0;

        if (s_findEventMotionId >= pack->firstId &&
            s_findEventMotionId < pack->firstId + pack->count) {
            s_findEventMotionId = 0;
        }
        if (s_nextEventMotionId >= pack->firstId &&
            s_nextEventMotionId < pack->firstId + pack->count) {
            s_nextEventMotionId = 0;
        }
        if (s_findEventFramesMotionId >= pack->firstId &&
            s_findEventFramesMotionId < pack->firstId + pack->count) {
            s_findEventFramesMotionId = 0;
        }
        if (s_nextEventFramesMotionId >= pack->firstId &&
            s_nextEventFramesMotionId < pack->firstId + pack->count) {
            s_nextEventFramesMotionId = 0;
        }
    }
}
