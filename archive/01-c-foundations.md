# C 기초 복구와 메모리 소유권

## 목표

컴파일러 구현에 반복해서 필요한 세 자료 구조 — 문자열 슬라이스, 동적 배열, 아레나 할당기 — 를 C11로 직접 구현하며 포인터, 수명, 재할당, 정수 overflow 처리 능력을 확인한다. 개념 모델은 [「C 수명과 소유권」 강의](../reference/c-memory-lifetimes.md)가 기준이다.

## 제출물과 빌드

파일 구조는 다음을 기준으로 한다. 이름은 바꿔도 되지만 모듈 셋과 모듈별 테스트의 분리는 유지한다.

```text
src/slice.h      src/slice.c
src/dynarray.h   src/dynarray.c
src/arena.h      src/arena.c
tests/test_runner.h            # 공용 최소 러너
tests/test_slice.c  tests/test_dynarray.c  tests/test_arena.c
```

이 저장소에는 이미 최소 빌드가 있다. `Makefile`은 `tests/toolchain_smoke.c`(도구 체인이 C11과 엄격 경고로 동작하는지 확인하는 스모크 테스트) 하나를 빌드해 실행하는 `make check` 목표와, 같은 것을 **sanitizer** — 실행 중의 메모리 오류(AddressSanitizer)와 미정의 동작(UndefinedBehaviorSanitizer)을 검출하도록 컴파일러가 코드에 심어 주는 검사기 — 와 함께 빌드하는 `make sanitize` 목표를 갖고 있다. 시작 전에 이 두 파일을 열어 규칙을 읽어 둔다.

**직접 만들 것과 가져다 쓸 것을 구분한다.** 이 과제의 학습 대상은 세 모듈의 로직과 설계 결정이다. 빌드 배관과 테스트 기반 시설은 학습 대상이 아니므로 제공되는 것을 쓴다.

- Makefile: slice용 `make check`/`make sanitize` 규칙이 이미 있다. 과제 B·C를 시작할 때 그 규칙을 복사해 대상만 바꾼다.
- 테스트 러너: `tests/test_runner.h` 참고 구현을 그대로 사용한다. 계약은 "실패 시 파일·행·표현식 출력, 실패가 있으면 0이 아닌 종료 코드"이며, 커리큘럼 0단계의 "작은 테스트 러너"가 이것이다.
- 테스트: 모듈마다 테스트 스위트(`tests/test_slice.c` 등)가 제공된다. 처음에는 실패하는 상태이며, **전부 통과시키는 것이 구현의 완료 기준**이다. 스위트의 각 테스트는 아래 계약 문장 하나에 대응하므로, 테스트가 왜 실패하는지는 항상 계약에서 읽을 수 있다.

## 설계 계약: 별도 문서 대신 헤더 주석

공개 함수마다 헤더에 네 가지를 주석으로 적는다.

1. 입력과 출력
2. 소유권: 반환값·인자의 저장 공간을 누가 해제하는가
3. 유효 기간: 반환값이 무엇의 수명에 의존하는가
4. 실패 조건: 무엇이 실패를 일으키고, 실패 시 기존 상태는 어떻게 되는가

이 주석이 설계 제출을 갈음한다. 리뷰에서는 주석의 계약과 구현·테스트가 일치하는지를 본다.

네 항목을 템플릿처럼 기계적으로 채우지 않는다. **그 함수에 실제로 해당하는 항목만** 적는다. 소유권이나 수명이 걸리지 않는 순수 함수(`slice_eq`처럼 값을 읽고 bool을 돌려주는 것)는 한 줄이면 충분하고, 계약이 진짜 필요한 함수(`slice_from_cstr`의 유효 기간, `slice_sub`의 실패 시 out 불변)에 문장을 쓴다.

## 공통 규칙

- 할당 실패를 무시하지 않는다.
- 크기 계산에서 `size_t` overflow 가능성을 연산 **전에** 검사한다.
- 테스트가 내부 구현 세부사항에 의존하지 않게 한다.
- `make check`와 `make sanitize`를 모두 통과한다.

