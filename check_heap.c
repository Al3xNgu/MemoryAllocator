#include <stdio.h>
#include "umalloc.h"

// Place any variables needed here from umalloc.c as an extern.
extern mem_block_header_t *free_head;

/*
 * check_heap -  used to check that the heap is still in a consistent state.
 *
 * STUDENT TODO:
 * Required to be completed for checkpoint 1:
 *
 *      - Ensure that the free block list is in the order you expect it to be in.
 *        As an example, if you maintain the free list in memory-address order,
 *        lowest address first, ensure that memory addresses strictly ascend as you
 *        traverse the free list.
 *
 *      - Check if any free memory_blocks overlap with each other.
 *
 *      - Ensure that each memory_block is aligned.
 *
 * Should return 0 if the heap is still consistent, otherwise return a non-zero
 * return code.
 */

int check_heap()
{
    mem_block_header_t *cur = free_head;
    while (cur != NULL && cur->next != NULL)
    {
        mem_block_header_t *next = cur->next;
        if (is_allocated(cur))
        {
            return -1;
        }
        if (cur > next)
        {
            // Free list is out of order (memory order)
            return -1;
        }
        if ((char *)cur + get_size(cur) > (char *)next)
        {
            // End of current overlaps with next
            return -1;
        }
        if ((size_t)cur % ALIGNMENT != 0)
        {
            // Block is misaligned
            return -1;
        }
        cur = cur->next;
    }
    return 0;
}
