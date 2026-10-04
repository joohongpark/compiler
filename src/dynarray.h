#ifndef DYNARRAY_H
#define DYNARRAY_H

#include <stdbool.h>
#include <stddef.h>

/* 고정 크기 원소의 동적 배열. data가 가리키는 heap buffer를 소유한다.
   제네릭 타입의 버퍼를 소유함으로 어떤 타입과 사이즈의 원소를 받아 배열로 저장할 수 있지만, 타입을 검사하지는 않아 직접 올바른 타입으로 캐스팅해야 한다.
   DynArray 내부 힙 버퍼는 재할당이 발생할 수 있으며, DynArray 타입을 그대로 복제하고 각각 해제하면 double free가 발생할 수 있으므로
   DynArray 타입의 값을 직접 복사하지 않는다.
   (내부 data만 직접 memcpy 같은거로 복사할거면 해도 됨)
   */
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
   배열의 크기가 얼마가 될지 모르므로 첫 capacity는 1로 두고, 두 배씩 늘린다.
   두 배로 늘리면 push n번의 총 복사 수가 n 미만이라 한 번당 평균 비용이 상수다.
   상수 칸씩 늘리면 총 복사 수가 n²에 비례한다.
   두 배로 늘리면 push n번의 총 복사 수가 n 미만이라 한 번당 평균 비용이 상수다. 상수 칸씩 늘리면 총 복사 수가 n²에 비례한다.
   */
bool da_push(DynArray *a, const void *element);

/* index < length면 원소 주소, 아니면 NULL. 다음 da_push/da_reserve 전까지만 유효.
   da_push/da_reserve를 수행하면 조건에 따라 이전 할당의 수명을 끝낼 수 있기 때문이다.
   */
void *da_at(const DynArray *a, size_t index);

/* capacity >= min_capacity를 보장한다. 이미 충분하면 훅을 부르지 않는다.
   min_capacity * element_size가 넘치면 훅을 부르지 않고 false.
   실패 시 false, length·capacity·내용 보존. */
bool da_reserve(DynArray *a, size_t min_capacity);

#endif