## 과제 A: StringSlice

소유하지 않는 문자열 뷰. 정의는 「C 수명과 소유권」 3절과 같다.

```c
typedef struct {
    const char *data;
    size_t length;
} StringSlice;
```

API와 계약. 이름은 이 그대로 쓴다(제공 테스트가 이 이름을 호출한다). 아래 문장 하나하나가 테스트 하나에 대응한다.

```c
StringSlice slice_from_cstr(const char *s);
/* NUL 종료 문자열 s 전체를 빌리는 슬라이스를 만든다.
   data는 s 자신이고 length는 strlen(s)다. 빈 문자열이면 length 0.
   반환 슬라이스는 s의 수명에 의존한다 — s가 사라지면 함께 무효 */

bool slice_eq(StringSlice a, StringSlice b);
/* 길이가 같고 모든 바이트가 같을 때만 true.
   길이가 다르면 한쪽이 다른 쪽의 접두사여도 false.
   둘 다 길이 0이면 data 포인터가 달라도 true */

bool slice_starts_with(StringSlice s, StringSlice prefix);
/* s의 처음 prefix.length 바이트가 prefix와 같으면 true.
   prefix가 s보다 길면 false. 빈 prefix는 어떤 s에 대해서도 true(빈 s 포함).
   s와 prefix가 같으면 true */

bool slice_sub(StringSlice s, size_t start, size_t length, StringSlice *out);
/* s의 [start, start+length) 구간을 out에 쓰고 true.
   start + length가 s.length를 넘으면 false — 이때 out은 건드리지 않는다.
   start == s.length, length == 0은 유효한 빈 구간(true).
   start + length의 덧셈이 size_t에서 감기는 경우도 false로 판정해야 한다 */

bool slice_parse_i64(StringSlice s, int64_t *out);
/* 십진 숫자 [0-9]만으로 이루어진 길이 1 이상의 슬라이스를 int64_t로 변환한다.
   허용: "0", "42", "007"(선행 0 허용, 값은 7), "9223372036854775807"(INT64_MAX).
   거부(false): 빈 슬라이스, 부호("-5", "+5" — Mini-C에서 부호는 리터럴이 아니라
   단항 연산자다), 숫자가 아닌 문자가 하나라도 있는 경우("12a", " 12"),
   INT64_MAX를 넘는 값("9223372036854775808", 20자리 수).
   실패 시 out은 건드리지 않는다.
   구현 주의: value * 10 + digit을 계산한 "뒤에" 초과를 확인하면 이미 미정의
   동작이 지나간 뒤다. 곱하기 "전에" 한계를 판정해야 한다 */
```

`slice_from_cstr`처럼 수명이 걸린 함수에는 헤더 주석에 유효 기간을 쓴다. `slice_eq`처럼 값만 읽는 함수는 한 줄이면 된다.

## 과제 B: 동적 배열

고정 크기 원소를 담는 동적 배열. 구조체 모양은 「C 수명과 소유권」 6절의 `TokenArray`(`data`, `length`, `capacity`)에 `element_size`를 더한 것이다. 제공 테스트가 `length`와 `capacity`를 직접 읽으므로 필드 이름은 바꾸지 않는다.

```c
typedef struct {
    void *data;
    size_t length;        /* 사용 중인 원소 수 */
    size_t capacity;      /* 할당된 칸 수 */
    size_t element_size;  /* 원소 하나의 바이트 수 */
} DynArray;
```

이 배열은 제네릭(`void *` + `element_size`)이다. 이것은 Mini-C 프로젝트의 결정이며, 특정 타입 전용 배열과 비교해 무엇을 얻고 잃는지를 헤더 주석에 적는다.

**할당 훅.** 모듈의 모든 할당과 재할당은 하나의 함수 포인터를 통해 나간다. 제공 테스트는 이 훅으로 할당 실패를 주입하고 할당 횟수를 센다.

