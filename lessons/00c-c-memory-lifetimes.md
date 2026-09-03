# 00C. C 객체 수명과 소유권

이 강의는 포인터 문법, 구조체, `malloc`, `realloc`, `free`의 기본 사용법을 이미 안다고 가정한다. 여기서 다루려는 것은 메모리 함수를 다시 익히는 일이 아니라, 여러 객체가 서로를 포인터로 참조할 때 다음 질문에 답하는 방법이다.

- 지금 이 주소로 접근해도 되는가?
- 이 저장 공간은 누가 해제해야 하는가?
- 한 객체가 이동하거나 사라지면 어떤 포인터가 함께 무효가 되는가?
- compiler의 source, token, AST는 어떤 수명 관계를 가져야 하는가?

이 문서 전체에서 사용할 중심 사례는 다음과 같다.

```text
SourceBuffer owns source bytes
        ↑
        └── Token.lexeme borrows a range of those bytes
```

Token이 원문을 복사하지 않고 일부 구간만 가리키게 만들면 효율적이다. 대신 SourceBuffer가 먼저 사라지거나 내부 buffer가 이동하면 Token의 포인터는 더 이상 사용할 수 없다. 이 관계를 정확히 설명하는 것이 이번 강의의 출발점이다.

## 학습 목표

이 강의를 마치면 다음을 설명할 수 있어야 한다.

- 포인터 변수, 포인터 값, 포인터가 가리키는 객체를 구분한다.
- scope, storage duration, lifetime, ownership이 답하는 질문을 구분한다.
- owning object와 borrowed pointer의 수명 관계를 API 계약으로 표현한다.
- slice가 원본 buffer에 의존하는 이유를 설명한다.
- `realloc` 성공 후 이전 base pointer와 interior pointer를 사용하지 않아야 하는 이유를 설명한다.
- AST arena가 주소 안정성과 일괄 해제를 제공하는 방식을 설명한다.

## 1. 포인터 변수와 가리키는 객체는 별개다

다음 코드에는 적어도 두 C 객체가 있다.

```c
int value = 42;
int *pointer = &value;
```

```text
pointer variable              value object
+----------------+            +----------+
| pointer value  | ---------->|    42    |
+----------------+            +----------+
```

- `value`는 정수 값을 저장하는 객체다.
- `pointer`도 포인터 값을 저장하는 별도의 객체다.
- `&value`로 얻은 포인터 값은 `value`를 가리킨다.
- `*pointer`는 그 포인터 값이 가리키는 객체에 접근하는 연산이다.

따라서 정확한 핵심 문장은 다음과 같다.

> 포인터 변수도 C 객체다. 다만 포인터 변수의 수명과 그 값이 가리키는 객체의 수명은 서로 독립적이다.

포인터 변수에 0이 아닌 주소가 들어 있다고 해서 그 주소에 살아 있는 객체가 있다는 보장은 없다. 다음 조건은 서로 다르다.

```text
pointer != NULL
the pointed-to object is still alive
```

이미 `free`한 allocation이나 수명이 끝난 지역 배열의 주소도 포인터 값에 남아 있을 수 있다. 이런 포인터를 dangling pointer라고 한다. 주소의 숫자가 남아 있는지는 그 주소를 C 규칙에 따라 사용해도 되는지와 관계없다.

유효한 역참조에는 객체가 살아 있다는 조건 외에도 범위, 타입, 정렬과 같은 접근 규칙이 필요하다. 이번 강의에서는 그중에서도 **객체의 수명과 주소 안정성**에 집중한다.

## 2. 지역 배열을 가리키는 Slice를 반환하면 안 되는 이유

다음 함수는 `Slice` 구조체를 값으로 반환한다.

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

함수가 실행되는 동안에는 다음 객체들이 존재한다.

```text
buffer: [ c o m p i l e r \0 ... ]
          ^
          |
      Slice.data
```

함수가 반환할 때 복사되는 것은 `Slice`의 필드 값이다.

```text
data   : buffer를 가리키는 포인터 값이 복사됨
length : 숫자 8이 복사됨
```

`buffer`의 문자 32개가 반환 구조체 안으로 복사되는 것은 아니다. 함수가 반환되어 `buffer`의 lifetime이 끝나면 반환된 `Slice` 구조체는 남아 있어도 `data`가 가리킬 살아 있는 문자 배열은 없다.

```text
returned Slice                 buffer lifetime ended
+------------------+          +--------------------+
| old address, 8   | ------X  | no live char array |
+------------------+          +--------------------+
```

