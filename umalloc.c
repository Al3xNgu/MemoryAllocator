#include "umalloc.h"
#include "csbrk.h"
#include <stdio.h>
#include <assert.h>
#include "ansicolors.h"

const char author[] = ANSI_BOLD ANSI_COLOR_RED "Alex Nguyen an34323" ANSI_RESET;

/*
 * The following helpers can be used to interact with the mem_block_header_t
 * struct, they can be adjusted as necessary.
 */

// A sample pointer to the start of the free list.
mem_block_header_t *free_head;

/*
 * block_metadata - returns true if a block is marked as allocated.
 */
bool is_allocated(mem_block_header_t *block)
{
    assert(block != NULL);
    return block->block_metadata & 0x1;
}

/*
 * allocate - marks a block as allocated.
 */
void allocate(mem_block_header_t *block)
{
    assert(block != NULL);
    block->block_metadata |= 0x1;
}

/*
 * deallocate - marks a block as unallocated.
 */
void deallocate(mem_block_header_t *block)
{
    assert(block != NULL);
    block->block_metadata &= ~0x1;
}

/*
 * get_size - gets the size of the block.
 */
size_t get_size(mem_block_header_t *block)
{
    assert(block != NULL);
    return block->block_metadata & ~(ALIGNMENT - 1);
}

/*
 * get_next - gets the next block.
 */
mem_block_header_t *get_next(mem_block_header_t *block)
{
    assert(block != NULL);
    return block->next;
}

/*
 * set_block_metadata
 * Optional helper method that can be used to initialize the fields for the
 * memory block struct.
 */
void set_block_metadata(mem_block_header_t *block, size_t size, bool alloc)
{
    // Optional student todo
    assert(block != NULL);
    block->block_metadata = size | (alloc);
    block->next = NULL;
}

/*
 * get_payload - gets the payload of the block.
 */
void *get_payload(mem_block_header_t *block)
{
    assert(block != NULL);
    return (void *)(block + 1);
}

/*
 * get_header - given a payload, returns the block.
 */
mem_block_header_t *get_header(void *payload)
{
    assert(payload != NULL);
    return ((mem_block_header_t *)payload) - 1;
}

/*
 * The following are helper functions that can be implemented to assist in your
 * design, but they are not required.
 */

/*
 * find - finds a free block that can satisfy the umalloc request.
 */
mem_block_header_t *find(size_t payload_size)
{
    // When the free list is exhausted
    if (free_head == NULL)
    {
        // create new freehead
        free_head = extend(payload_size);
        return free_head;
    }
    mem_block_header_t *cur = free_head;
    while (cur->next)
    {
        assert(cur != NULL);
        // Block is big enough for our payload
        if (get_size(cur) >= payload_size)
        {
            return cur;
        }
        cur = cur->next;
    }
    // No suitable block found, ask for more memory
    return extend(payload_size);
}

/*
 * extend - extends the heap if more memory is required.
 */
mem_block_header_t *extend(size_t size)
{
    mem_block_header_t *cur = free_head;
    while (cur->next)
    {
        cur = cur->next;
    }
    unsigned long newSize = (size + 4096 - 1) & ~(4096 - 1);
    cur->next = csbrk(newSize);
    set_block_metadata(cur->next, newSize, false);
    return cur->next;
}

/*
 * split - splits a given block in parts, one allocated, one free.
 */
mem_block_header_t *split(mem_block_header_t *block, size_t new_block_size)
{
    size_t old_size = get_size(block);
    mem_block_header_t *old_next = block->next;
    set_block_metadata(block, new_block_size, true);
    mem_block_header_t *free_block = (mem_block_header_t *)((char *)block + new_block_size);
    // Some memory remains, create a new free block
    if ((old_size - new_block_size) > 0)
    {
        set_block_metadata(free_block, old_size - new_block_size, false);
        free_block->next = old_next;
    }
    if (free_head == block)
    {
        // Freehead is now the new freeblock, otherwise oldnext becomes the new freehead
        free_head = (old_size - new_block_size) > 0 ? free_block : old_next;
    }
    else
    {
        mem_block_header_t *temp = free_head;
        // find prev block before block(parameter) and changes prev block.next accordingly
        while (temp->next)
        {
            if (get_next(temp) == block)
            {
                temp->next = (old_size - new_block_size) > 0 ? free_block : old_next;
                break;
            }
            temp = temp->next;
        }
    }
    return block;
}

/*
 * coalesce - coalesces a free memory block with neighbors.
 */
mem_block_header_t *coalesce(mem_block_header_t *block)
{
    mem_block_header_t *cur = block;
    while (cur->next)
    {
        mem_block_header_t *next = cur->next;
        // checks if end of current block matches pointer of next freeblock
        if ((char *)cur + get_size(cur) == (char *)next)
        {
            set_block_metadata(cur, get_size(cur) + get_size(next), false);
            cur->next = next->next;
        }
        // block isn't neighbors with a free block
        else
        {
            cur = next;
        }
    }
    return block;
}

/*
 * uinit - Used initialize metadata required to manage the heap
 * along with allocating initial memory.
 */
int uinit()
{
    free_head = csbrk(PAGESIZE * 2);
    set_block_metadata(free_head, PAGESIZE * 2, false);
    return 0;
}

/*
 * umalloc -  allocates size bytes and returns a pointer to the allocated memory.
 */
void *umalloc(size_t size)
{
    size_t payLoad = ALIGN(size);
    coalesce(free_head);
    mem_block_header_t *cur = find(payLoad + sizeof(mem_block_header_t *));
    cur = split(cur, payLoad + sizeof(mem_block_header_t));
    return get_payload(cur);
}

/**
 * @param ptr the pointer to the memory to be freed,
 * must have been called by a previous malloc call
 * @brief frees the memory space pointed to by ptr.
 */
void ufree(void *ptr)
{
    mem_block_header_t *cur = get_header(ptr);
    set_block_metadata(cur, get_size(cur), false);
    // cur exist before current freehead, becomes new freehead
    if (cur < free_head)
    {
        cur->next = free_head;
        free_head = cur;
    }
    // Find block that exist before cur and add cur at that spot
    else
    {
        mem_block_header_t *temp = free_head;
        while (temp->next != NULL && temp->next < cur)
        {
            temp = temp->next;
        }
        cur->next = temp->next;
        temp->next = cur;
    }
}