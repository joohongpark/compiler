#ifndef DYNARRAY_H
#define DYNARRAY_H

#include <stdbool.h>
#include <stddef.h>

/* 고정 크기 원소의 동적 배열. data가 가리키는 heap buffer를 소유한다.
   [학습자] 제네릭(void* + element_size)을 택한 대가와 이득, 복사 정책(값 복사 금지 /
   move / clone 중 하나)을 여기에 적는다. */
typedef struct {
    void *data;
    size_t length;        /* 사용 중인 원소 수 */
    size_t capacity;      /* 할당된 칸 수 */
    size_t element_size;  /* 원소 하나의 바이트 수 */
} DynArray;

/* 모듈의 모든 할당·재할당이 거치는 훅. realloc과 같은 계약이다.
   NULL을 넘기면 기본값 realloc으로 돌아간다. */
typedef void *(*DaReallocFn)(void *ptr, size_t new_size);
void da_set_realloc(DaReallocFn fn);

/* element_size가 0이면 false. 성공 시 (NULL, 0, 0)이고 할당하지 않는다. */
bool da_init(DynArray *a, size_t element_size);

/* data를 해제하고 (NULL, 0, 0)으로 되돌린다. 두 번 호출해도 안전하다. */
void da_destroy(DynArray *a);

/* element_size바이트를 끝에 복사한다. 실패 시 false, length·capacity·내용 보존.
   [학습자] 첫 capacity와 성장 배율, 그 이유를 적는다. */
bool da_push(DynArray *a, const void *element);

/* index < length면 원소 주소, 아니면 NULL. 다음 da_push/da_reserve 전까지만 유효.
   [학습자] 왜 그 뒤에는 무효인지 00C 6절의 용어로 적는다. */
void *da_at(const DynArray *a, size_t index);

/* capacity >= min_capacity를 보장한다. 이미 충분하면 훅을 부르지 않는다.
   min_capacity * element_size가 넘치면 훅을 부르지 않고 false.
   실패 시 false, length·capacity·내용 보존. */
bool da_reserve(DynArray *a, size_t min_capacity);

#endif
