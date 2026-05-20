/*
 * mm-explicit.c - The best malloc package EVAR!
 *
 * TODO (bug): Uh..this is an implicit list???
 */

#include <stdint.h>
#include<string.h>
#include "mm.h"
#include "memlib.h"
#define MIN_BLOCK_SIZE \
    round_up(sizeof(block_t) + sizeof(size_t), ALIGNMENT)
/** The required alignment of heap payloads */
const size_t ALIGNMENT = 2 * sizeof(size_t);


typedef struct block_t block_t;
struct block_t {
    size_t header;
    union {
        struct {
            block_t *next;
            block_t *prev;
        };
        uint8_t payload[0];
    };
};

/** The first and last blocks on the heap */
static block_t *mm_heap_first = NULL;
static block_t *mm_heap_last = NULL;
static block_t *free_list_head = NULL;

static void list_add(block_t *block)
{
    if(!block) return;
    block->prev = NULL;
    block->next = free_list_head;
    if(free_list_head) free_list_head->prev = block;
    free_list_head = block;
}

static void list_remove(block_t *block)
{
    if(!block) return;
    if(!block->prev)
    {
        free_list_head = block->next;
    } else {
        block->prev->next = block->next;
    }
    if(block->next) block->next->prev = block->prev; 
    block->next = NULL;
    block->prev = NULL;
}


/** Rounds up `size` to the nearest multiple of `n` */
static size_t round_up(size_t size, size_t n) {
    return (size + (n - 1)) / n * n;
}

/** Extracts a block's size from its header */
static size_t get_size(block_t *block) {
    return block->header & ~1;
}

static size_t *get_footer(block_t *block)
{
    return (size_t *)((char *) block + get_size(block) - sizeof(size_t));
}
static void set_footer(block_t *block)
{
    *get_footer(block) = block->header;
}

static block_t *get_prev_block(block_t *block)
{
    if (block == mm_heap_first) return NULL;
    size_t prev_footer = *((size_t *)((char *)block - sizeof(size_t)));
    size_t prev_size = prev_footer & ~1;
    return (block_t *)((char *)block - prev_size);
    
}
/** Set's a block's header with the given size and allocation state */
static void set_header(block_t *block, size_t size, bool is_allocated) {
    block->header = size | is_allocated;
    set_footer(block);
}



/** Extracts a block's allocation state from its header */
static bool is_allocated(block_t *block) {
    return block->header & 1;
}

/**
 * Finds the first free block in the heap with at least the given size.
 * If no block is large enough, returns NULL.
 */
static block_t *find_fit(size_t size) {
    // Traverse the blocks in the heap using the implicit list
    for (block_t *curr = free_list_head; curr != NULL; curr = curr->next) {
        // If the block is free and large enough for the allocation, return it
        if (!is_allocated(curr) && get_size(curr) >= size) {
            return curr;
        }
    }
    return NULL;
}

/** Gets the header corresponding to a given payload pointer */
static block_t *block_from_payload(void *ptr) {
    return ptr - offsetof(block_t, payload);
}



/**
 * mm_init - Initializes the allocator state
 */
bool mm_init(void) {
    // We want the first payload to start at ALIGNMENT bytes from the start of the heap
    void *padding = mem_sbrk(ALIGNMENT - sizeof(size_t));
    if (padding == (void *) -1) {
        return false;
    }

    // Initialize the heap with no blocks
    mm_heap_first = NULL;
    mm_heap_last = NULL;
    free_list_head = NULL;
    return true;
}

/**
 * mm_malloc - Allocates a block with the given size
 */
