/* MSL runtime memory pools and the malloc entry points (MSL alloc.c). */
#include <cstring>

#include "alloc.h"
#include "alloc_internal.h"
#include "critical_regions.h"

#if defined(VERSION_GUPJ8P)
#define ALLOCATOR_STATE lbl_805A5860
#define ALLOCATOR_INITIALIZED lbl_805F18F8
#elif defined(VERSION_GUPP8P)
#define ALLOCATOR_STATE lbl_805A6300
#define ALLOCATOR_INITIALIZED lbl_805F2390
#else
#define ALLOCATOR_STATE lbl_805A5240
#define ALLOCATOR_INITIALIZED lbl_805F12E8
#endif

/* The malloc pool and its "initialised" flag (MSL get_malloc_pool's protopool and init). Their
 * storage is not split out yet; the lazy initialiser clears the __mem_pool_obj part. */
extern __mem_pool ALLOCATOR_STATE;
extern unsigned char ALLOCATOR_INITIALIZED;

/* Returns the malloc pool, clearing it on first use. */
static inline __mem_pool *get_malloc_pool(void) {
    if (ALLOCATOR_INITIALIZED == 0) {
        memset(&ALLOCATOR_STATE, 0, sizeof(__mem_pool_obj));
        ALLOCATOR_INITIALIZED = 1;
    }

    return &ALLOCATOR_STATE;
}

void *calloc(unsigned long count, unsigned long size) {
    void *ptr;

    __begin_critical_region(malloc_pool_access);
    ptr = __pool_alloc_clear(get_malloc_pool(), size * count);
    __end_critical_region(malloc_pool_access);
    return ptr;
}

void *realloc(void *ptr, unsigned long size) {
    void *result;

    __begin_critical_region(malloc_pool_access);
    result = __pool_realloc(get_malloc_pool(), ptr, size);
    __end_critical_region(malloc_pool_access);
    return result;
}

void free(void *ptr) {
    __begin_critical_region(malloc_pool_access);
    __pool_free(get_malloc_pool(), ptr);
    __end_critical_region(malloc_pool_access);
}

void *malloc(unsigned long size) {
    void *ptr;

    __begin_critical_region(malloc_pool_access);
    ptr = __pool_alloc(get_malloc_pool(), size);
    __end_critical_region(malloc_pool_access);
    return ptr;
}

void *__pool_alloc_clear(__mem_pool *pool, unsigned long size) {
    void *ptr;

    ptr = __pool_alloc(pool, size);
    if (ptr != 0) {
        memset(ptr, 0, size);
    }
    return ptr;
}

/* Pool resize (__pool_realloc). */

#define BLOCK_SIZE_MASK 0xFFFFFFF8
#define BLOCK_FLAG_2 0x2
#define BLOCK_FLAG_4 0x4
#define MINIMUM_BLOCK_SIZE 0x50
#define MAXIMUM_ALLOCATOR_REQUEST 0xFFFFFFCF

/* The variable block helpers (MSL alloc.c). A Block's free-list head is its last word; a free
 * SubBlock keeps a copy of its size in its last word; flag 0x2 marks a SubBlock allocated and 0x4
 * marks the one before it allocated. */
#define Block_start(ths) (*(SubBlock **)((char *)(ths) + ((ths)->size & BLOCK_SIZE_MASK) - 4))
#define SubBlock_block(ths) ((Block *)((unsigned long)(ths)->block & ~1))
#define SubBlock_is_free(ths) (!((ths)->size & BLOCK_FLAG_2))
#define SubBlock_is_prev_allocated(ths) ((ths)->size & BLOCK_FLAG_4)

#define SubBlock_set_size(ths, sz)                                                                 \
    ((ths)->size &= ~BLOCK_SIZE_MASK, (ths)->size |= (sz) & BLOCK_SIZE_MASK)

static inline void SubBlock_set_free(SubBlock *ths) {
    unsigned long size = SubBlock_size(ths);

    ths->size &= ~BLOCK_FLAG_2;
    *(unsigned long *)((char *)ths + size) &= ~BLOCK_FLAG_4;
    *(unsigned long *)((char *)ths + size - 4) = size;
}