이 포인터로 문자를 읽으면 undefined behavior다. 이전 문자가 메모리에 남아 우연히 정상 출력될 수도 있지만, bytes가 남아 있는 현상은 객체의 lifetime을 연장하지 않는다.

> 포인터가 든 구조체를 값으로 복사해도, 포인터가 가리키는 객체까지 복사되지는 않는다.

### 2.1 관련 용어 정리

위 현상을 이해한 뒤에는 다음 용어를 구분할 수 있다.

| 용어 | 답하는 질문 | 예 |
|---|---|---|
| scope | 이 이름을 소스의 어디에서 사용할 수 있는가? | block 안의 지역 변수 이름 |
| storage duration | 저장 공간은 어떤 규칙으로 유지되는가? | automatic, static, thread, allocated |
| lifetime | 실행 중 객체가 실제로 존재하는 기간은 언제인가? | 지역 배열은 해당 block 실행이 끝날 때까지 |
| ownership | 누가 최종 해제 책임을 맡는가? | heap 반환값을 caller가 `free`함 |

Scope는 이름의 가시성이고 lifetime은 객체의 존재 기간이다. 예를 들어 다음 `count`라는 이름은 함수 안에서만 보이지만, static storage duration을 가진 객체는 프로그램 실행 동안 존재한다.

```c
void count_call(void) {
    static int count;
    count += 1;
}
```

일반적인 지역 변수와 매개변수는 automatic storage duration을 가진다. 동적 할당으로 얻은 저장 공간은 해제될 때까지 유지된다. Ownership은 이들과 달리 C 포인터 타입에 표시되는 성질이 아니라 프로그램이 정하는 설계 계약이다.

정확한 표준 용어가 필요할 때는 C11 초안의 6.2.1과 6.2.4를 참고할 수 있다. [WG14의 공개 C11 초안 N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf)

## 3. Ownership과 borrowing은 API 계약이다

동적 메모리를 다루는 API는 단순히 포인터 타입만 보여 주어서는 수명 관계를 알기 어렵다.

```c
char *load_text(const char *path);
```

이 선언만으로는 다음을 알 수 없다.

- 새 allocation을 반환하는가?
- 내부 저장 공간을 잠시 빌려주는가?
- 누가 어떤 함수로 해제해야 하는가?
- 다음 호출이 기존 반환값을 무효화하는가?

C에서는 이런 정보를 문서, 함수 이름, 자료 구조와 일관된 규칙으로 표현해야 한다.

```text
source_load(path)
  returns: owning SourceBuffer
  caller must: call source_destroy

token.lexeme
  kind: borrowed range of SourceBuffer.bytes
  valid until: SourceBuffer.bytes is freed, reallocated, or replaced
```

여기서 owner는 저장 공간의 최종 해제 책임을 가진다. Borrower는 그 공간을 가리키지만 해제하지 않는다. Borrowed pointer를 사용하는 모든 작업은 owner의 저장 공간이 사라지기 전에 끝나야 한다.

`const char *`의 `const`는 그 포인터를 통해 문자를 수정하지 않겠다는 뜻이다. 메모리를 소유한다거나 오래 살아 있다는 뜻은 아니다.

같은 문자열 결과도 서로 다른 계약으로 반환할 수 있다.

| 방식 | API 예 | 저장 공간의 owner | 결과가 유효한 동안 |
|---|---|---|---|
| caller buffer | `bool write_name(char *out, size_t capacity);` | caller | caller가 buffer를 유지하는 동안 |
| owning heap result | `char *copy_name(void);` | 반환 후 caller | caller가 `free`할 때까지 |
| borrowed slice | `Slice name_part(const char *source, size_t length);` | source의 owner | source의 저장 공간이 유효한 동안 |

어느 방식이 항상 우월한 것은 아니다. 중요한 것은 호출자와 구현자가 같은 계약을 이해하는 것이다.

## 4. Slice는 원본을 소유하지 않는 구간 표현이다

문자열 slice는 보통 포인터와 길이의 쌍이다.

```c
typedef struct {
    const char *data;
    size_t length;
} StringSlice;
```

이 구조체는 `data`부터 `length`바이트를 하나의 문자열 구간으로 취급한다는 계약을 표현한다. 구조체 자체만으로 다음 사항을 보장하지는 않는다.

- 그 범위에 살아 있는 객체가 있는가?
- `data + length`가 원본 범위 안인가?
- 마지막에 NUL 문자가 있는가?
- 누가 원본 저장 공간을 소유하는가?

