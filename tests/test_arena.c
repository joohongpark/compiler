/* 과제 C 테스트 스위트. 각 테스트는 assignments/01-c-foundations.md의
   계약 문장 하나에 대응한다. 전부 통과하는 것이 과제 C의 완료 기준이다. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "test_runner.h"
#include "../src/arena.h"

/* ---- 할당 훅: 횟수 세기, 실패 주입 ---- */

static size_t malloc_calls = 0;
static size_t free_calls = 0;
static bool fail_next_malloc = false;

static void *counting_malloc(size_t size) {
    malloc_calls += 1;
    if (fail_next_malloc) {
        fail_next_malloc = false;
        return NULL;
    }
    return malloc(size);
}

static void counting_free(void *ptr) {
    if (ptr != NULL) {
        free_calls += 1;
    }
    free(ptr);
}

static void use_counting_allocator(void) {
    malloc_calls = 0;
    free_calls = 0;
    fail_next_malloc = false;
    arena_set_allocator(counting_malloc, counting_free);
}

static void use_default_allocator(void) {
    arena_set_allocator(NULL, NULL);
}

static bool is_aligned(const void *p, size_t align) {
    return ((uintptr_t)p % align) == 0;
}

/* ---- arena_init ---- */

static void init_rejects_block_size_above_half_size_max(void) {
    Arena a = { NULL, NULL, 0 };
    CHECK(!arena_init(&a, SIZE_MAX / 2 + 1));
    CHECK(!arena_init(&a, SIZE_MAX));
}

static void init_does_not_allocate(void) {
    /* 계약: 성공 시 first, current는 NULL이고 할당은 하지 않는다 */
    use_counting_allocator();
    Arena a = { NULL, NULL, 0 };
    CHECK(arena_init(&a, 1024));
    CHECK(a.first == NULL);
    CHECK(a.current == NULL);
    CHECK(malloc_calls == 0);
    arena_destroy(&a);
    use_default_allocator();
}

static void init_zero_uses_default_block_size(void) {
    /* 계약: block_size 0이면 학습자가 정한 기본값 */
    Arena a = { NULL, NULL, 0 };
    CHECK(arena_init(&a, 0));
    CHECK(a.block_size > 0);
    void *p = arena_alloc(&a, 8, 8);
    CHECK(p != NULL);
    arena_destroy(&a);
}

/* ---- arena_alloc: 인자 검증 ---- */

static void alloc_rejects_zero_size(void) {
    use_counting_allocator();
    Arena a = { NULL, NULL, 0 };
    CHECK(arena_init(&a, 1024));
    CHECK(arena_alloc(&a, 0, 8) == NULL);
    CHECK(malloc_calls == 0);
    arena_destroy(&a);
    use_default_allocator();
}

static void alloc_rejects_bad_align(void) {
    /* 계약: align이 0이거나 2의 거듭제곱이 아니면 NULL */
    Arena a = { NULL, NULL, 0 };
    CHECK(arena_init(&a, 1024));
    CHECK(arena_alloc(&a, 8, 0) == NULL);
    CHECK(arena_alloc(&a, 8, 3) == NULL);
    CHECK(arena_alloc(&a, 8, 12) == NULL);
    CHECK(arena_alloc(&a, 8, 48) == NULL);
    arena_destroy(&a);
}

/* ---- arena_alloc: 정렬 ---- */

static void alloc_returns_aligned_addresses(void) {
    /* 계약: 반환 주소는 align의 배수. 크기 1 할당을 섞어 커서를 어긋나게 한다 */
    Arena a = { NULL, NULL, 0 };
    CHECK(arena_init(&a, 1024));
    size_t aligns[] = { 1, 2, 4, 8, 16, 32, 64 };
    for (int round = 0; round < 3; round++) {
        for (size_t i = 0; i < sizeof aligns / sizeof aligns[0]; i++) {
            CHECK(arena_alloc(&a, 1, 1) != NULL);  /* 커서를 1바이트 어긋나게 */
            void *p = arena_alloc(&a, 24, aligns[i]);
            CHECK(p != NULL);
            CHECK(is_aligned(p, aligns[i]));
        }
    }
    arena_destroy(&a);
}