```c
typedef void *(*DaReallocFn)(void *ptr, size_t new_size);
void da_set_realloc(DaReallocFn fn);
/* 이후 da_* 함수의 모든 할당·재할당은 fn을 통한다. fn은 realloc과 같은 계약을
   따른다(성공 시 새 포인터, 실패 시 NULL이고 기존 할당은 유효).
   NULL을 넘기면 기본값 realloc으로 돌아간다. da_destroy는 free를 호출하므로
   fn이 돌려주는 메모리는 free로 해제할 수 있어야 한다 */
```

API와 계약. 이름은 이 그대로 쓴다. 아래 문장 하나하나가 테스트 하나에 대응한다.

```c
bool da_init(DynArray *a, size_t element_size);
/* element_size가 0이면 false. 성공 시 length 0, capacity 0, data NULL이며
   할당은 하지 않는다 — 첫 push 또는 reserve에서 처음 할당한다(프로젝트 결정) */

void da_destroy(DynArray *a);
/* data를 해제하고 필드를 init 직후 상태(NULL, 0, 0)로 되돌린다.
   같은 배열에 두 번 호출해도 안전하다 */

bool da_push(DynArray *a, const void *element);
/* element가 가리키는 element_size바이트를 끝에 복사하고 length를 1 늘린다.
   복사이므로 push 뒤에 원본을 바꿔도 배열 안의 값은 바뀌지 않는다.
   항상 length <= capacity를 유지한다. 필요하면 성장한다.
   성장은 기하급수적이어야 한다: 원소 1000개를 push하는 동안 할당 훅 호출이
   40회를 넘지 않는다. 배율과 첫 capacity는 학습자가 정하고 이유를 주석에 적는다.
   실패(할당 실패 또는 크기 계산 overflow) 시 false이고 length, capacity,
   기존 내용은 모두 보존된다 */

void *da_at(const DynArray *a, size_t index);
/* index < length면 그 원소의 주소, 아니면 NULL(빈 배열은 항상 NULL).
   반환 포인터는 다음 da_push 또는 da_reserve 전까지만 유효하다 — 그 이유를
   「C 수명과 소유권」 6절의 용어로 주석에 적는다 */

bool da_reserve(DynArray *a, size_t min_capacity);
/* capacity >= min_capacity를 보장한다. length는 바꾸지 않는다.
   이미 충분하면 아무것도 하지 않고 true — 훅을 부르지 않고 data도 그대로.
   min_capacity * element_size가 size_t에서 넘치면 훅을 부르지 않고 false.
   할당 실패 시 false이고 length, capacity, 기존 내용은 보존된다 */
```

overflow 검사는 곱셈·덧셈을 수행하기 전에 해야 한다. overflow가 이미 일어난 작은 값으로 할당에 성공하면 실제 필요보다 작은 buffer에 쓰게 되므로, 이 검사는 최적화가 아니라 범위 안전 조건이다.

```c
if (element_size != 0 && count > SIZE_MAX / element_size) {
    return false;
}

if (additional > SIZE_MAX - length) {
    return false;
}
```

배열 구조체를 값으로 복사하면 heap buffer가 아니라 `data` 포인터만 복사되어 소유자가 둘이 되고, 양쪽이 `free`하면 double free가 된다. 복사 정책을 하나 정해 헤더 주석에 문서화한다: 단순 복사 금지, 기존 소유자를 비우는 move 연산 제공, 또는 buffer까지 복제하는 clone 연산 제공. 이 정책은 테스트하지 않고 리뷰에서 본다.

`realloc` 결과를 임시 포인터에 먼저 저장해야 하는 이유를 회고에 쓴다.

제공물: `src/dynarray.h`(구조체와 원형), `src/dynarray.c`(빈 스텁), `tests/test_dynarray.c`, Makefile 규칙. 스텁은 컴파일되지만 모든 테스트가 실패한다.

