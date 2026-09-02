# 00C. C 객체 수명과 소유권

컴파일러는 source buffer, token array, AST node, symbol, IR instruction처럼 서로를 포인터로 참조하는 객체를 많이 만든다. 이때 포인터에 주소가 들어 있다는 사실만으로는 안전하게 접근할 수 없다.

이번 강의의 핵심 문장은 다음과 같다.

> 포인터는 객체가 아니다. 포인터가 어떤 주소를 담고 있어도 그 주소의 객체가 아직 살아 있다는 보장은 없다.

목표는 다음과 같다.

- object, pointer, scope, storage duration, lifetime을 구분한다.
- C 타입에 나타나지 않는 ownership을 API 계약으로 표현한다.
- slice와 dynamic array의 수명 관계를 설명한다.
- `realloc` 이후 어떤 포인터가 무효가 되는지 판단한다.
- AST에 arena가 적합한 이유를 주소 안정성과 일괄 해제로 설명한다.

## 1. 포인터로 접근하려면 객체가 살아 있어야 한다

다음 코드에는 적어도 두 C object가 있다.

```c
int value = 42;
int *pointer = &value;
```

```text
pointer object                 value object
+----------------+            +----------+
| address 0x1000 | ---------->|    42    |
+----------------+            +----------+
```

- `value`는 정수 값을 저장하는 object다.
- `pointer`도 주소 값을 저장하는 별도의 object다.
- `*pointer`는 pointer가 가리키는 object에 접근하는 연산이다.

그 접근이 유효하려면 포인터가 null이 아닌 것만으로는 부족하다. 가리키는 object가 아직 존재해야 하고, 접근 주소가 그 object의 범위 안에 있어야 하며, 타입과 정렬 등 C의 접근 규칙도 만족해야 한다.

이미 해제된 heap object나 수명이 끝난 지역 배열의 주소도 0이 아닌 숫자로 남아 있을 수 있다. 따라서 `pointer != NULL`은 dangling pointer를 검출하지 못한다.

### 1.1 Scope, storage duration, lifetime, ownership

네 용어는 서로 다른 질문에 답한다.

| 용어 | 질문 | 예 |
|---|---|---|
| scope | 이 이름을 소스의 어디에서 사용할 수 있는가? | block 안의 지역 변수 이름 |
| storage duration | object의 저장 공간은 어떤 규칙으로 유지되는가? | automatic, static, thread, allocated |
| lifetime | 실행 중 이 object가 실제로 존재하는 기간은 언제인가? | block 진입부터 이탈까지 |
| ownership | 누가 최종 해제 책임을 지는가? | caller가 `free`해야 하는 반환값 |

Scope는 **이름**의 가시성에 관한 규칙이다. Lifetime은 **object**가 존재하는 시간에 관한 규칙이다.

```c
void count_call(void) {
    static int count;
    count += 1;
}
```

이름 `count`의 scope는 함수 block 안이지만 static object의 lifetime은 프로그램 실행 전체다. 이 예만으로도 scope와 lifetime이 같은 개념이 아님을 알 수 있다.

C11에는 static, thread, automatic, allocated storage duration이 있다. 일반적인 지역 변수와 매개변수는 automatic이고, `malloc` 계열로 얻은 object는 해제될 때까지 allocated storage duration을 가진다. 정확한 C11 용어는 공식 초안의 6.2.1과 6.2.4를 따른다. [WG14의 공개 C11 초안 N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf)

Ownership은 C 표준이 포인터 타입에 표시해 주는 성질이 아니다. 프로그램의 API가 “누가 언제 해제하는가”를 정하기 위해 세우는 계약이다.

## 2. 지역 배열을 가리키는 값을 반환하면 안 되는 이유

다음 함수는 `Slice` 구조체를 값으로 반환하지만 안전하지 않다.

```c
typedef struct {
    const char *data;
    size_t length;
} Slice;

Slice make_name(void) {
    char buffer[32] = "compiler";
    return (Slice){ .data = buffer, .length = 8 };
}
```

함수가 실행되는 동안에는 automatic object `buffer`가 살아 있다.

```text
buffer object:  [ c o m p i l e r \0 ... ]
                  ^
                  |
               Slice.data
```

Return 과정에서 복사되는 것은 `Slice`의 두 필드다.

```text
data   → buffer의 주소 값이 복사됨
length → 숫자 8이 복사됨
```