static void alloc_large_align_on_fresh_block(void) {
    /* 계약: align 64는 malloc 보장(16)보다 크다. 새 블록의 첫 할당에서도 맞아야 한다 */
    Arena a = { NULL, NULL, 0 };
    CHECK(arena_init(&a, 256));
    for (int i = 0; i < 20; i++) {
        void *p = arena_alloc(&a, 100, 64);
        CHECK(p != NULL);
        CHECK(is_aligned(p, 64));
    }
    arena_destroy(&a);
}

/* ---- arena_alloc: 주소 안정성과 겹침 ---- */

static void alloc_regions_do_not_overlap(void) {
    /* 계약: 서로 다른 호출이 돌려준 구간은 겹치지 않는다 */
    Arena a = { NULL, NULL, 0 };
    CHECK(arena_init(&a, 512));
    enum { N = 60 };
    unsigned char *regions[N];
    size_t sizes[N];
    for (int i = 0; i < N; i++) {
        sizes[i] = (size_t)(i % 37) + 1;              /* 1..37 바이트 */
        size_t align = (size_t)1 << (i % 5);           /* 1..16 */
        regions[i] = arena_alloc(&a, sizes[i], align);
        CHECK(regions[i] != NULL);
        if (regions[i]) {
            memset(regions[i], i + 1, sizes[i]);
        }
    }
    for (int i = 0; i < N; i++) {
        if (!regions[i]) {
            continue;
        }
        for (size_t k = 0; k < sizes[i]; k++) {
            CHECK(regions[i][k] == (unsigned char)(i + 1));
        }
    }
    arena_destroy(&a);
}

static void addresses_stable_across_block_boundary(void) {
    /* 계약: 블록이 추가되어도 이전 주소와 내용은 그대로 */
    use_counting_allocator();
    Arena a = { NULL, NULL, 0 };
    CHECK(arena_init(&a, 256));
    enum { N = 100 };
    int64_t *slots[N];
    for (int i = 0; i < N; i++) {
        slots[i] = arena_alloc(&a, 3 * sizeof(int64_t), _Alignof(int64_t));
        CHECK(slots[i] != NULL);
        if (slots[i]) {
            slots[i][0] = i;
            slots[i][1] = -i;
            slots[i][2] = i * 1000;
        }
    }
    CHECK(malloc_calls >= 2);  /* 100 * 24 = 2400바이트 > 256, 블록이 여럿이어야 한다 */
    for (int i = 0; i < N; i++) {
        if (!slots[i]) {
            continue;
        }
        CHECK(slots[i][0] == i);
        CHECK(slots[i][1] == -i);
        CHECK(slots[i][2] == i * 1000);
    }
    arena_destroy(&a);
    use_default_allocator();
}

/* ---- arena_alloc: overflow와 실패 ---- */

static void alloc_rejects_size_overflow_without_allocating(void) {
    /* 계약: size > SIZE_MAX / 2 이거나 패딩·커서 덧셈이 넘치면 훅을 부르지 않고 NULL */
    use_counting_allocator();
    Arena a = { NULL, NULL, 0 };
    CHECK(arena_init(&a, 1024));
    CHECK(arena_alloc(&a, SIZE_MAX, 1) == NULL);
    CHECK(arena_alloc(&a, SIZE_MAX, 16) == NULL);
    CHECK(arena_alloc(&a, SIZE_MAX - 8, 16) == NULL);
    CHECK(arena_alloc(&a, SIZE_MAX / 2 + 1, 64) == NULL);
    CHECK(malloc_calls == 0);
    arena_destroy(&a);
    use_default_allocator();
}

static void big_request_follows_policy_and_keeps_old_addresses(void) {
    /* 계약: block_size보다 큰 요청은 전용 블록으로 성공하거나 NULL. 어느 쪽이든
       이미 돌려준 주소는 그대로 */
    Arena a = { NULL, NULL, 0 };
    CHECK(arena_init(&a, 256));
    int *before = arena_alloc(&a, sizeof(int), _Alignof(int));
    CHECK(before != NULL);
    if (before) {
        *before = 777;
    }
    unsigned char *big = arena_alloc(&a, 4096, 16);
    if (big != NULL) {
        CHECK(is_aligned(big, 16));
        memset(big, 0xAB, 4096);
        CHECK(big[0] == 0xAB && big[4095] == 0xAB);
    }
    int *after = arena_alloc(&a, sizeof(int), _Alignof(int));
    CHECK(after != NULL);
    if (before) {
        CHECK(*before == 777);
    }
    arena_destroy(&a);
}

