/* 과제 B 테스트 스위트. 각 테스트는 assignments/01-c-foundations.md의
   계약 문장 하나에 대응한다. 전부 통과하는 것이 과제 B의 완료 기준이다. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "test_runner.h"
#include "../src/dynarray.h"

/* ---- 할당 훅: 횟수 세기, 실패 주입 ---- */

static size_t alloc_calls = 0;

static void *counting_realloc(void *ptr, size_t new_size) {
    alloc_calls += 1;
    return realloc(ptr, new_size);
}

static void *failing_realloc(void *ptr, size_t new_size) {
    (void)ptr;
    (void)new_size;
    alloc_calls += 1;
    return NULL;
}

static void use_counting_allocator(void) {
    alloc_calls = 0;
    da_set_realloc(counting_realloc);
}

static void use_default_allocator(void) {
    da_set_realloc(NULL);
}

static bool push_int(DynArray *a, int v) {
    return da_push(a, &v);
}

static int int_at(const DynArray *a, size_t i) {
    const int *p = da_at(a, i);
    return p ? *p : -1;
}

/* ---- da_init ---- */

static void init_rejects_zero_element_size(void) {
    DynArray a = { NULL, 0, 0, 0 };
    CHECK(!da_init(&a, 0));
}

static void init_starts_empty_without_allocating(void) {
    /* 계약: 성공 시 (NULL, 0, 0)이고 할당하지 않는다 */
    use_counting_allocator();
    DynArray a = { NULL, 0, 0, 0 };
    CHECK(da_init(&a, sizeof(int)));
    CHECK(a.data == NULL);
    CHECK(a.length == 0);
    CHECK(a.capacity == 0);
    CHECK(a.element_size == sizeof(int));
    CHECK(alloc_calls == 0);
    da_destroy(&a);
    use_default_allocator();
}

/* ---- da_push / da_at ---- */

static void push_appends_in_order(void) {
    DynArray a = { NULL, 0, 0, 0 };
    CHECK(da_init(&a, sizeof(int)));
    CHECK(push_int(&a, 10));
    CHECK(push_int(&a, 20));
    CHECK(push_int(&a, 30));
    CHECK(a.length == 3);
    CHECK(int_at(&a, 0) == 10);
    CHECK(int_at(&a, 1) == 20);
    CHECK(int_at(&a, 2) == 30);
    da_destroy(&a);
}

static void push_copies_bytes_not_pointer(void) {
    /* 계약: 복사이므로 push 뒤에 원본을 바꿔도 배열 안의 값은 바뀌지 않는다 */
    DynArray a = { NULL, 0, 0, 0 };
    CHECK(da_init(&a, sizeof(int)));
    int v = 7;
    CHECK(da_push(&a, &v));
    v = 99;
    CHECK(int_at(&a, 0) == 7);
    da_destroy(&a);
}

static void push_keeps_length_within_capacity(void) {
    /* 계약: 항상 length <= capacity */
    DynArray a = { NULL, 0, 0, 0 };
    CHECK(da_init(&a, sizeof(int)));
    for (int i = 0; i < 100; i++) {
        CHECK(push_int(&a, i));
        CHECK(a.length <= a.capacity);
    }
    CHECK(a.length == 100);
    for (int i = 0; i < 100; i++) {
        CHECK(int_at(&a, (size_t)i) == i);
    }
    da_destroy(&a);
}

static void push_handles_struct_elements(void) {
    /* 계약: element_size바이트를 복사한다 — int보다 큰 원소도 같다 */
    typedef struct { int64_t a; char b; int c; } Wide;
    DynArray arr = { NULL, 0, 0, 0 };
    CHECK(da_init(&arr, sizeof(Wide)));
    Wide w = { 123456789012LL, 'x', -5 };
    CHECK(da_push(&arr, &w));
    const Wide *p = da_at(&arr, 0);
    CHECK(p != NULL);
    if (p) {
        CHECK(p->a == 123456789012LL);
        CHECK(p->b == 'x');
        CHECK(p->c == -5);
    }
    da_destroy(&arr);
}

static void push_growth_is_geometric(void) {
    /* 계약: 원소 1000개를 push하는 동안 할당 훅 호출이 40회를 넘지 않는다 */
    use_counting_allocator();
    DynArray a = { NULL, 0, 0, 0 };
    CHECK(da_init(&a, sizeof(int)));
    for (int i = 0; i < 1000; i++) {
        CHECK(push_int(&a, i));
    }
    CHECK(a.length == 1000);
    CHECK(alloc_calls <= 40);
    da_destroy(&a);
    use_default_allocator();
}

static void push_failure_preserves_contents(void) {
    /* 계약: 실패 시 false이고 length, capacity, 기존 내용은 보존된다 */
    DynArray a = { NULL, 0, 0, 0 };
    bool inited = da_init(&a, sizeof(int));
    CHECK(inited);
    if (!inited) {
        return;
    }
    CHECK(push_int(&a, 1));
    /* capacity가 꽉 찰 때까지 채운 뒤, 다음 push는 반드시 성장을 시도한다.
       상한은 구현이 잘못됐을 때 무한 루프를 막기 위한 것이다 */
    while (a.length < a.capacity && a.length < 100000) {
        bool pushed = push_int(&a, (int)a.length + 1);
        CHECK(pushed);
        if (!pushed) {
            break;
        }
    }
    size_t full_length = a.length;
    size_t old_capacity = a.capacity;
    void *old_data = a.data;

    da_set_realloc(failing_realloc);
    CHECK(!push_int(&a, 12345));
    da_set_realloc(NULL);

    CHECK(a.length == full_length);
    CHECK(a.capacity == old_capacity);
    CHECK(a.data == old_data);
    for (size_t i = 0; i < full_length; i++) {
        CHECK(int_at(&a, i) == (int)i + 1);
    }
    da_destroy(&a);
}

