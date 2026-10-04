#include <stdlib.h>
#include <string.h>

#include "dynarray.h"

static DaReallocFn da_realloc_fn = realloc;

void da_set_realloc(DaReallocFn fn) {
    da_realloc_fn = fn ? fn : realloc;
}

bool da_init(DynArray *a, size_t element_size) {
    if (element_size == 0 || a == NULL) {
        return false;
    }
    a->data = NULL;
    a->length = 0;
    a->capacity = 0;
    a->element_size = element_size;
    return true;
}

void da_destroy(DynArray *a) {
    if (a == NULL) {
        return;
    }
    if (a->data) {
        free(a->data);
        a->data = NULL;
    }
    a->length = 0;
    a->capacity = 0;
}

bool da_push(DynArray *a, const void *element) {
    if (a->length == a->capacity) {
        /* size_t max 넘는지 검사 */
        if ((a->capacity) > (SIZE_MAX / a->element_size) / 2) {
            return false;
        }
        size_t new_capacity = a->capacity ? a->capacity * 2 : 1;
        void* data = da_realloc_fn(a->data, new_capacity * a->element_size);
        if (data == NULL) {
            return false;
        }
        a->data = data;
        a->capacity = new_capacity;
    }
    size_t pos = a->length * a->element_size;
    void* end_point = (char*) a->data + pos;
    memcpy(end_point, element, a->element_size);
    a->length = a->length + 1;
    return true;
}

void *da_at(const DynArray *a, size_t index) {
    if (a->length <= index) {
        return NULL;
    }
    size_t pos = a->element_size * index;
    void* end_point = (char*) a->data + pos;
    return end_point;
}

bool da_reserve(DynArray *a, size_t min_capacity) {
    if (a->capacity >= min_capacity) {
        return true;
    }
    /* size_t max 넘는지 검사 */
    if (min_capacity > SIZE_MAX / a->element_size) {
        return false;
    }
    void* data = da_realloc_fn(a->data, min_capacity * a->element_size);
    if (data == NULL) {
        return false;
    }
    a->data = data;
    a->capacity = min_capacity;
    return true;
}