static inline void SubBlock_set_not_free(SubBlock *ths) {
    unsigned long size = SubBlock_size(ths);

    ths->size |= BLOCK_FLAG_2;
    *(unsigned long *)((char *)ths + size) |= BLOCK_FLAG_4;
}

static inline void SubBlock_construct(SubBlock *ths, unsigned long size, Block *block,
                                      int prev_allocated, int allocated) {
    ths->block = (Block *)((unsigned long)block | 1);
    ths->size = size;
    if (prev_allocated) {
        ths->size |= BLOCK_FLAG_4;
    }
    if (allocated) {
        ths->size |= BLOCK_FLAG_2;
        *(unsigned long *)((char *)ths + size) |= BLOCK_FLAG_4;
    } else {
        *(unsigned long *)((char *)ths + size - 4) = size;
    }
}

/* Cuts the first size bytes off ths; the rest becomes a SubBlock of its own, linked after ths in
 * the free list when ths is free. */
static inline SubBlock *SubBlock_split(SubBlock *ths, unsigned long size) {
    SubBlock *next = (SubBlock *)((char *)ths + size);
    Block *block = SubBlock_block(ths);
    int is_free = SubBlock_is_free(ths);
    int prev_allocated = SubBlock_is_prev_allocated(ths);
    unsigned long old_size = SubBlock_size(ths);

    SubBlock_construct(ths, size, block, prev_allocated, !is_free);
    SubBlock_construct(next, old_size - size, block, !is_free, !is_free);
    if (is_free) {
        next->next = ths->next;
        next->next->prev = next;
        next->prev = ths;
        ths->next = next;
    }
    return next;
}

/* Removes sb from ths's free list; an emptied list leaves ths with no room. */
static inline void Block_unlink(Block *ths, SubBlock *sb) {
    SubBlock **start = &Block_start(ths);

    if (*start == sb) {
        *start = sb->next;
    }
    if (*start == sb) {
        *start = 0;
        ths->max_size = 0;
    } else {
        sb->next->prev = sb->prev;
        sb->prev->next = sb->next;
    }
}

/* Merges ths into the free SubBlock before it, if there is one, and returns the merged SubBlock;
 * ths leaves the free list whose head is *start. */
static inline SubBlock *SubBlock_merge_prev(SubBlock *ths, SubBlock **start) {
    unsigned long prev_size;
    SubBlock *prev;

    if (!SubBlock_is_prev_allocated(ths)) {
        prev_size = *((unsigned long *)ths - 1);
        if (prev_size & BLOCK_FLAG_2) {
            return ths;
        }
        prev = (SubBlock *)((char *)ths - prev_size);
        SubBlock_set_size(prev, prev_size + SubBlock_size(ths));
        if (SubBlock_is_free(prev)) {
            *(unsigned long *)((char *)prev + prev_size + SubBlock_size(ths) - 4) =
                prev_size + SubBlock_size(ths);
        }
        if (*start == ths) {
            *start = (*start)->next;
        }
        ths->next->prev = ths->prev;
        ths->next->prev->next = ths->next;
        return prev;
    }
    return ths;
}

/* Merges the free SubBlock after ths, if there is one, into ths; it leaves the free list whose
 * head is *start. */
static inline void SubBlock_merge_next(SubBlock *ths, SubBlock **start) {
    SubBlock *next = (SubBlock *)((char *)ths + SubBlock_size(ths));
    unsigned long size;

    if (SubBlock_is_free(next)) {
        size = SubBlock_size(ths) + SubBlock_size(next);
        SubBlock_set_size(ths, size);
        if (SubBlock_is_free(ths)) {
            *(unsigned long *)((char *)ths + size - 4) = size;
        }
        if (SubBlock_is_free(ths)) {
            *(unsigned long *)((char *)ths + size) &= ~BLOCK_FLAG_4;
        } else {
            *(unsigned long *)((char *)ths + size) |= BLOCK_FLAG_4;
        }
        if (*start == next) {
            *start = next->next;
        }
        if (*start == next) {
            *start = 0;
        }
        next->next->prev = next->prev;
        next->prev->next = next->next;
    }
}