문자 배열 자체는 복사되지 않는다. 함수가 반환되어 block을 벗어나면 `buffer`의 lifetime이 끝난다. 반환된 구조체는 존재하지만 `data`로 접근할 살아 있는 문자 배열은 없다.

```text
returned Slice                 buffer lifetime ended
+------------------+          +--------------------+
| stale address, 8 | ------X  | no live char array |
+------------------+          +--------------------+
```

이 포인터로 문자를 읽으면 undefined behavior다. 이전 글자가 우연히 메모리에 남아 정상 출력되는 것처럼 보일 수 있지만, 성공한 테스트가 lifetime을 연장하지는 않는다.

핵심은 다음과 같다.

> 포인터를 포함한 구조체를 값으로 복사해도 pointee는 복사되지 않는다.

## 3. 안전한 API는 소유권 관계를 드러낸다

같은 결과를 안전하게 돌려주는 방법은 여러 가지다.

| 방식 | 예시 | 저장 공간의 owner | 결과의 유효 기간 |
|---|---|---|---|
| caller buffer | `bool write_name(char *out, size_t capacity);` | caller | caller가 buffer를 유지하는 동안 |
| owning heap result | `char *copy_name(void);` | 반환 후 caller | caller가 `free`할 때까지 |
| borrowed slice | `Slice name_part(const char *source, size_t length);` | source의 owner | source가 살아 있는 동안 |

어느 방식이 항상 우월한 것은 아니다.

- Caller buffer는 할당·해제 책임이 분명하지만 필요한 크기 전달 규칙이 필요하다.
- Heap result는 함수 밖에서도 오래 살 수 있지만 할당 실패와 `free` 책임을 다뤄야 한다.
- Borrowed slice는 복사가 없지만 원본이 모든 slice보다 오래 살아야 한다.

`const char *`의 `const`는 그 포인터를 통해 문자를 수정하지 않겠다는 뜻이다. 메모리를 소유한다거나 lifetime이 길다는 뜻은 아니다.

포인터를 주고받는 공개 API에는 최소한 다음 계약이 필요하다.

- 새 object를 할당하는가?
- 반환값은 owning인가 borrowed인가?
- 누가 어떤 함수로 해제하는가?
- Borrowed reference는 어느 owner보다 오래 사용할 수 없는가?
- 호출이 기존 포인터를 invalidated할 수 있는가?
- 실패했을 때 기존 object는 계속 유효한가?

예를 들어 compiler의 source API는 다음처럼 기록할 수 있다.

```text
source_load(path)
  returns: owning SourceBuffer
  caller must: source_destroy

token.lexeme
  ownership: borrowed range of SourceBuffer.bytes
  valid until: SourceBuffer is destroyed or moved
```

## 4. Slice는 데이터가 아니라 구간을 가리키는 값이다

문자열 slice는 보통 포인터와 길이의 쌍이다.

```c
typedef struct {
    const char *data;
    size_t length;
} StringSlice;
```

이 구조체만 보고 보장할 수 있는 것은 적다.

- `data`부터 `length`바이트가 논리적인 구간이다.
- 마지막에 NUL 문자가 있다고 보장하지 않는다.
- 문자를 소유한다고 보장하지 않는다.

두 slice가 같은 source buffer의 서로 다른 부분을 빌릴 수 있다.

```text
source:  "return answer;"
          01234567890123

slice A: [0, 6)  → "return"
slice B: [7, 13) → "answer"
```

`StringSlice`를 대입하거나 `memcpy`로 복사해도 문자 데이터는 복제되지 않는다. 포인터와 길이만 복사되므로 두 slice는 같은 owner에게 의존한다.

Token에는 raw pointer 대신 source offset을 저장할 수도 있다.

```c
typedef struct {
    size_t start;
    size_t length;
} SourceRange;
```

Raw pointer slice는 source buffer가 `realloc`으로 이동하면 즉시 무효가 된다. Offset은 그 자체가 옛 주소를 담지 않으므로 새 base에 `start`를 더해 다시 위치를 계산할 수 있다. 다만 source가 살아 있고 `start + length`가 범위 안이라는 조건은 여전히 필요하다.

## 5. `realloc`과 dynamic array

Dynamic array는 원소 수 `length`와 할당된 칸 수 `capacity`를 구분한다.

```c
typedef struct {
    Token *data;
    size_t length;
    size_t capacity;
} TokenArray;
```

Capacity가 부족하면 더 큰 allocation을 얻어야 한다. `new_size > 0`인 `realloc(old, new_size)`의 결과는 다음 두 경우로 나뉜다.