## 과제 C: Arena allocator

구조체와 세 동작의 의사코드는 [「C 수명과 소유권」 7절](../reference/c-memory-lifetimes.md)이 기준 문서다. 여기에 다시 적지 않는다. 이 과제에서 채울 것은 의사코드가 비워 둔 자리다. 구조체는 「C 수명과 소유권」 7절의 `ArenaBlock`과 `Arena`에 `block_size` 필드를 더한 것이며, 제공 헤더에 고정되어 있다(destroy 뒤 다시 쓸 수 있도록 블록 크기를 기억해야 한다).

**배경 — 정렬(alignment).** C의 모든 타입은 자기 객체가 놓일 주소에 대한 요구를 갖는다. 대개 "주소가 타입 크기의 배수여야 한다"는 형태이고, 요구값은 항상 2의 거듭제곱이며 `_Alignof(타입)`으로 얻는다(예: `_Alignof(int64_t)`는 보통 8). 잘못 정렬된 주소로 객체에 접근하는 것은 미정의 동작이다. `malloc`은 어떤 타입에도 맞는 정렬의 주소를 알아서 돌려주지만, 아레나처럼 큰 블록을 손으로 잘라 나눠 줄 때는 이 요구를 직접 맞춰야 한다. `arena_alloc`에 `align` 인자가 있는 이유다. 주의할 점이 하나 있다. `malloc`이 보장하는 정렬은 `_Alignof(max_align_t)`(이 환경에서 16)까지다. 그보다 큰 `align`은 블록 시작 주소 자체가 그 배수가 아닐 수 있으므로, 커서 **오프셋**이 아니라 **주소**를 정렬해야 한다.

**할당 훅.** 과제 B와 같은 방식이다. 모듈의 모든 할당은 `malloc_fn`, 모든 해제는 `free_fn`을 지난다. 블록 관리 구조체와 저장 공간을 따로 할당하든 한 번에 할당하든 상관없지만, 제공 테스트는 destroy 뒤 **할당 횟수와 해제 횟수가 같은지**를 센다.

```c
typedef void *(*ArenaMallocFn)(size_t size);
typedef void (*ArenaFreeFn)(void *ptr);
void arena_set_allocator(ArenaMallocFn malloc_fn, ArenaFreeFn free_fn);
/* 둘 다 NULL이면 기본값 malloc/free로 돌아간다 */
```

API와 계약. 이름은 이 그대로 쓴다. 아래 문장 하나하나가 테스트 하나에 대응한다.

```c
bool arena_init(Arena *a, size_t block_size);
/* block_size는 새 블록의 기본 저장 공간 크기(바이트). 0이면 학습자가 정한 기본값을 쓴다.
   block_size > SIZE_MAX / 2 이면 false(프로젝트 결정: 관리 정보를 더하면 넘칠 수 있는 크기).
   성공 시 first, current는 NULL이고 할당은 하지 않는다 — 첫 arena_alloc에서 첫 블록을 만든다 */

void *arena_alloc(Arena *a, size_t size, size_t align);
/* size바이트를 align의 배수인 주소에 할당해 돌려준다. 반환 주소는 arena_destroy 전까지
   유효하고, 그 사이 어떤 arena_alloc도 이미 돌려준 주소와 그 내용을 바꾸지 않는다.
   서로 다른 호출이 돌려준 구간은 겹치지 않는다. 내용은 초기화되지 않는다.
   size가 0이면 NULL. align이 0이거나 2의 거듭제곱이 아니면 NULL.
   align은 64까지 지원한다(_Alignof(max_align_t)보다 크므로 주소를 정렬해야 한다).
   size > SIZE_MAX / 2 이면 어떤 블록에도 들어갈 수 없으므로 훅을 부르지 않고 NULL(init의 상한과 같은 규칙).
   정렬 패딩이나 커서 전진의 덧셈이 size_t에서 넘치면 훅을 부르지 않고 NULL.
   블록 할당이 실패하면 NULL이고, 이미 돌려준 주소와 내용은 그대로다.
   size + 패딩이 block_size보다 큰 요청은 학습자가 정한 정책을 따른다: 전용 블록을
   만들어 성공하거나 NULL을 돌려준다. 어느 쪽이든 이미 돌려준 주소는 그대로여야 한다 */

void arena_destroy(Arena *a);
/* 모든 블록을 해제한다. 해제 횟수는 할당 횟수와 같다. 그 순간 이 아레나가 돌려준
   모든 주소가 동시에 무효가 된다. 끝나면 first, current가 NULL인 init 직후 상태이며
   block_size는 유지되므로 다시 arena_alloc할 수 있다. 두 번 호출해도 안전하다 */
```