/* Frees sb and puts it at the head of ths's free list, merging it with free neighbours. */
static inline void Block_link(Block *ths, SubBlock *sb) {
    SubBlock **start;

    SubBlock_set_free(sb);
    start = &Block_start(ths);
    if (*start != 0) {
        sb->prev = (*start)->prev;
        sb->prev->next = sb;
        sb->next = *start;
        (*start)->prev = sb;
        *start = sb;
        *start = SubBlock_merge_prev(*start, start);
        SubBlock_merge_next(*start, start);
    } else {
        *start = sb;
        sb->prev = sb;
        sb->next = sb;
    }
    if (ths->max_size < SubBlock_size(*start)) {
        ths->max_size = SubBlock_size(*start);
    }
}

/* Resizes ptr in place when it can: a variable block grows into the free SubBlock after it, and
 * any part big enough to stand alone goes back to its block's free list. Otherwise the data moves
 * to a new allocation. */
void *__pool_realloc(__mem_pool *pool, void *ptr, unsigned long size) {
    unsigned long current_size;
    unsigned long required_size;
    SubBlock *sb;
    void *new_ptr;

    if (ptr == 0) {
        return __pool_alloc(pool, size);
    }
    if (size == 0) {
        __pool_free(pool, ptr);
        return 0;
    }

    current_size = __msize_inline(ptr);
    if (size > current_size) {
        if (classify(ptr)) {
            if (size > MAXIMUM_ALLOCATOR_REQUEST) {
                return 0;
            }
            required_size = (size + 15) & BLOCK_SIZE_MASK;
            if (required_size < MINIMUM_BLOCK_SIZE) {
                required_size = MINIMUM_BLOCK_SIZE;
            }
            sb = SubBlock_from_pointer(ptr);
            SubBlock_merge_next(sb, &Block_start(SubBlock_block(sb)));
            if (SubBlock_size(sb) >= required_size) {
                if (SubBlock_size(sb) - required_size >= MINIMUM_BLOCK_SIZE) {
                    Block_link(SubBlock_block(sb), SubBlock_split(sb, required_size));
                }
                return ptr;
            }
        }
        new_ptr = __pool_alloc(pool, size);
        if (new_ptr == 0) {
            return 0;
        }
        memcpy(new_ptr, ptr, current_size);
        __pool_free(pool, ptr);
        return new_ptr;
    }

    if (classify(ptr)) {
        required_size = (size + 15) & BLOCK_SIZE_MASK;
        if (required_size < MINIMUM_BLOCK_SIZE) {
            required_size = MINIMUM_BLOCK_SIZE;
        }
        sb = SubBlock_from_pointer(ptr);
        if (SubBlock_size(sb) - required_size >= MINIMUM_BLOCK_SIZE) {
            Block_link(SubBlock_block(sb), SubBlock_split(sb, required_size));
        }
    }
    return ptr;
}

/* Pool release (__pool_free). */

void deallocate_from_fixed_pools(__mem_pool_obj *pool_obj, void *ptr, unsigned long size);
void deallocate_from_var_pools(__mem_pool_obj *pool_obj, void *ptr);

void __pool_free(__mem_pool *pool, void *ptr) {
    __mem_pool_obj *pool_obj;
    unsigned long size;

    if (ptr == 0) {
        return;
    }

    pool_obj = (__mem_pool_obj *)pool;
    size = __msize_inline(ptr);

    if (size <= 68) {
        deallocate_from_fixed_pools(pool_obj, ptr, size);
    } else {
        deallocate_from_var_pools(pool_obj, ptr);
    }
}

void *allocate_from_fixed_pools(__mem_pool_obj *pool_obj, unsigned long size);
void *soft_allocate_from_var_pools(__mem_pool_obj *pool_obj, unsigned long size,
                                   unsigned long *max_size);