static void alloc_failure_returns_null_and_preserves_contents(void) {
    /* 계약: 블록 할당이 실패하면 NULL이고 이미 돌려준 주소와 내용은 그대로 */
    use_counting_allocator();
    Arena a = { NULL, NULL, 0 };
    CHECK(arena_init(&a, 128));
    int64_t *kept = arena_alloc(&a, 2 * sizeof(int64_t), 8);   /* 16바이트 사용 */
    CHECK(kept != NULL);
    if (kept) {
        kept[0] = 424242;
        kept[1] = -1;
    }
    /* 120바이트 요청: 남은 112바이트에 들어가지 않고, 블록 하나(128)에는 들어간다.
       따라서 새 블록을 만들어야 하고, 그 할당을 실패시킨다 */
    size_t mallocs_before = malloc_calls;
    fail_next_malloc = true;
    void *p = arena_alloc(&a, 120, 8);
    CHECK(p == NULL);
    CHECK(malloc_calls > mallocs_before);  /* 실제로 할당을 시도했어야 한다 */
    if (kept) {
        CHECK(kept[0] == 424242);
        CHECK(kept[1] == -1);
    }
    /* 실패 뒤에도 아레나는 계속 쓸 수 있다 */
    fail_next_malloc = false;
    CHECK(arena_alloc(&a, 120, 8) != NULL);
    arena_destroy(&a);
    use_default_allocator();
}

/* ---- arena_destroy ---- */

static void destroy_frees_every_allocation(void) {
    /* 계약: 해제 횟수는 할당 횟수와 같다 */
    use_counting_allocator();
    Arena a = { NULL, NULL, 0 };
    CHECK(arena_init(&a, 256));
    for (int i = 0; i < 200; i++) {
        CHECK(arena_alloc(&a, 16, 8) != NULL);
    }
    CHECK(malloc_calls > 0);
    arena_destroy(&a);
    CHECK(free_calls == malloc_calls);
    use_default_allocator();
}

static void destroy_resets_and_is_idempotent(void) {
    /* 계약: destroy 뒤 first, current NULL, block_size 유지, 다시 쓸 수 있고 두 번 호출 안전 */
    use_counting_allocator();
    Arena a = { NULL, NULL, 0 };
    CHECK(arena_init(&a, 256));
    CHECK(arena_alloc(&a, 8, 8) != NULL);
    arena_destroy(&a);
    CHECK(a.first == NULL);
    CHECK(a.current == NULL);
    CHECK(a.block_size == 256);
    size_t frees_after_first = free_calls;
    arena_destroy(&a);
    CHECK(free_calls == frees_after_first);

    CHECK(arena_alloc(&a, 8, 8) != NULL);  /* init 없이 재사용 */
    arena_destroy(&a);
    CHECK(free_calls == malloc_calls);
    use_default_allocator();
}

/* ---- arena_set_allocator ---- */

static void set_allocator_null_restores_default(void) {
    arena_set_allocator(counting_malloc, counting_free);
    arena_set_allocator(NULL, NULL);
    size_t before = malloc_calls;
    Arena a = { NULL, NULL, 0 };
    CHECK(arena_init(&a, 256));
    CHECK(arena_alloc(&a, 8, 8) != NULL);
    CHECK(malloc_calls == before);  /* 훅이 아니라 malloc이 불렸다 */
    arena_destroy(&a);
}

int main(void) {
    init_rejects_block_size_above_half_size_max();
    init_does_not_allocate();
    init_zero_uses_default_block_size();

    alloc_rejects_zero_size();
    alloc_rejects_bad_align();

    alloc_returns_aligned_addresses();
    alloc_large_align_on_fresh_block();

    alloc_regions_do_not_overlap();
    addresses_stable_across_block_boundary();

    alloc_rejects_size_overflow_without_allocating();
    big_request_follows_policy_and_keeps_old_addresses();
    alloc_failure_returns_null_and_preserves_contents();

    destroy_frees_every_allocation();
    destroy_resets_and_is_idempotent();

    set_allocator_null_restores_default();

    return test_summary();
}
