/* 과제 C 스텁. 컴파일은 되지만 모든 테스트가 실패한다. 본문을 채운다. */
#include <stdint.h>
#include <stdlib.h>

#include "arena.h"

void arena_set_allocator(ArenaMallocFn malloc_fn, ArenaFreeFn free_fn) {
    (void)malloc_fn;
    (void)free_fn;
}

bool arena_init(Arena *a, size_t block_size) {
    (void)a;
    (void)block_size;
    return false;
}

void *arena_alloc(Arena *a, size_t size, size_t align) {
    (void)a;
    (void)size;
    (void)align;
    return NULL;
}

void arena_destroy(Arena *a) {
    (void)a;
}