void *allocate_from_var_pools(__mem_pool_obj *pool_obj, unsigned long size);
Block *link_new_block(__mem_pool_obj *pool_obj, unsigned long size);
SubBlock *Block_subBlock(Block *block, unsigned long size);
void Block_construct(Block *block, unsigned long size);

void *__pool_alloc(__mem_pool *pool, unsigned long size) {
    __mem_pool_obj *pool_obj;

    if (size == 0) {
        return 0;
    }
    if (size > MAXIMUM_ALLOCATOR_REQUEST) {
        return 0;
    }

    pool_obj = (__mem_pool_obj *)pool;
    if (size <= 68) {
        return allocate_from_fixed_pools(pool_obj, size);
    }
    return allocate_from_var_pools(pool_obj, size);
}

/* The client sizes of the six fixed-size pools; requests up to 68 bytes come from the smallest
 * pool that fits. */
static const unsigned long fix_pool_sizes[] = {4, 12, 20, 36, 52, 68};

/* Returns ptr, a client pointer of the given size, to its fixed pool. A FixBlock that was full
 * moves to the head of the pool's list; one left with nothing allocated goes back to the variable
 * pools. */
void deallocate_from_fixed_pools(__mem_pool_obj *pool_obj, void *ptr, unsigned long size) {
    unsigned long i = 0;
    FixSubBlock *p;
    FixBlock *b;
    FixStart *fs;

    while (size > fix_pool_sizes[i]) {
        ++i;
    }
    fs = &pool_obj->fix_start[i];
    p = FixSubBlock_from_pointer(ptr);
    b = p->block_;

    if (b->start_ == 0 && fs->head_ != b) {
        if (fs->tail_ == b) {
            fs->head_ = fs->head_->prev_;
            fs->tail_ = fs->tail_->prev_;
        } else {
            b->prev_->next_ = b->next_;
            b->next_->prev_ = b->prev_;
            b->next_ = fs->head_;
            b->prev_ = b->next_->prev_;
            b->prev_->next_ = b;
            b->next_->prev_ = b;
            fs->head_ = b;
        }
    }

    p->next_ = b->start_;
    b->start_ = p;
    if (--b->n_allocated_ == 0) {
        if (fs->head_ == b) {
            fs->head_ = b->next_;
        }
        if (fs->tail_ == b) {
            fs->tail_ = b->prev_;
        }
        b->prev_->next_ = b->next_;
        b->next_->prev_ = b->prev_;
        if (fs->head_ == b) {
            fs->head_ = 0;
        }
        if (fs->tail_ == b) {
            fs->tail_ = 0;
        }
        deallocate_from_var_pools(pool_obj, b);
    }
}

/* Links the new FixBlock ths between prev and next and cuts chunk, chunk_size bytes after its
 * header, into client slots of pool index's size, all free. */
static inline void FixBlock_construct(FixBlock *ths, FixBlock *prev, FixBlock *next,
                                      unsigned long index, FixSubBlock *chunk,
                                      unsigned long chunk_size) {
    unsigned long fix_sub_block_size;
    unsigned long n;
    unsigned long i;
    char *p;

    ths->prev_ = prev;
    ths->next_ = next;
    prev->next_ = ths;
    next->prev_ = ths;
    ths->client_size_ = fix_pool_sizes[index];
    fix_sub_block_size = fix_pool_sizes[index] + sizeof(FixBlock *);
    n = chunk_size / fix_sub_block_size;
    p = (char *)chunk;
    for (i = 0; i < n - 1; ++i) {
        FixSubBlock *np = (FixSubBlock *)p;

        np->block_ = ths;
        np->next_ = (FixSubBlock *)(p + fix_sub_block_size);
        p += fix_sub_block_size;
    }
    ((FixSubBlock *)p)->block_ = ths;
    ((FixSubBlock *)p)->next_ = 0;
    ths->start_ = chunk;
    ths->n_allocated_ = 0;
}

/* Takes a slot from the smallest fixed pool that fits size. A pool without a free slot gets a new
 * FixBlock of up to 256 slots, from free space in the variable pools when at least ten slots fit
 * there, otherwise from a new variable block. */
