/* 과제 B 스텁. 컴파일은 되지만 모든 테스트가 실패한다. 본문을 채운다. */
#include <stdlib.h>
#include <string.h>

#include "dynarray.h"

void da_set_realloc(DaReallocFn fn) {
    (void)fn;
}

bool da_init(DynArray *a, size_t element_size) {
    (void)a;
    (void)element_size;
    return false;
}

void da_destroy(DynArray *a) {
    (void)a;
}

bool da_push(DynArray *a, const void *element) {
    (void)a;
    (void)element;
    return false;
}

void *da_at(const DynArray *a, size_t index) {
    (void)a;
    (void)index;
    return NULL;
}

bool da_reserve(DynArray *a, size_t min_capacity) {
    (void)a;
    (void)min_capacity;
    return false;
}