예를 들어 두 token은 같은 SourceBuffer의 서로 다른 부분을 빌릴 수 있다.

```text
source:  "return answer;"
          01234567890123

token A: [0, 6)  -> "return"
token B: [7, 13) -> "answer"
```

`StringSlice`를 대입하거나 `memcpy`로 복사해도 문자 데이터는 복제되지 않는다. 포인터와 길이만 복사되므로 복사된 slice들도 같은 SourceBuffer에 의존한다. Borrowed value를 얕게 복사하는 것 자체는 잘못이 아니지만, 모든 복사본이 원본보다 먼저 사용을 끝내야 한다.

### 4.1 Raw pointer와 offset

Token이 원문 위치를 raw pointer 대신 offset으로 저장할 수도 있다.

```c
typedef struct {
    size_t start;
    size_t length;
} SourceRange;
```

둘의 차이는 주소 안정성이 필요할 때 드러난다.

- Raw pointer는 특정 시점의 실제 주소를 저장한다.
- Offset은 source 시작점으로부터의 논리적 위치를 저장한다.

SourceBuffer가 `realloc`으로 이동하면 이전 buffer 내부를 가리키던 raw pointer는 무효가 된다. Offset은 옛 주소를 저장하지 않으므로 새 base에 `start`를 더해 위치를 다시 계산할 수 있다.

물론 offset만 저장한다고 모든 문제가 사라지는 것은 아니다. SourceBuffer가 살아 있어야 하고, 내용과 위치 체계가 그대로 유지되어야 하며, `start`와 `length`가 범위 안인지도 확인해야 한다.

## 5. `realloc`은 주소 안정성을 깨뜨릴 수 있다

Dynamic array는 사용 중인 원소 수와 할당된 칸 수를 구분한다.

```c
typedef struct {
    Token *data;
    size_t length;
    size_t capacity;
} TokenArray;
```

Capacity가 부족하면 더 큰 allocation이 필요하다. 이때 중요한 질문은 단지 데이터가 보존되는지가 아니라, **기존 allocation을 가리키던 포인터를 계속 사용할 수 있는가**이다.

### 5.1 성공한 경우

`new_size > 0`인 `realloc(old, new_size)`이 성공하면 새 allocation을 가리키는 포인터를 반환한다. 내용은 정해진 범위까지 보존되지만 주소는 이전과 같을 수도 있고 달라질 수도 있다.

C의 수명 모델에서는 성공한 `realloc`이 이전 allocation을 끝내고 반환값으로 새 allocation을 제공한다고 생각해야 한다. 따라서 반환 주소가 우연히 이전과 같은 숫자여도, 이후에는 반환된 포인터만 새 기준으로 사용한다.

```c
Token *old_base = array->data;
Token *old_third = &array->data[2];
```

`old_base`뿐 아니라 `old_third`처럼 allocation 내부를 가리키는 interior pointer도 이전 allocation에 의존한다. 원소가 새 위치로 복사되더라도 옛 포인터가 새 원소의 주소를 자동으로 따라가지는 않는다.

동적 배열이 성장한 뒤에도 특정 원소를 다시 찾아야 한다면 장기간 pointer를 저장하는 대신 index를 저장하고 새 `array->data`에서 다시 계산하는 편이 안전하다.

### 5.2 실패한 경우

`realloc`이 실패하면 null pointer를 반환하고 기존 allocation은 그대로 유효하다. 따라서 결과를 원래 포인터에 바로 대입하면 안 된다.

```c
void *new_data = realloc(array->data, new_size);
if (new_data == NULL) {
    return false;  /* array->data와 기존 내용은 여전히 유효하다. */
}

array->data = new_data;
```

이 패턴은 두 규칙을 동시에 만족한다.

- 성공하면 반환된 포인터를 새 base로 사용한다.
- 실패하면 기존 배열을 잃지 않는다.

크기 0을 `realloc`에 전달할 때의 특수 규칙은 일반적인 growth 경로와 분리하는 편이 명확하다. 이 프로젝트에서는 크기 0을 별도의 해제 경로로 처리한다. 관련 표준 규칙은 C11 7.22.3.5에서 확인할 수 있다. [WG14 N1570](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf)

## 6. Arena는 주소가 안정적인 여러 객체를 함께 소유한다

AST node는 서로의 주소를 보관하는 경우가 많다.

```text
AST root --> Node A --> Node B
              ^           ^
              addresses stored in other nodes
```