static void at_out_of_range_is_null(void) {
    /* 계약: index < length가 아니면 NULL, 빈 배열은 항상 NULL */
    DynArray a = { NULL, 0, 0, 0 };
    CHECK(da_init(&a, sizeof(int)));
    CHECK(da_at(&a, 0) == NULL);
    CHECK(push_int(&a, 1));
    CHECK(da_at(&a, 0) != NULL);
    CHECK(da_at(&a, 1) == NULL);
    CHECK(da_at(&a, SIZE_MAX) == NULL);
    da_destroy(&a);
}

/* ---- da_reserve ---- */

static void reserve_grows_capacity_only(void) {
    /* 계약: capacity >= min_capacity, length는 바꾸지 않는다 */
    DynArray a = { NULL, 0, 0, 0 };
    CHECK(da_init(&a, sizeof(int)));
    CHECK(push_int(&a, 5));
    CHECK(da_reserve(&a, 100));
    CHECK(a.capacity >= 100);
    CHECK(a.length == 1);
    CHECK(int_at(&a, 0) == 5);
    da_destroy(&a);
}

static void reserve_when_enough_does_nothing(void) {
    /* 계약: 이미 충분하면 훅을 부르지 않고 data도 그대로 */
    DynArray a = { NULL, 0, 0, 0 };
    CHECK(da_init(&a, sizeof(int)));
    CHECK(da_reserve(&a, 64));
    void *data = a.data;
    size_t capacity = a.capacity;

    use_counting_allocator();
    CHECK(da_reserve(&a, 10));
    CHECK(da_reserve(&a, capacity));
    CHECK(alloc_calls == 0);
    CHECK(a.data == data);
    CHECK(a.capacity == capacity);
    use_default_allocator();
    da_destroy(&a);
}

static void reserve_rejects_size_overflow_before_allocating(void) {
    /* 계약: min_capacity * element_size가 넘치면 훅을 부르지 않고 false */
    use_counting_allocator();
    DynArray a = { NULL, 0, 0, 0 };
    bool inited = da_init(&a, sizeof(int64_t));
    CHECK(inited);
    if (!inited) {
        use_default_allocator();
        return;
    }
    int64_t v = 1;
    CHECK(da_push(&a, &v));
    size_t length = a.length;
    size_t capacity = a.capacity;
    void *data = a.data;
    alloc_calls = 0;

    CHECK(!da_reserve(&a, SIZE_MAX / sizeof(int64_t) + 1));
    CHECK(!da_reserve(&a, SIZE_MAX));
    CHECK(alloc_calls == 0);
    CHECK(a.length == length);
    CHECK(a.capacity == capacity);
    CHECK(a.data == data);
    da_destroy(&a);
    use_default_allocator();
}

static void reserve_failure_preserves_contents(void) {
    /* 계약: 할당 실패 시 false이고 length, capacity, 기존 내용은 보존된다 */
    DynArray a = { NULL, 0, 0, 0 };
    CHECK(da_init(&a, sizeof(int)));
    CHECK(push_int(&a, 42));
    size_t capacity = a.capacity;
    void *data = a.data;

    da_set_realloc(failing_realloc);
    CHECK(!da_reserve(&a, capacity + 1000));
    da_set_realloc(NULL);

    CHECK(a.length == 1);
    CHECK(a.capacity == capacity);
    CHECK(a.data == data);
    CHECK(int_at(&a, 0) == 42);
    da_destroy(&a);
}

/* ---- da_destroy ---- */

static void destroy_resets_and_is_idempotent(void) {
    /* 계약: (NULL, 0, 0)으로 되돌리고, 두 번 호출해도 안전 */
    DynArray a = { NULL, 0, 0, 0 };
    CHECK(da_init(&a, sizeof(int)));
    CHECK(push_int(&a, 1));
    da_destroy(&a);
    CHECK(a.data == NULL);
    CHECK(a.length == 0);
    CHECK(a.capacity == 0);
    da_destroy(&a);
    CHECK(a.data == NULL);
}

/* ---- da_set_realloc ---- */

static void set_realloc_null_restores_default(void) {
    /* 계약: NULL을 넘기면 기본값 realloc으로 돌아간다 */
    da_set_realloc(failing_realloc);
    da_set_realloc(NULL);
    DynArray a = { NULL, 0, 0, 0 };
    CHECK(da_init(&a, sizeof(int)));
    CHECK(push_int(&a, 1));
    da_destroy(&a);
}

int main(void) {
    init_rejects_zero_element_size();
    init_starts_empty_without_allocating();

    push_appends_in_order();
    push_copies_bytes_not_pointer();
    push_keeps_length_within_capacity();
    push_handles_struct_elements();
    push_growth_is_geometric();
    push_failure_preserves_contents();
    at_out_of_range_is_null();

    reserve_grows_capacity_only();
    reserve_when_enough_does_nothing();
    reserve_rejects_size_overflow_before_allocating();
    reserve_failure_preserves_contents();

    destroy_resets_and_is_idempotent();
    set_realloc_null_restores_default();

    return test_summary();
}
