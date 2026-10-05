#include <stdint.h>
#include <stdlib.h>

#include "arena.h"

static ArenaMallocFn s_malloc_fn = malloc;
static ArenaFreeFn s_free_fn = free;

void arena_set_allocator(ArenaMallocFn malloc_fn, ArenaFreeFn free_fn) {
    s_malloc_fn = malloc_fn ? malloc_fn : malloc;
    s_free_fn = free_fn ? free_fn : free;
}

bool arena_init(Arena *a, size_t block_size) {
    if (!a || block_size > SIZE_MAX / 2) {
        return false;
    }
    a->block_size = block_size ? block_size : 8192;
    a->first = NULL;
    a->current = NULL;
    return true;
}

void *arena_alloc(Arena *a, size_t size, size_t align) {
    if (size == 0 || size > SIZE_MAX / 2) {
        return NULL;
    }
    /* align이 0이거나, 비트 하나만 켜진 수가 아니거나, 64 초과인 경우 */
    if (align == 0 || (align & (align - 1)) != 0 || align > 64) {
        return NULL;
    }

    /* 현재 할당된 블록이 있는 경우 */
    if (a->current) {
        /* 잔여 사이즈 */
        size_t left_size = a->current->capacity - a->current->used;
        /* 현재 위치 */
        size_t mem_pos = (uintptr_t) a->current->buf + a->current->used;
        /* 정렬 안 맞는 바이트 수 */
        size_t align_mem_byte = mem_pos % align;
        /* 조정해야 하는 바이트 수 */
        size_t align_mem_pos = align_mem_byte ? align - align_mem_byte : 0;
        if (left_size >= size + align_mem_pos ) {
            /* 바이트 수 설정 */
            a->current->used += size + align_mem_pos;
            return (char *) mem_pos + align_mem_pos;
        } else {
            /* 새 메모리 할당 필요한 케이스이므로, 아무것도 하지 않고 다음 로직으로. */
        }
    }

    /* 새 ArenaBlock 할당 */
    ArenaBlock * new_block = s_malloc_fn(sizeof(ArenaBlock));
    if (!new_block) {
        return NULL;
    }
    new_block->buf = s_malloc_fn(a->block_size);
    if (!new_block->buf) {
        s_free_fn(new_block);
        return NULL;
    }

    /* 정렬 안 맞는 바이트 수 */
    size_t align_mem_byte = (uintptr_t) new_block->buf % align;
    /* 할당을 위해 조정해야 하는 바이트 수 */
    size_t align_mem_pos = align_mem_byte ? align - align_mem_byte : 0;

    /* 오프셋 조정했는데 할당된 공간보다 더 커진 경우 NULL 반환. */
    if (a->block_size < size + align_mem_pos) {
        s_free_fn(new_block->buf);
        s_free_fn(new_block);
        return NULL;
    }

    new_block->next = NULL;
    new_block->capacity = a->block_size;
    new_block->used = 0;

    /* a->first == NULL인 경우 */
    if (!a->first) {
        a->first = new_block;
    }
    /* 현재 블록이 있는 경우 현재 블록의 다음 블록을 업데이트 함. */
    if (a->current) {
        a->current->next = new_block;
    }
    /* 현재 블록을 새로 만든 블록으로 업데이트 */
    a->current = new_block;

    a->current->used += size + align_mem_pos;
    return new_block->buf + align_mem_pos;
}

void arena_destroy(Arena *a) {
    ArenaBlock * pointer = a->first;
    while (pointer) {
        ArenaBlock * target = pointer;
        pointer = pointer->next;
        s_free_fn(target->buf);
        s_free_fn(target);
    }
    a->first = NULL;
    a->current = NULL;
}