### 성공

새 allocation을 가리키는 포인터를 반환한다. 내용은 정해진 범위까지 보존되지만 반환 주소가 이전과 같을 수도, 달라질 수도 있다. 성공하면 이전 allocation의 lifetime은 끝난 것으로 보고 **반환된 포인터만 새 base로 사용한다.**

이전에 얻어 둔 다음 포인터들도 더는 사용하지 않는다.

```c
Token *old_base = array->data;
Token *old_third = &array->data[2];
```

`old_third`처럼 allocation 내부를 가리키는 **interior pointer**도 이전 allocation에 속한다. 이동한 원소의 주소를 자동으로 따라가지 않는다. 오래 보관해야 한다면 pointer 대신 index를 저장하고, growth 후 새 base에서 다시 계산하는 편이 안전하다.

### 실패

Null pointer를 반환하고 이전 allocation은 그대로 유효하다. 그래서 결과를 원래 필드에 바로 대입하면 안 된다.

```c
void *new_data = realloc(array->data, new_size);
if (new_data == NULL) {
    return false;  /* array->data는 여전히 유효하다. */
}
array->data = new_data;
```

우리 프로젝트는 `new_size == 0`을 `realloc`에 넘기지 않고 별도의 해제 경로로 처리한다. 크기 0에 관한 특수 규칙을 일반적인 growth 경로와 섞지 않기 위해서다. 이 절의 성공·실패 규칙은 C11 `realloc` 명세 7.22.3.5에 근거한다. [WG14 N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf)

### 5.1 크기 계산 overflow

Allocation 크기를 계산하기 전에 `size_t` 범위를 확인해야 한다.

원소 `count`개에 각 `element_size`바이트가 필요하다면, `element_size != 0`일 때 다음 조건을 먼저 검사한다.

```c
if (count > SIZE_MAX / element_size) {
    return false;
}
size_t bytes = count * element_size;
```

원소 수를 더할 때도 연산 전에 검사한다.

```c
if (additional > SIZE_MAX - length) {
    return false;
}
size_t needed = length + additional;
```

Overflow 후 작아진 크기로 allocation에 성공하면 실제로 필요한 것보다 작은 buffer에 쓰게 된다. 따라서 overflow 검사는 단순한 최적화가 아니라 메모리 안전 조건이다.

### 5.2 Owning container는 얕게 복사하지 않는다

`TokenArray` 구조체를 값으로 복사하면 heap buffer가 복제되는 것이 아니라 `data` 주소만 복사된다. 두 구조체가 모두 owner처럼 `free`하면 double free가 발생한다.

Owning container API는 다음 중 하나를 명확히 정해야 한다.

- 단순 복사를 금지하고 하나의 owner만 유지한다.
- ownership을 넘기는 move 함수를 제공한다.
- 원소와 buffer를 실제로 복제하는 clone 함수를 제공한다.

## 6. Arena는 많은 객체를 묶어 소유한다

AST node는 수가 많고 대부분 compilation이 끝날 때 함께 사라진다. 각각 `malloc`하고 해제하기보다 **arena allocator**가 큰 block을 소유하고 그 안에서 작은 구간을 나누어 줄 수 있다.

```text
arena block
+-----------+----------+-------------+
| AST node  | AST node | free space  |
+-----------+----------+-------------+
                       ^ cursor
```

한 번의 arena allocation은 다음 순서로 동작한다.

1. Cursor를 요청한 alignment에 맞춘다.
2. 정렬된 위치에서 `size`바이트가 현재 block에 들어가는지 overflow 없이 검사한다.
3. 들어가면 주소를 반환하고 cursor를 전진시킨다.
4. 부족하면 새 block을 연결하고 그 block에서 할당한다.

기존 block을 `realloc`해서 키우면 안 된다. 이미 반환한 AST node pointer가 많기 때문이다.

```text
AST root ──→ Node A ──→ Node B
             ^           ^
             모두 arena block 내부 주소
```

Block이 이동하면 root와 node 사이의 포인터가 한꺼번에 dangling pointer가 된다. 대신 새 block을 목록에 추가하면 기존 주소는 바뀌지 않는다.

Arena의 ownership 계약은 단순하다.

- Arena가 모든 block allocation을 소유한다.
- Arena가 반환한 개별 node pointer는 borrowed pointer다.
- 개별 node에 `free`를 호출하지 않는다.
- `arena_destroy`가 모든 block을 해제하면 모든 node pointer가 동시에 무효가 된다.