설계할 것 세 가지. 각각의 선택과 이유를 헤더 주석에 적는다.

1. **정렬 계산**: 주소를 `align`의 배수로 올리는 식을 도출한다. 그 덧셈 자체가 overflow하는 경우를 먼저 판정한다.
2. **큰 요청 정책**: `size + 패딩`이 `block_size`보다 큰 요청을 어떻게 할지 정한다(그 요청 전용 블록을 만들어 연결 vs 실패 반환). 전용 블록을 만든다면 그 뒤 `current`를 어느 블록으로 둘지도 정한다.
3. **블록 크기**: `block_size == 0`일 때의 기본값을 정하고 이유를 적는다. AST 노드 하나가 수십 바이트, 함수 하나의 AST가 노드 수백 개라는 규모를 근거로 삼는다.

할당 함수 내부의 권장 순서는 다음과 같다.

1. 현재 블록의 커서 주소를 요청한 정렬에 맞춘다.
2. 정렬 계산 자체가 overflow하지 않았는지 확인한다.
3. 정렬된 위치부터 `size`바이트가 현재 블록에 들어가는지 확인한다.
4. 들어가면 주소를 반환하고 커서를 전진시킨다.
5. 부족하면 기존 블록을 이동하지 않고 새 블록을 연결한다. 새 블록의 저장 공간은 어떤 시작 주소에서도 `size`를 `align`에 맞춰 넣을 수 있는 크기여야 한다.

제공 테스트가 확인하는 invariant는 다음과 같다.

- 반환 주소가 요청한 정렬을 만족한다(align 1부터 64까지, 크기가 제각각인 할당을 섞어서).
- 블록 경계를 넘도록 연속 할당한 뒤, 이전에 받은 주소들에 써 둔 값이 그대로다(주소 안정성). 서로 다른 할당의 구간이 겹치지 않는다.
- size > SIZE_MAX / 2 이거나 크기 계산이 overflow하면 훅을 부르지 않는다.
- destroy 뒤 할당 횟수와 해제 횟수가 같다(누수 없음).

제공물: `src/arena.h`(구조체와 원형), `src/arena.c`(빈 스텁), `tests/test_arena.c`, Makefile 규칙. 스텁은 컴파일되지만 모든 테스트가 실패한다.

## 평가 질문

1. slice와 NUL 종료 문자열의 계약은 어떻게 다른가?
2. 동적 배열의 capacity를 두 배로 늘리는 전략의 분할 상환 비용은 무엇인가?
3. `new_capacity * element_size`에서 overflow를 어떻게 검사하는가?
4. arena가 개별 객체 해제를 지원하지 않아도 AST에 적합한 이유는 무엇인가?
5. arena 내부 block을 `realloc`으로 키우면 어떤 invariant가 깨지는가?

## 통과 기준

- 공개 API의 헤더 주석 계약(입력·출력, 소유권, 유효 기간, 실패 조건)이 모호하지 않고 구현과 일치한다.
- 정상·경계·실패 경로 테스트가 있다.
- `make check`가 엄격한 경고 없이 통과하고, `make sanitize`가 통과한다.
- 평가 질문에 새 예시를 들어 설명할 수 있다.
