#include "kheap.h"

extern uint32_t end;
#define HEAP_SIZE (1024 * 1024 * 16)

typedef struct block_header {
    uint32_t size;
    uint8_t is_free;
    struct block_header *next;
} block_header_t;

static block_header_t *heap_start = 0;
static uint32_t heap_end = 0;

void kheap_init(void) {
    heap_start = (block_header_t*)(void*)&end;
    heap_end = (uint32_t)heap_start + HEAP_SIZE;

    heap_start->size = HEAP_SIZE - sizeof(block_header_t);
    heap_start->is_free = 1;
    heap_start->next = 0;
}

static void split_block(block_header_t *block, uint32_t size) {
    if (block->size >= size + sizeof(block_header_t) + 4) {
        block_header_t *new_block = (block_header_t*)((uint32_t)block + sizeof(block_header_t) + size);
        new_block->size = block->size - size - sizeof(block_header_t);
        new_block->is_free = 1;
        new_block->next = block->next;

        block->size = size;
        block->next = new_block;
    }
}

static void merge_blocks(void) {
    block_header_t *curr = heap_start;

    while (curr && curr->next) {
        if (curr->is_free && curr->next->is_free) {
            curr->size += sizeof(block_header_t) + curr->next->size;
            curr->next = curr->next->next;
        } else {
            curr = curr->next;
        }
    }
}

void *kmalloc(uint32_t size) {
    if (!heap_start || size == 0)
        return 0;

    block_header_t *curr = heap_start;
    while (curr) {
        if (curr->is_free && curr->size >= size) {
            split_block(curr, size);
            curr->is_free = 0;
            return (void*)((uint32_t)curr + sizeof(block_header_t));
        }
        curr = curr->next;
    }

    return 0;
}

void kfree(void *ptr) {
    if (!ptr)
        return;

    block_header_t *block = (block_header_t*)((uint32_t)ptr - sizeof(block_header_t));
    block->is_free = 1;

    merge_blocks();
}