모든 node를 하나의 동적 배열에 넣고 그 배열을 `realloc`으로 확장하면 기존 node의 주소가 바뀔 수 있다. 그러면 root와 node 사이에 이미 저장해 둔 포인터들이 한꺼번에 무효가 된다.

Arena allocator는 큰 block을 소유하고 그 안에서 작은 구간을 나누어 준다.

```text
arena block 1
+-----------+----------+-------------+
| AST node  | AST node | free space  |
+-----------+----------+-------------+

arena block 2
+-----------+------------------------+
| AST node  | free space             |
+-----------+------------------------+
```

현재 block이 부족할 때 기존 block을 `realloc`하지 않고 새 block을 목록에 연결한다. 그러면 이전 block의 주소는 변하지 않으므로 이미 반환한 node pointer도 arena를 파괴하기 전까지 안정적으로 유지할 수 있다.

Arena의 ownership 계약은 다음과 같다.

- Arena가 모든 block allocation을 소유한다.
- Arena가 반환한 node pointer는 arena의 저장 공간을 빌린다.
- 개별 node에 `free`를 호출하지 않는다.
- `arena_destroy`가 모든 block을 해제하면 모든 node pointer가 동시에 무효가 된다.

개별 객체를 일찍 해제하기 어렵다는 단점이 있지만, AST node처럼 대체로 한 compilation 동안 함께 사용되고 함께 사라지는 객체에는 잘 맞는다.

## 7. Compiler 객체의 수명은 참조 관계에서 결정한다

Token의 lexeme과 AST의 이름 node가 모두 SourceBuffer의 일부를 직접 가리킨다고 하자.

```text
Compilation owns
├── SourceBuffer
├── TokenArray
├── AST Arena
├── IR Arena
└── Diagnostics

Token.lexeme --borrows--> SourceBuffer.bytes
AST Name     --borrows--> SourceBuffer.bytes
```

이 설계에서 중요한 규칙은 다음과 같다.

> A가 B의 저장 공간을 빌린다면, A가 그 주소를 사용하는 모든 작업은 B의 lifetime이 끝나기 전에 완료되어야 한다.

따라서 위 설계에서는 token과 AST를 사용하는 동안 SourceBuffer가 살아 있어야 한다. 한 가지 안전한 정리 순서는 다음과 같다.

1. AST와 IR을 사용하는 분석과 코드 생성을 끝낸다.
2. IR arena와 AST arena를 파괴한다.
3. TokenArray와 Diagnostics가 소유한 저장 공간을 파괴한다.
4. SourceBuffer를 마지막에 파괴한다.

그러나 이 순서를 규칙처럼 외우면 안 된다. 실제 참조 관계가 바뀌면 가능한 해제 시점도 달라진다.

- AST가 Token 객체를 가리키지 않고 필요한 source range만 복사했다면 TokenArray는 parsing 직후 파괴할 수 있다.
- AST가 Token 객체 자체를 가리킨다면 TokenArray도 AST보다 오래 살아야 한다.
- AST가 문자열을 자체 arena로 복사한다면 그 문자열은 더 이상 SourceBuffer의 lifetime에 의존하지 않는다.

먼저 누가 무엇을 소유하고 누가 누구의 저장 공간을 빌리는지 그린 뒤 수명을 정해야 한다. 상위 `Compilation` 객체가 주요 자원을 소유하고 `compilation_destroy`에서 관계에 맞게 정리하면 이 계약을 한곳에 모을 수 있다.

## 8. 구현 과제를 위한 메모리 안전 조건

여기까지가 lifetime과 ownership의 핵심 모델이다. 다음 내용은 이 모델을 동적 배열과 arena로 구현할 때 추가로 지켜야 할 조건이다.

### 8.1 할당 크기 overflow

원소 `count`개에 각각 `element_size`바이트가 필요하다면 곱셈 전에 범위를 확인한다.

```c
if (element_size != 0 && count > SIZE_MAX / element_size) {
    return false;
}

size_t bytes = count * element_size;
```

원소 수를 더할 때도 덧셈 전에 확인한다.

```c
if (additional > SIZE_MAX - length) {
    return false;
}

size_t needed = length + additional;
```

Overflow가 발생한 뒤 작아진 값으로 allocation에 성공하면, 프로그램은 실제 필요한 크기보다 작은 buffer에 쓰게 된다. 따라서 이 검사는 최적화가 아니라 buffer의 범위를 보장하는 안전 조건이다.