void *allocate_from_fixed_pools(__mem_pool_obj *pool_obj, unsigned long size) {
    unsigned long i = 0;
    FixSubBlock *p;
    FixStart *fs;

    while (size > fix_pool_sizes[i]) {
        ++i;
    }
    fs = &pool_obj->fix_start[i];

    if (fs->head_ == 0 || fs->head_->start_ == 0) {
        unsigned long size_requested = 4012;
        unsigned long n = size_requested / (fix_pool_sizes[i] + sizeof(FixBlock *));
        unsigned long n_wanted;
        unsigned long size_received;
        void *newblock;
        unsigned long block_size;

        if (n > 256) {
            n = 256;
        }
        n_wanted = n;
        while (n >= 10) {
            size_requested = n * (fix_pool_sizes[i] + sizeof(FixBlock *)) + sizeof(FixBlock);
            newblock = soft_allocate_from_var_pools(pool_obj, size_requested, &size_received);
            if (newblock != 0) {
                break;
            }
            if (size_received > sizeof(FixBlock)) {
                n = (size_received - sizeof(FixBlock)) / (fix_pool_sizes[i] + sizeof(FixBlock *));
            } else {
                n = 0;
            }
        }
        /* cppcheck-suppress uninitvar ; n starts at 10 or more (4012 divided by at most 72), so the
         * loop above always sets newblock */
        if (newblock == 0 && n < n_wanted) {
            newblock = allocate_from_var_pools(
                pool_obj, n_wanted * (fix_pool_sizes[i] + sizeof(FixBlock *)) + sizeof(FixBlock));
            if (newblock == 0) {
                return 0;
            }
        }

        block_size = __msize_inline(newblock);
        if (fs->head_ == 0) {
            fs->head_ = (FixBlock *)newblock;
            fs->tail_ = (FixBlock *)newblock;
        }
        FixBlock_construct((FixBlock *)newblock, fs->tail_, fs->head_, i,
                           (FixSubBlock *)((char *)newblock + sizeof(FixBlock)),
                           block_size - sizeof(FixBlock));
        fs->head_ = (FixBlock *)newblock;
    }

    p = fs->head_->start_;
    fs->head_->start_ = p->next_;
    ++fs->head_->n_allocated_;
    if (fs->head_->start_ == 0) {
        fs->head_ = fs->head_->next_;
        fs->tail_ = fs->tail_->next_;
    }
    return (char *)p + 4;
}

/* Returns whether ths holds a single free SubBlock spanning all of it. */
static inline int Block_empty(Block *ths) {
    SubBlock *sb = (SubBlock *)((char *)ths + sizeof(Block));

    return SubBlock_is_free(sb) && SubBlock_size(sb) == (ths->size & BLOCK_SIZE_MASK) - 0x18;
}

/* Returns ptr to its variable block; a block left with nothing allocated leaves the pool and goes
 * back to the system heap. */
void deallocate_from_var_pools(__mem_pool_obj *pool_obj, void *ptr) {
    SubBlock *sb = SubBlock_from_pointer(ptr);
    Block *bp = SubBlock_block(sb);

    Block_link(bp, sb);
    if (Block_empty(bp)) {
        Block *next = bp->next == bp ? 0 : bp->next;

        if (pool_obj->start_ == bp) {
            pool_obj->start_ = next;
        }
        if (next != 0) {
            next->prev = bp->prev;
            next->prev->next = next;
        }
        bp->prev = bp->next = 0;
        __sys_free(bp);
    }
}

/* Takes size bytes from the first variable block that has room, starting at the pool's current
 * block, without adding a block. When none has room it returns null and stores in *max_size the
 * largest request one of them could have served. */