void *mm_malloc(size_t size) {
    // The block must have enough space for a header and be 16-byte aligned
  /* size = round_up(size + 2 * sizeof(size_t), ALIGNMENT);

    if (size < MIN_BLOCK_SIZE)
    {
        size = MIN_BLOCK_SIZE;
    }
    // If there is a large enough free block, use it
    block_t *block = find_fit(size);
    if (block != NULL) {
        list_remove(block);
        size_t excess = get_size(block) - size;
        if(excess >= MIN_BLOCK_SIZE)
        {
            set_header(block, size, true);

            block_t *splitBlock = (block_t *)((char *)block + size);
            set_header(splitBlock, excess, false);
            list_add(splitBlock);
        }  else {
            set_header(block, get_size(block), true);
            
        }
        return block->payload;
    }

    // Otherwise, a new block needs to be allocated at the end of the heap
    block = mem_sbrk(size);
    if (block == (void *) -1) {
        return NULL;
    }

    // Update mm_heap_first and mm_heap_last since we extended the heap
    if (mm_heap_first == NULL) {
        mm_heap_first = block;
    }
    mm_heap_last = block;

    // Initialize the block with the allocated size
    set_header(block, size, true);
    return block->payload;*/
        size_t asize = round_up(size + 2 * sizeof(size_t), ALIGNMENT);

    if (asize < MIN_BLOCK_SIZE)
        asize = MIN_BLOCK_SIZE;

    block_t *block = find_fit(asize);

    if (block) {

        list_remove(block);

        size_t csize = get_size(block);
        size_t excess = csize - asize;

        if (excess >= MIN_BLOCK_SIZE) {

            // allocated block (FINAL)
            set_header(block, asize, true);

            // split block (FINAL)
            block_t *split = (block_t *)((char *)block + asize);
            set_header(split, excess, false);
            list_add(split);

        } else {

            set_header(block, csize, true);
        }

        return block->payload;
    }

    block = mem_sbrk(asize);
    if (block == (void *)-1)
        return NULL;

    if (!mm_heap_first)
        mm_heap_first = block;

    mm_heap_last = block;

    set_header(block, asize, true);

    return block->payload;
}

/**
 * mm_free - Releases a block to be reused for future allocations
 */
void mm_free(void *ptr) {
    // mm_free(NULL) does nothing
   /* if (ptr == NULL) {
        return;
    }

    // Mark the block as unallocate
    block_t *block = block_from_payload(ptr);
    size_t size = get_size(block);
    set_header(block, size, false);
    block_t *next = (block_t *)((char *)block + size);
    block_t *prev = get_prev_block(block);
    if(next && !is_allocated(next))
    {
        list_remove(next);
        size+= get_size(next);
    }
    if(prev && !is_allocated(prev))
    {
        list_remove(prev);
        size+= get_size(prev);
        block = prev;
    }
    set_header(block, size, false);
    list_add(block);*/
 if (!ptr) return;

    block_t *block = block_from_payload(ptr);
    size_t size = get_size(block);

    block_t *next = NULL;
    block_t *prev = NULL;

    if (block != mm_heap_last)
        next = (block_t *)((char *)block + size);

    if (block != mm_heap_first)
        prev = get_prev_block(block);

    if (next && !is_allocated(next)) {
        list_remove(next);
        size += get_size(next);
    }

    if (prev && !is_allocated(prev)) {
        list_remove(prev);
        size += get_size(prev);
        block = prev;
    }
    set_header(block, size, false);
    list_add(block);
}

/**
 * mm_realloc - Change the size of the block by mm_mallocing a new block,
 *      copying its data, and mm_freeing the old block.
 */
void *mm_realloc(void *old_ptr, size_t size) {
    if(size == 0)
    {
        mm_free(old_ptr);
        return NULL;
    } 
    if(old_ptr == NULL)
    {
        return mm_malloc(size);
    }

    void * new_ptr = mm_malloc(size);
    block_t *old_block = block_from_payload(old_ptr);
    size_t newSize = get_size(old_block) - 2 * sizeof(size_t);

    if(size < newSize) newSize = size;

    memcpy(new_ptr, old_ptr, newSize);
    mm_free(old_ptr);

    return new_ptr;
}

/**
 * mm_calloc - Allocate the block and set it to zero.
 */
void *mm_calloc(size_t nmemb, size_t size) {
    void * new_ptr = mm_malloc(size * nmemb);
    if(new_ptr == NULL) return NULL;
    memset(new_ptr, 0, size * nmemb);
    return new_ptr;
}

/**
 * mm_checkheap - So simple, it doesn't need a checker!
 */
void mm_checkheap(void) {

}