### 8.2 Owning container의 얕은 복사

`TokenArray` 구조체를 값으로 복사하면 heap buffer가 복제되는 것이 아니라 `data` 포인터 값만 복사된다.

```text
array A ----+
            +--> same heap buffer
array B ----+
```

두 구조체가 모두 자신을 owner라고 생각하고 같은 buffer를 `free`하면 double free가 발생한다. Owning container는 다음 중 어떤 복사 정책을 사용하는지 정해야 한다.

- 단순 복사를 금지하고 owner를 하나만 유지한다.
- 기존 owner를 비우면서 ownership을 넘기는 move 연산을 제공한다.
- buffer와 원소를 실제로 복제하는 clone 연산을 제공한다.

C에는 자동 move가 없으므로 이 규칙 역시 API 계약과 구현으로 만들어야 한다.

### 8.3 Arena allocation의 조건

Arena에서 한 구간을 할당할 때는 다음 순서가 필요하다.

1. Cursor를 요청한 alignment에 맞춘다.
2. 정렬 계산 자체가 overflow하지 않았는지 확인한다.
3. 정렬된 위치부터 `size`바이트가 현재 block에 들어가는지 확인한다.
4. 들어가면 주소를 반환하고 cursor를 전진시킨다.
5. 부족하면 기존 block을 이동하지 않고 새 block을 연결한다.

이 조건들은 두 가지 invariant를 지키기 위한 것이다.

- 반환 주소가 요청한 정렬을 만족한다.
- 한 번 반환한 주소는 `arena_destroy` 전까지 바뀌지 않는다.

## 9. Lifetime과 stack frame은 같은 개념이 아니다

Automatic object를 흔히 stack 변수라고 부르지만, C 언어는 모든 지역 객체가 물리적인 stack slot에 있어야 한다고 규정하지 않는다. 최적화 결과에 따라 register에만 존재하거나 아예 제거될 수도 있다.

지역 배열의 주소를 반환하는 코드가 잘못된 근본 이유는 “함수 반환 직후 stack bytes가 덮이기 때문”이 아니다. 함수가 반환하면서 C 객체의 lifetime이 끝났기 때문이다. 실제 bytes가 잠시 남아 있는지는 언어상 접근 가능성과 관계없다.

Stack frame의 구체적인 구성과 register 보존 규칙은 네이티브 코드 생성 단계에서 target ABI와 함께 다룬다.

## 10. 전체 모델 정리

이 강의의 판단 순서는 다음과 같다.

1. 어떤 객체가 실제 저장 공간을 소유하는가?
2. 어떤 포인터가 그 저장 공간을 빌리는가?
3. Owner의 lifetime은 언제 시작하고 끝나는가?
4. 저장 공간이 해제되거나 `realloc`으로 교체될 수 있는가?
5. 그 전에 모든 borrowed pointer의 사용이 끝나는가?

핵심 관계를 compiler 사례에 적용하면 다음과 같다.

```text
SourceBuffer owns bytes
Token.lexeme borrows bytes
AST Arena owns blocks
AST node borrows arena storage
Compilation owns their top-level lifetimes
```

## 11. 이해 점검

문서를 보지 않고 다음 질문에 답한다. 주소의 숫자만 추적하지 말고 객체의 owner와 lifetime을 함께 설명한다.

1. `int x; int *p = &x;`에서 포인터 변수, 포인터 값, 가리키는 객체를 구분하라.
2. 지역 배열을 가리키는 `Slice`를 값으로 반환해도 안전해지지 않는 이유는 무엇인가?
3. Scope와 lifetime이 다르다는 것을 static 지역 변수로 설명하라.
4. Borrowed slice와 owning heap result는 누가 저장 공간을 해제하는가?
5. `realloc` 성공 후 옛 base pointer뿐 아니라 옛 buffer 내부를 가리키던 포인터도 사용하지 않아야 하는 이유는 무엇인가?
6. Raw pointer 대신 source offset을 저장하면 어떤 문제를 피할 수 있고, 어떤 수명 조건은 여전히 남는가?
7. Arena가 기존 block을 `realloc`하지 않고 새 block을 연결해야 하는 이유는 무엇인가?
8. Token과 AST가 SourceBuffer의 문자열 구간을 빌릴 때 SourceBuffer의 해제 시점은 어떻게 정해야 하는가?

세 강의를 모두 마쳤다면 [기초 보강 재확인](../assignments/00b-foundation-recheck.md)으로 이동한다.