void *soft_allocate_from_var_pools(__mem_pool_obj *pool_obj, unsigned long size,
                                   unsigned long *max_size) {
    Block *block;
    SubBlock *sub_block;

    size = (size + 15) & BLOCK_SIZE_MASK;
    if (size < MINIMUM_BLOCK_SIZE) {
        size = MINIMUM_BLOCK_SIZE;
    }

    *max_size = 0;
    block = pool_obj->start_;
    if (block == 0) {
        return 0;
    }

    do {
        if (size <= block->max_size) {
            sub_block = Block_subBlock(block, size);
            if (sub_block != 0) {
                pool_obj->start_ = block;
                goto found;
            }
        }
        if (block->max_size > 8 && *max_size < block->max_size - 8) {
            *max_size = block->max_size - 8;
        }
        block = block->next;
    } while (block != pool_obj->start_);

    return 0;

found:
    return (char *)sub_block + 8;
}

/* Takes size bytes from the first variable block that has room, adding a new block when none has
 * room. */
void *allocate_from_var_pools(__mem_pool_obj *pool_obj, unsigned long size) {
    Block *block;
    SubBlock *sub_block;

    size = (size + 15) & BLOCK_SIZE_MASK;
    if (size < MINIMUM_BLOCK_SIZE) {
        size = MINIMUM_BLOCK_SIZE;
    }

    block = pool_obj->start_ != 0 ? pool_obj->start_ : link_new_block(pool_obj, size);
    if (block == 0) {
        return 0;
    }

    do {
        if (size <= block->max_size) {
            sub_block = Block_subBlock(block, size);
            if (sub_block != 0) {
                pool_obj->start_ = block;
                goto found;
            }
        }
        block = block->next;
    } while (block != pool_obj->start_);

    block = link_new_block(pool_obj, size);
    if (block == 0) {
        return 0;
    }
    sub_block = Block_subBlock(block, size);

found:
    return (char *)sub_block + 8;
}

/* Takes the first free SubBlock of ths that holds size bytes, splitting off the rest when it is
 * big enough to stand alone. Without one it records the largest free size in max_size. */
SubBlock *Block_subBlock(Block *ths, unsigned long size) {
    SubBlock *start = Block_start(ths);
    SubBlock *sb;
    unsigned long sb_size;
    unsigned long max_found;

    if (start == 0) {
        ths->max_size = 0;
        return 0;
    }

    sb = start;
    sb_size = SubBlock_size(sb);
    max_found = sb_size;
    while (sb_size < size) {
        sb = sb->next;
        sb_size = SubBlock_size(sb);
        if (max_found < sb_size) {
            max_found = sb_size;
        }
        if (sb == start) {
            ths->max_size = max_found;
            return 0;
        }
    }

    if (sb_size - size >= MINIMUM_BLOCK_SIZE) {
        SubBlock_split(sb, size);
    }
    Block_start(ths) = sb->next;
    SubBlock_set_not_free(sb);
    Block_unlink(ths, sb);
    return sb;
}

/* Allocates a system block of at least 64 KiB that can hold size bytes and links it into the
 * pool's circular block list as the new current block. */
Block *link_new_block(__mem_pool_obj *pool_obj, unsigned long size) {
    Block *block;

    size = (size + 0x1F) & BLOCK_SIZE_MASK;
    if (size < 0x10000) {
        size = 0x10000;
    }

    block = (Block *)__sys_alloc(size);
    if (block == 0) {
        return 0;
    }
    Block_construct(block, size);

    if (pool_obj->start_ != 0) {
        block->prev = pool_obj->start_->prev;
        block->prev->next = block;
        block->next = pool_obj->start_;
        pool_obj->start_->prev = block;
        pool_obj->start_ = block;
    } else {
        pool_obj->start_ = block;
        block->prev = block;
        block->next = block;
    }
    return block;
}

/* Sets up a new system block of size bytes as one free SubBlock between the Block header and a
 * trailer that repeats the header's size word. */
void Block_construct(Block *ths, unsigned long size) {
    SubBlock *sb;

    ths->size = size | BLOCK_FLAG_2 | 1;
    *(unsigned long *)((char *)ths + size - 8) = ths->size;
    sb = (SubBlock *)((char *)ths + sizeof(Block));
    SubBlock_construct(sb, size - 0x18, ths, 0, 0);
    ths->max_size = size - 0x18;
    Block_start(ths) = 0;
    Block_link(ths, sb);
}
