#ifndef ARENA_H
#define ARENA_H

#include <stdbool.h>
#include <stddef.h>

/* 블록 하나. 아레나가 소유하며, 한 번 만들어지면 destroy까지 이동하지 않는다. */
typedef struct ArenaBlock {
    struct ArenaBlock *next;   /* 다음 블록. 없으면 NULL */
    unsigned char *buf;        /* 이 블록의 저장 공간 */
    size_t capacity;           /* buf의 전체 크기 */
    size_t used;               /* 커서: buf에서 이미 사용한 바이트 수 */
} ArenaBlock;

/* 주소가 안정적인 일괄 소유 할당기. 돌려준 모든 주소는 블록 안을 빌린 것이고,
   arena_destroy 한 번으로 전부 무효가 된다. 개별 해제는 없다.
   [학습자] 큰 요청 정책(전용 블록 vs 실패)과 그 이유, 전용 블록 뒤 current의 위치,
   block_size 기본값과 그 이유를 여기에 적는다. */
typedef struct {
    ArenaBlock *first;         /* 해제 때 순회할 목록의 머리 */
    ArenaBlock *current;       /* 할당이 일어나는 블록 */
    size_t block_size;         /* 새 블록의 기본 저장 공간 크기 */
} Arena;

/* 모듈의 모든 할당·해제가 거치는 훅. 둘 다 NULL이면 기본값 malloc/free로 돌아간다. */
typedef void *(*ArenaMallocFn)(size_t size);
typedef void (*ArenaFreeFn)(void *ptr);
void arena_set_allocator(ArenaMallocFn malloc_fn, ArenaFreeFn free_fn);

/* block_size 0이면 기본값. block_size > SIZE_MAX / 2 이면 false.
   성공 시 first, current NULL이고 할당하지 않는다. */
bool arena_init(Arena *a, size_t block_size);

/* size바이트를 align(2의 거듭제곱, 64까지)의 배수 주소에 할당한다. 실패 시 NULL.
   size 0, size > SIZE_MAX / 2, 잘못된 align, 크기 계산 overflow는 훅을 부르지 않고 NULL.
   반환 주소와 내용은 arena_destroy 전까지 다른 arena_alloc에 영향받지 않는다.
   [학습자] 주소를 align의 배수로 올리는 식과 그 overflow 판정을 여기에 적는다. */
void *arena_alloc(Arena *a, size_t size, size_t align);

/* 모든 블록을 해제한다(해제 횟수 == 할당 횟수). first, current를 NULL로 되돌리고
   block_size는 유지한다. 두 번 호출해도 안전하다. */
void arena_destroy(Arena *a);

#endif