개별 object를 일찍 해제할 수 없다는 단점이 있지만, 수명이 거의 같은 AST node에는 잘 맞는다.

## 7. Compiler object의 수명을 함께 설계하기

Token의 lexeme이 source buffer를 빌리고, AST 이름도 source의 구간을 직접 참조한다고 가정하자.

```text
Compilation owns
├── SourceBuffer
├── TokenArray
├── AST Arena
├── IR Arena
└── Diagnostics

Token.lexeme ──borrows──→ SourceBuffer.bytes
AST Name     ──borrows──→ SourceBuffer.bytes
```

이 설계에서는 source buffer가 token과 AST보다 오래 살아야 한다. 안전한 정리 순서는 다음과 같다.

1. AST와 IR을 사용하는 분석·코드 생성을 끝낸다.
2. IR arena와 AST arena를 파괴한다.
3. Token array와 diagnostics가 소유한 저장 공간을 파괴한다.
4. Source buffer를 마지막에 파괴한다.

하지만 이 순서를 무조건 외워서는 안 된다. AST가 token object를 직접 가리키지 않고 필요한 source range를 복사했다면 token array는 parsing 직후 없앨 수도 있다. 반대로 AST가 token을 가리킨다면 token array도 AST보다 오래 살아야 한다.

먼저 실제 참조 관계를 그리고, **빌리는 쪽을 먼저 없애고 owner를 나중에 없앤다.** 상위 `Compilation` object가 모든 주요 자원을 소유하고 `compilation_destroy`에서 의존 관계의 역순으로 정리하면 계약을 중앙화할 수 있다.

## 8. C lifetime과 stack frame은 같은 말이 아니다

Automatic object를 흔히 “stack 변수”라고 부르지만 C 언어는 모든 지역 변수가 물리적 stack slot에 있어야 한다고 규정하지 않는다. 최적화된 지역 값은 register에만 존재하거나 아예 제거될 수 있다.

**Stack frame**은 함수 호출을 구현하기 위해 ABI와 compiler가 사용하는 실행상의 저장 영역이다. 함수에 따라 다음 정보 일부가 들어갈 수 있다.

- stack에 전달된 인자
- 복귀에 필요한 주소 정보
- 보존해야 할 register 값
- stack에 배치된 지역 변수
- register에 두지 못해 잠시 내린 temporary
- alignment padding

함수 이름이나 CPU의 전체 program counter 상태를 매 호출마다 frame에 저장해야 하는 것은 아니다. 어떤 정보가 register와 stack 중 어디에 놓이는지는 target ABI와 최적화 결과에 달려 있다.

따라서 지역 배열 반환이 잘못인 근본 이유는 “stack 메모리가 즉시 덮인다”가 아니라 **C object의 lifetime이 함수 반환과 함께 끝났기 때문**이다. 실제 bytes가 아직 남아 있는지는 언어상 접근 가능성과 관계없다.

## 9. 이해 점검

문서를 보지 않고 답한다. 답을 보내면 포인터 값이 아니라 object의 owner와 lifetime을 추적했는지를 기준으로 평가한다.

1. `int x; int *p = &x;`에서 object와 pointer value를 구분해 설명하라.
2. `pointer != NULL`이어도 역참조가 안전하지 않을 수 있는 경우를 두 가지 제시하라.
3. Scope와 lifetime이 다르다는 것을 `static` 지역 변수로 설명하라.
4. 지역 배열을 가리키는 `Slice`를 값으로 반환해도 안전해지지 않는 이유는 무엇인가?
5. Caller buffer, owning heap result, borrowed slice의 해제 책임을 비교하라.
6. `realloc`이 성공했을 때 이전 base pointer와 interior pointer를 사용하지 않아야 하는 이유는 무엇인가?
7. `new_capacity * element_size`와 `length + additional`의 overflow를 각각 어떻게 미리 검사하는가?
8. Arena가 기존 block을 `realloc`하지 않고 새 block을 연결해야 하는 이유는 무엇인가?
9. Token과 AST가 source slice를 보관할 때 source의 해제 시점을 어떻게 정해야 하는가?
10. Automatic object의 lifetime과 stack frame의 물리적 배치가 같은 개념이 아닌 이유는 무엇인가?

세 강의를 모두 마쳤다면 [기초 보강 재확인](../assignments/00b-foundation-recheck.md)으로 이동한다.
