# 5단원: `if (1 < 2 && !false) return 7;` 조건과 타입 검사

이 단원이 끝나면 다음 프로그램이 컴파일되고, 실행 파일이 종료 코드 7로 끝납니다. 파일은 [`tests/golden/unit05/valid/target.mc`](../tests/golden/unit05/valid/target.mc)입니다.

```c
int main() {
    if (1 < 2 && !false) return 7;
    return 3;
}
```

4단원에서 렉서는 이 프로그램의 토큰을 모두 내게 되었습니다. 이 단원은 파서부터 코드 생성기까지 나머지를 만듭니다. 3단원까지 없던 일이 세 가지 생깁니다.

첫째, **값이 두 종류가 됩니다.** 지금까지 모든 식의 값은 정수였습니다. 이제 `1 < 2`의 값은 `true`입니다. 그러면 `1 + true` 같은 식을 쓸 수 있게 되는데, 명세는 이런 식을 허용하지 않습니다. 렉서도 파서도 이 식을 거부하지 못합니다. 거부하는 단계를 새로 만듭니다. 타입 검사기입니다.

둘째, **실행되지 않는 명령이 생깁니다.** 지금까지 생성한 어셈블리는 첫 줄부터 `ret`까지 모든 명령이 순서대로 실행되었습니다. `if`의 조건이 `false`이면 본문의 명령은 실행되면 안 됩니다. 명령을 건너뛰는 방법이 필요합니다.

셋째, **한쪽 피연산자를 계산하지 않는 연산자가 생깁니다.** `&&`는 왼쪽이 `false`이면 오른쪽을 계산하지 않습니다. 둘째와 같은 방법으로 만듭니다.

`if`는 원래 7단원의 내용입니다. 이 단원에 `else` 없는 `if`를 당겨 온 이유는 `bool` 값을 프로그램 밖에서 볼 방법이 `if`뿐이기 때문입니다. `main`은 `int`를 돌려주고, Mini-C에는 `bool`을 `int`로 바꾸는 방법이 없습니다. 그래서 `int main() { return 1 < 2 && !false; }`는 타입 오류입니다. `else`와 블록 `{ }`는 7단원에서 만듭니다.

이 단원은 두 부분입니다.

- **앞부분 (할 일 1--12):** 파서를 넓히고 타입 검사기를 만듭니다. 끝나면 거부되어야 하는 프로그램이 모두 올바른 단계와 위치에서 거부됩니다.
- **뒷부분 (할 일 13--21):** 코드 생성기를 넓힙니다. 끝나면 목표 입력이 실행됩니다.

## 할 일 목록

이 단원에서 할 일은 아래 표가 전부입니다. 위에서부터 하나씩 하면 되고, 본문에서 `▶ 할 일 N` 표시를 찾으면 그 번호의 설명이 있습니다. 표시가 없는 본문은 읽기만 하면 됩니다. "노트" 열에 ○가 있는 항목은 [`note/unit05.md`](../note/unit05.md)의 같은 번호 칸에 답을 씁니다.

| 번호 | 할 일 | 절 | 노트 | 예상 시간 |
|---|---|---|---|---|
| 1 | 4단원의 내용을 묻는 세 문제 풀기 | 1 | | 5분 |
| 2 | 목표 입력을 지금 컴파일러에 넣어 보기 | 2 | | 5분 |
| 3 | 새 노드의 데이터 모양 정하기 | 4 | ○ | 15분 |
| 4 | `ast.h`와 `dump.c` 고치기 | 4 | | 20분 |
| 5 | 파서에 `true`, `false`, `!`, 연산자 층 네 개 더하기 | 5.1 | | 40--60분 |
| 6 | 파서에 `if`와 문장 여러 개 더하기 | 5.2 | | 30분 |
| 7 | 목표 입력의 AST 확인하기 | 5.3 | | 5분 |
| 8 | 타입 검사 없이 `1 + true`를 실행해 보기 | 6.1 | | 10분 |
| 9 | 「트리 순회 해석기」 1--2절과 「타입 검사」 읽기 | 6.2 | | 40--50분 |
| 10 | 타입 검사기 예제 따라 치기 | 6.3 | | 20분 |
| 11 | 타입 검사기를 나머지 연산자와 `if`로 넓히기 | 6.4 | | 40--60분 |
| 12 | 중간 점검: 거부 테스트 54개 통과 | 6.5 | | - |
| 13 | `if`의 코드 생성 따라 치기 | 7.2 | | 20분 |
| 14 | 비교 연산자 여섯 개와 `!`의 코드 생성 | 7.3 | | 30분 |
| 15 | 「트리 순회 해석기」 3--4절 읽기 | 7.4 | | 15--20분 |
| 16 | `&&`와 `\|\|`의 코드 생성 | 7.4 | | 30--40분 |
| 17 | `make check`와 `make sanitize`를 모두 통과시키기 | 8 | | - |
| 18 | 내 컴파일러를 깨뜨릴 것 같은 테스트 두 개 추가하기 | 8 | | 20분 |
| 19 | 형식화 문제 풀기 | 9 | ○ | 30분 |
| 20 | 돌아보기 2--3문장 쓰기 | 10 | ○ | 5분 |
| 21 | 리뷰 요청하기 | 11 | | - |

이 단원부터 지난 단원 떠올리기와 실행 전 예측은 노트에 쓰지 않습니다. 문서 안의 객관식 **확인 문제**로 합니다. 머릿속으로 답을 고른 뒤 "답 보기"를 여세요. 노트에 쓰는 것은 설계 결정(할 일 3), 형식화의 두 문제, 돌아보기뿐입니다.

직접 짜는 할 일(5, 6, 11, 16)은 20--30분 안에 방향이 잡히지 않으면 접어 둔 힌트를 하나씩 여세요. 노트에 쓸 답은 채팅으로 말해도 됩니다. 그러면 노트에 옮겨 적어 드립니다.

## 0. 이 단원의 파일

| 파일 | 누가 | 이 단원에서 하는 일 |
|---|---|---|
| `src/ast.h`, `src/dump.c` | **학습자** | 새 노드와 연산자, 출력 갈래 |
| `src/parser.c`, `src/codegen.c` | **학습자** | 기능 추가 |
| `src/typecheck.c` | **학습자** (스텁 제공) | 타입 검사기. 지금은 모든 프로그램을 통과시키는 스텁입니다 |
| `src/typecheck.h` | 제공 | `typecheck` 함수의 계약 |
| `src/diag.h`, `src/diag.c` | 제공 | 단계 `STAGE_TYPE`을 더했습니다. 진단에 `error[type]`으로 찍힙니다 |
| `src/main.c` | 제공 | 파서 다음, 코드 생성기 앞에서 `typecheck`를 부르도록 고쳤습니다 |
| `Makefile` | 제공 | `src/typecheck.c`를 빌드에 더했습니다 |
| `tests/golden/unit05/` | 제공 | 골든 테스트 132개(`valid` 78개, `invalid` 54개). 1--4단원 테스트 110개도 함께 실행됩니다 |
| `note/unit05.md` | 틀 제공, 학습자가 채움 | 설계 결정, 형식화, 돌아보기 |

`src/lexer.h`, `src/lexer.c`는 이 단원에서 고치지 않습니다.

## 1. 지난 내용 떠올리기

**▶ 할 일 1.** 4단원 문서를 보지 않고 다음 세 문제의 답을 고릅니다.

**1-1.** 렉서는 입력 `a<==b`를 어떻게 자릅니까?

- ① `a` `<` `==` `b`. 뒤쪽 토큰이 길어지도록 자른다
- ② `a` `<=` `=` `b`. 왼쪽부터 읽으며 그 자리에서 가장 긴 토큰을 고른다
- ③ `<==`라는 토큰이 없으므로 오류를 낸다

**1-2.** `/*/`는 왜 닫힌 주석이 아닙니까?

- ① 주석을 연 `/*`의 `*`를, 주석을 닫는 `*/`의 `*`로 다시 쓸 수 없기 때문에
- ② 주석 안에는 글자가 하나 이상 있어야 하기 때문에
- ③ 주석 안에는 `/`가 올 수 없기 때문에

**1-3.** 표 기반 DFA(`src/symbol_dfa.c`)에서 "`&` 하나는 토큰이 아니다"는 어디에 적혀 있습니까?

- ① `class_of`가 `&`를 `C_OTHER`로 분류한다
- ② `next_state`에서 시작 상태의 `&` 칸이 `NO_STATE`이다
- ③ `accept_kind`에서 `&`를 하나 읽은 상태(`S_AND1`)의 값이 `TOK_EOF`이다

<details>
<summary>답 보기</summary>

- **1-1은 ②입니다.** 이 규칙의 이름이 최장 일치입니다. 렉서는 뒤를 내다보고 전체를 가장 좋게 자르지 않습니다. 지금 자리에서 가장 긴 것 하나를 고르고 다음 자리로 갑니다.
- **1-2는 ①입니다.** `/*`를 소비한 뒤 남은 글자는 `/` 하나입니다. 닫으려면 `*`와 `/`가 차례로 있어야 합니다. 닫히지 않은 주석의 오류 위치는 파일 끝이 아니라 주석을 연 `/`입니다. 사용자가 고칠 곳이 거기이기 때문입니다.
- **1-3은 ③입니다.** `&`를 읽으면 `S_AND1`로 가는 전이는 있습니다. 그 상태가 수락 상태가 아니라는 것이 "`&` 하나는 토큰이 아니다"입니다. 수락 상태를 한 번도 지나지 않고 멈추면 `symbol_dfa_match`는 0을 돌려줍니다.

</details>

## 2. 목표 입력과 지금 컴파일러

**▶ 할 일 2.** 목표 입력을 지금 컴파일러에 넣으면 어떻게 될지 먼저 고르고, 실행해서 확인합니다.

- ① 렉서가 `<`에서 오류를 낸다
- ② 파서가 `if`에서 오류를 낸다
- ③ 파서가 `<`에서 오류를 낸다
- ④ 컴파일되고, 실행하면 3이 나온다

```sh
make build/minic
build/minic tests/golden/unit05/valid/target.mc
```

<details>
<summary>답 보기</summary>

②입니다. 출력은 다음과 같습니다.

```text
tests/golden/unit05/valid/target.mc:2:5: error[parse]: expected 'return', found 'if'
```

렉서는 4단원에서 `if`, `<`, `&&`, `!`, `false`를 모두 토큰으로 내게 되었으므로 통과합니다. 여러분의 `parse_statement`는 첫 토큰으로 `return`만 기대합니다. 그래서 `{` 다음의 `if`에서 멈춥니다. `<`까지 가지 못합니다.

</details>

clang의 답도 확인해 둡니다. clang은 `true`, `false`를 알려면 `stdbool.h`가 필요해서 `-include stdbool.h`를 붙입니다. 테스트 하네스도 이렇게 합니다.

```sh
cc -x c -include stdbool.h tests/golden/unit05/valid/target.mc -o build/ref && ./build/ref; echo $?
```

7이 나옵니다.

## 3. 이 단원의 계약

제공한 테스트는 다음 문장들을 검사합니다. 구현하다가 "이 경우는 어떻게 해야 하지?" 싶으면 이 표로 돌아오세요.

| 번호 | 계약 | 검사하는 테스트의 예 |
|---|---|---|
| 1 | 식의 문법은 5.1절의 사다리입니다. 약하게 묶는 것부터 `\|\|`, `&&`, `==` `!=`, `<` `<=` `>` `>=`, `+` `-`, `*` `/` `%`, 단항 순서입니다. 이항 연산자는 모두 왼쪽 결합입니다 | `and_before_or`, `less_before_eq`, `eq_left_assoc`, `not_before_and` |
| 2 | 함수 본문은 문장 0개 이상입니다. 문장은 `return 식;`과 `if (식) 문장` 두 가지입니다 | `if_sequence`, `if_then_if_taken`, `return_after_return` |
| 3 | 식의 타입 규칙은 명세 6절의 연산자 표입니다. 표는 6.4절에 옮겨 두었습니다 | `add_bool_right`, `less_bool`, `eq_mixed`, `and_int_left`, `not_int` |
| 4 | `if`의 조건은 `bool`이어야 합니다. `return`의 식은 `int`여야 합니다 | `if_int`, `return_bool`, `return_logical` |
| 5 | 타입 규칙을 어긴 프로그램은 `error[type]`으로 거부합니다. 연산자의 피연산자 타입이 틀렸으면 위치는 **그 연산자 토큰**입니다 | `chained_less`, `neg_bool`, `eq_chain_mixed` |
| 6 | `if`의 조건이나 `return`의 식의 타입이 틀렸으면 위치는 **그 식 노드의 위치**입니다. 식이 `1 + 2`이면 `+`, `-1`이면 `-`, `(7)`이면 `7`입니다 | `if_arith`, `if_neg`, `if_paren_int`, `return_comparison` |
| 7 | 검사하는 순서는 소스에 나온 순서입니다. 문장은 위에서부터, `if`는 조건 다음에 본문, 연산자는 왼쪽 피연산자, 오른쪽 피연산자, 연산자 자신 순서입니다. 첫 오류를 보고하고 멈춥니다 | `left_error_first`, `inner_error_first`, `condition_before_body`, `error_after_return` |
| 8 | 비교는 부호 있는 64비트 비교입니다 | `less_is_signed`, `compare_wide`, `eq_wide` |
| 9 | `&&`와 `\|\|`는 왼쪽을 먼저 계산합니다. 왼쪽만으로 결과가 정해지면 오른쪽을 계산하지 않습니다 | `and_skips_rhs`, `or_skips_rhs`, `and_evaluates_rhs`, `lhs_evaluated_first` |
| 10 | `if`의 조건이 `false`이면 본문을 실행하지 않습니다 | `if_false`, `if_false_skips_body` |

5번과 6번은 3단원에서 정한 노드의 위치를 그대로 씁니다. 여러분의 파서는 이항 노드와 단항 노드의 위치를 연산자 토큰으로, 리터럴 노드의 위치를 그 리터럴 토큰으로 적고, 괄호는 노드를 만들지 않습니다. 그래서 두 계약 모두 "그 노드의 `pos`"입니다.

이 단원에서 다루지 않는 것이 두 가지 있습니다.

- `--ast`는 타입 검사를 하지 않습니다. 드라이버가 파서 다음에 바로 트리를 찍고 끝냅니다. 타입 오류가 있는 프로그램의 트리도 볼 수 있습니다.
- `int main() { if (false) return 1; }`처럼 `return`을 만나지 않고 본문이 끝날 수 있는 프로그램은 명세상 오류입니다. 10단원에서 거부합니다. 이 단원의 테스트에는 없습니다.

## 4. 데이터 모양

**▶ 할 일 3.** 다음 여섯 가지를 정해 노트에 한 줄씩 적습니다. 3단원에서 이항 노드를 정한 것과 같은 일입니다.

1. **bool 리터럴 노드.** `NodeKind`의 이름과 `as` 안의 필드.
2. **새 연산자의 이름.** `!`는 `UnaryOp`에, 비교 여섯 개(`<` `<=` `>` `>=` `==` `!=`)는 `BinaryOp`에 더합니다. 이름만 정하면 됩니다.
3. **`&&`와 `||`.** `BinaryOp`에 더할까요, 노드 종류를 따로 둘까요?
4. **`if` 노드.** `NodeKind`의 이름과 필드. 조건 식과 본문 문장이 필요합니다.
5. **문장 여러 개.** 함수 본문에 문장이 여러 개 올 수 있습니다. 지금 `as.function.body`는 문장 하나를 가리킵니다. 여러 개를 어떻게 이을까요?
6. **타입.** 타입 검사기는 `int`와 `bool`을 구분하는 열거형이 필요합니다. 이름과 둘 파일.

<details>
<summary>3번에 대한 생각</summary>

`&&`와 `||`는 문법에서는 다른 이항 연산자와 똑같이 생겼습니다. 다른 점은 실행입니다. `&&`는 왼쪽이 `false`이면 오른쪽을 계산하지 않습니다(계약 9번). 여러분의 코드 생성기에서 `NODE_BINARY`의 `case`는 "왼쪽 코드, `str`, 오른쪽 코드, `ldr`, 연산"이라는 틀을 모든 연산자에 씁니다. `&&`와 `||`는 이 틀을 쓸 수 없습니다.

| 선택 | 파서와 타입 검사기 | 코드 생성기 |
|---|---|---|
| `BinaryOp`에 더한다 | 기존 코드를 그대로 쓴다 | `NODE_BINARY`의 `case` 첫머리에서 `&&`, `\|\|`인지 보고 다른 코드로 간다 |
| 노드 종류를 따로 둔다 | `case`가 하나 늘어난다 | `case`가 따로 있어서 기존 틀과 섞이지 않는다 |

어느 쪽도 됩니다. 테스트는 구분하지 않습니다. 이 문서와 참고서의 예제 코드는 따로 둔 쪽(`NODE_LOGICAL`)으로 적었습니다.

</details>

<details>
<summary>5번에 대한 생각</summary>

| 방법 | 모양 | 따져 볼 점 |
|---|---|---|
| 다음 문장을 가리키는 포인터 | `struct Node`에 `Node *next;`를 둔다. `as.function.body`는 첫 문장을 가리키고, 마지막 문장의 `next`는 `NULL`이다 | 아레나 할당만으로 끝납니다. 순회는 `for (s = body; s != NULL; s = s->next)`입니다 |
| 포인터 배열 | 함수 노드가 `Node **items; size_t count;`를 가진다 | 배열을 할당하려면 문장의 개수를 먼저 알아야 합니다. 파싱하면서 `DynArray`에 모았다가 아레나로 복사해야 합니다 |

첫째 방법을 권합니다. 7단원의 블록도 같은 모양을 씁니다.

첫째 방법을 택하면 **`new_node`에서 `next`를 `NULL`로 초기화해야 합니다.** 아레나가 돌려주는 메모리에는 0이 들어 있다는 보장이 없습니다. 이 초기화를 빠뜨리면 일반 빌드(`make check`)는 통과하고 sanitizer 빌드(`make sanitize`)만 `0xbebebebebebebebe` 주소를 읽었다는 오류를 냅니다. 참조 구현에서 직접 확인한 동작입니다.

</details>

<details>
<summary>6번에 대한 생각</summary>

```c
typedef enum { TYPE_INT, TYPE_BOOL } Type;
```

지금 이 열거형을 쓰는 곳은 `src/typecheck.c`뿐입니다. 6단원에서 변수 선언 노드가 선언된 타입을 갖게 되므로 `src/ast.h`에 두기를 권합니다.

</details>

**▶ 할 일 4.** 정한 대로 `src/ast.h`를 고치고 빌드합니다. `-Wswitch` 오류가 고칠 곳을 알려 줍니다.

- `src/dump.c`의 `dump_node`에 새 노드의 갈래를 넣습니다. 함수 노드는 본문의 문장을 모두 찍어야 합니다. `if` 노드는 조건과 본문을 `depth + 1`로 찍습니다. 연산자 이름이 두 글자(`<=`, `&&`)가 되므로 `binary_operator_to_char`가 `char` 하나를 돌려주는 방식은 바꿔야 합니다.
- `src/codegen.c`의 `emit_expression`에는 새 `case`를 비워 둡니다. 7절에서 채웁니다.

**확인 4.** `int main() { if (true) return 1; return 2; }`에서 함수 본문에 이어진 문장은 몇 개입니까?

- ① 2개. `if` 문과 `return 2;`
- ② 3개. `if` 문, `return 1;`, `return 2;`

<details>
<summary>답 보기</summary>

①입니다. `return 1;`은 함수 본문의 문장이 아니라 `if` 노드의 본문입니다. `if` 노드가 필드로 가리킵니다. 함수 본문의 목록에는 `if` 문과 `return 2;` 두 개만 있습니다.

</details>

## 5. 파서

### 5.1 식

이 단원의 식 문법입니다. 명세 4절의 사다리에서 맨 위의 대입(6단원)과 `primary`의 이름·함수 호출(6, 9단원)을 뺀 것입니다. 3단원 문법에서 달라진 줄에 `←`를 붙였습니다.

```text
expression  = logical_or ;                                            ←
logical_or  = logical_and { "||" logical_and } ;                      ←
logical_and = equality { "&&" equality } ;                            ←
equality    = comparison { ( "==" | "!=" ) comparison } ;             ←
comparison  = term { ( "<" | "<=" | ">" | ">=" ) term } ;             ←
term        = factor { ( "+" | "-" ) factor } ;
factor      = unary { ( "*" | "/" | "%" ) unary } ;
unary       = ( "!" | "+" | "-" ) unary | primary ;                   ←
primary     = INT_LITERAL | "true" | "false" | "(" expression ")" ;   ←
```

「연산자 문법」 3절에서 읽은 사다리입니다. 아래 줄일수록 강하게 묶습니다.

**▶ 할 일 5.** `src/parser.c`에 이 문법을 구현합니다.

- `parse_primary`가 `true`와 `false`를 bool 리터럴 노드로 만듭니다.
- `parse_unary`가 `!`를 받습니다.
- 새 층 네 개를 함수로 만들고, `parse_expression`이 맨 위층을 부릅니다.
- 노드의 위치는 지금까지처럼 연산자 토큰입니다(계약 5, 6번).

새 층은 여러분이 3단원에서 짠 `parse_term`과 모양이 같습니다. 써 본 도구이므로 먼저 직접 짜 보세요.

<details>
<summary>힌트: 여섯 층의 차이</summary>

| 함수 | 피연산자를 얻으려고 부르는 함수 | 반복을 계속하는 토큰 |
|---|---|---|
| `parse_logical_or` (새로) | `parse_logical_and` | `\|\|` |
| `parse_logical_and` (새로) | `parse_equality` | `&&` |
| `parse_equality` (새로) | `parse_comparison` | `==`, `!=` |
| `parse_comparison` (새로) | `parse_term` | `<`, `<=`, `>`, `>=` |
| `parse_term` (있음) | `parse_factor` | `+`, `-` |
| `parse_factor` (있음) | `parse_unary` | `*`, `/`, `%` |

`binary_op_of`에는 새 토큰의 `case`를 더합니다.

</details>

<details>
<summary>같은 모양의 함수가 여섯 개인 것이 마음에 걸린다면</summary>

여섯 개를 그대로 두어도 됩니다. 테스트는 트리의 모양만 봅니다.

중복을 줄이고 싶으면 「파서 구현」([reference/parser-implementation.md](../reference/parser-implementation.md)) 2강의 방법을 쓸 수 있습니다. 층을 숫자로 바꾸고 함수 하나가 그 숫자를 인자로 받습니다. 결합력 표 전체는 2.7절에 있습니다. 선택 사항입니다.

</details>

**확인 5.1.** 세 문제입니다.

**(1)** `1 < 2 == true`는 어떻게 묶입니까?

① `(1 < 2) == true`  ② `1 < (2 == true)`

**(2)** `!false && false`는 어떻게 묶입니까?

① `!(false && false)`  ② `(!false) && false`

**(3)** `true || false && false`의 값은 무엇입니까?

① `true`  ② `false`

<details>
<summary>답 보기</summary>

- **(1)은 ①입니다.** `comparison`이 `equality`보다 아래 줄입니다. `parse_equality`가 피연산자를 `parse_comparison`에서 얻으므로, `==`를 보기 전에 `1 < 2`가 먼저 한 덩어리가 됩니다.
- **(2)는 ②입니다.** `unary`가 가장 아래 줄입니다. `!`는 바로 뒤의 `false`만 묶습니다. 값은 `true && false`, 즉 `false`입니다. ①로 묶으면 `true`가 됩니다. 테스트 `not_before_and`가 이 차이를 봅니다.
- **(3)은 ①입니다.** `&&`가 `||`보다 강하게 묶으므로 `true || (false && false)`입니다. `(true || false) && false`로 묶으면 `false`가 됩니다. 테스트 `and_before_or`가 이 차이를 봅니다.

</details>

### 5.2 문장

문장의 문법입니다.

```text
function  = "int" IDENT "(" ")" "{" { statement } "}" ;      ←
statement = "return" expression ";"
          | "if" "(" expression ")" statement ;              ←
```

달라진 점은 두 가지입니다. 함수 본문이 문장 하나에서 문장 0개 이상이 되었고, 문장에 `if`가 생겼습니다. `if`의 본문은 문장 하나이고, 그 문장이 다시 `if`일 수 있습니다.

**▶ 할 일 6.** `src/parser.c`를 고칩니다.

- `parse_statement`가 다음 토큰을 보고 `if` 문과 `return` 문을 가릅니다.
- `parse_function`이 `}`를 만날 때까지 문장을 읽어 할 일 3에서 정한 방법으로 잇습니다.
- 문장이 시작될 자리에 `return`도 `if`도 `}`도 아닌 토큰이 오면 그 토큰의 위치에 `error[parse]`를 냅니다.

<details>
<summary>힌트: 의사코드</summary>

```text
parse_statement:
    다음 토큰이 'if'이면 parse_if()
    아니면 지금까지의 return 문 코드

parse_if:
    'if' 를 기대하고 소비한다. 이 토큰의 위치가 노드의 위치다
    '(' 를 기대한다
    cond = parse_expression()
    ')' 를 기대한다
    body = parse_statement()
    if 노드(cond, body)를 만든다

parse_function 안에서 "{" 다음:
    first = NULL, last = NULL
    while 다음 토큰이 '}'가 아님:
        stmt = parse_statement()
        stmt가 NULL이면 NULL
        first가 NULL이면 first = stmt, 아니면 last->next = stmt
        last = stmt
    '}' 를 소비한다
    함수 노드의 body = first
```

`parse_if`와 `parse_statement`는 서로를 부릅니다. 2단원에서 `parse_expression`에 한 것처럼 전방 선언이 필요합니다.

입력이 `}` 없이 끝나면 `while`은 EOF 토큰에서 `parse_statement`를 부르고, 거기서 오류가 납니다. 1단원 테스트 `missing_rbrace`가 이 경우입니다.

</details>

### 5.3 트리 확인

**▶ 할 일 7.** 목표 입력의 트리가 어느 모양일지 먼저 고르고, `--ast`로 확인합니다.

- ① 함수 본문: `If(조건: And(Less(1, 2), Not(false)), 본문: Return(7))`, `Return(3)`
- ② 함수 본문: `If(조건: Less(1, And(2, Not(false))), 본문: Return(7))`, `Return(3)`
- ③ 함수 본문: `If(조건: And(Less(1, 2), Not(false)), 본문: Return(7))`, 그리고 `Return(3)`은 `If`의 둘째 본문

```sh
make build/minic
build/minic --ast tests/golden/unit05/valid/target.mc
```

<details>
<summary>답 보기</summary>

①입니다. `<`가 `&&`보다 강하게 묶으므로 `1 < 2`가 먼저 한 덩어리가 됩니다. `return 3;`은 `if`의 본문이 아니라 함수 본문의 둘째 문장입니다. `if`의 본문은 `)` 다음의 문장 하나, `return 7;`뿐입니다.

</details>

여기까지 하면 `make check`에서 5단원의 구문 오류 테스트 16개가 통과합니다. 나머지는 아직 실패합니다.

## 6. 타입 검사

### 6.1 타입 검사가 없는 컴파일러

**▶ 할 일 8.** 먼저 `src/codegen.c`에서 bool 리터럴의 `case` 하나만 채웁니다. `true`는 `x0`에 1을, `false`는 0을 넣습니다. `mov x0, #1`과 `mov x0, #0`입니다. 그다음 프로그램 두 개를 컴파일해 실행합니다.

```sh
make build/minic
printf 'int main() { return 1 + true; }\n' > /tmp/t1.mc
build/minic /tmp/t1.mc -o build/out.s && cc build/out.s -o build/prog && ./build/prog; echo $?
printf 'int main() { return true; }\n' > /tmp/t2.mc
build/minic /tmp/t2.mc -o build/out.s && cc build/out.s -o build/prog && ./build/prog; echo $?
```

종료 코드는 2와 1입니다. 두 프로그램 모두 오류 없이 컴파일되었습니다.

명세 6절에 따르면 둘 다 Mini-C 프로그램이 아닙니다. `+`의 피연산자는 `int`여야 하고, `int` 함수의 `return`에는 `int` 값이 와야 합니다. 그런데 렉서도 파서도 코드 생성기도 거부하지 않았습니다. 이것을 거부할 단계가 없기 때문입니다.

### 6.2 읽기

**▶ 할 일 9.** 다음 두 문서를 순서대로 읽습니다. 첫째 문서는 2절 끝의 확인 문제까지, 둘째 문서는 문서 끝의 확인 문제까지 풉니다.

| 순서 | 문서 | 범위 | 시간 |
|---|---|---|---|
| 1 | 「트리 순회 해석기」([reference/tree-walk-interpreter.md](../reference/tree-walk-interpreter.md)) | 1--2절 | 15--20분 |
| 2 | 「타입 검사」([reference/type-checking.md](../reference/type-checking.md)) | 전체 | 25--30분 |

첫째 문서는 "식의 값"을 함수 하나로 정의하고, `1 + true`에 값이 없는 이유를 보입니다. 둘째 문서는 그런 식을 실행하기 전에 찾아내는 방법을 설명합니다. 아래 6.3절에서 따라 칠 코드의 뼈대가 둘째 문서의 4절과 7절에 나옵니다.

### 6.3 예제: 3단원까지의 식을 검사하기

**▶ 할 일 10.** `src/typecheck.c`의 스텁을 지우고 아래 코드를 따라 칩니다. 이 코드는 3단원까지 있던 노드와 bool 리터럴만 검사합니다. 나머지는 할 일 11에서 직접 넣습니다.

코드의 각 부분은 「타입 검사」에서 본 것입니다.

| 부분 | 「타입 검사」의 절 |
|---|---|
| `check_expr`의 계약, 리터럴의 `case` | 4절 |
| 이항 노드의 `case`, `false`를 받으면 바로 `false`를 돌려주기 | 4절 |
| `check_stmt`, `return` 문의 규칙 | 7절 |

새 이름(`NODE_BOOL_LITERAL`, `Type`, `next`)은 할 일 3에서 정한 것으로 바꿉니다.

```c
/* 5단원: 타입 검사기. */
#include "typecheck.h"

static const char *type_name(Type t) {
    switch (t) {
        case TYPE_INT:
            return "int";
        case TYPE_BOOL:
            return "bool";
    }
    return "?";
}

/* 식 n의 타입을 *type에 적고 true를 돌려준다.
   타입 규칙을 어긴 곳을 만나면 진단을 내고 false를 돌려준다. */
static bool check_expr(const Node *n, Diag *diag, Type *type) {
    switch (n->kind) {
        case NODE_INT_LITERAL:
            *type = TYPE_INT;
            return true;
        case NODE_BOOL_LITERAL:
            *type = TYPE_BOOL;
            return true;
        case NODE_UNARY: {
            Type target;
            if (!check_expr(n->as.unary.target, diag, &target)) {
                return false;
            }
            /* 단항 +, -: 피연산자가 int여야 하고 결과도 int */
            if (target != TYPE_INT) {
                diag_error(diag, STAGE_TYPE, n->pos, "operand must be int, found %s",
                           type_name(target));
                return false;
            }
            *type = TYPE_INT;
            return true;
        }
        case NODE_BINARY: {
            Type lhs;
            Type rhs;
            if (!check_expr(n->as.binary.lhs, diag, &lhs)) {
                return false;
            }
            if (!check_expr(n->as.binary.rhs, diag, &rhs)) {
                return false;
            }
            switch (n->as.binary.op) {
                case BINARY_PLUS:
                case BINARY_MINUS:
                case BINARY_MULTIPLY:
                case BINARY_DIVIDE:
                case BINARY_REM:
                    /* 두 피연산자가 int여야 하고 결과도 int */
                    if (lhs != TYPE_INT || rhs != TYPE_INT) {
                        diag_error(diag, STAGE_TYPE, n->pos, "operands must be int, found %s and %s",
                                   type_name(lhs), type_name(rhs));
                        return false;
                    }
                    *type = TYPE_INT;
                    return true;
                default:
                    break;
            }
            break;
        }
        default:
            break;
    }
    /* 할 일 11에서 채울 노드와 연산자가 여기로 온다 */
    diag_error(diag, STAGE_TYPE, n->pos, "the type checker does not handle this yet");
    return false;
}

/* 문장 n이 타입 규칙을 지키면 true. 어긴 곳을 만나면 진단을 내고 false. */
static bool check_stmt(const Node *n, Diag *diag) {
    switch (n->kind) {
        case NODE_RETURN: {
            Type value;
            if (!check_expr(n->as.return_stmt.value, diag, &value)) {
                return false;
            }
            /* 함수가 int main 하나뿐이므로 return의 식은 int여야 한다 */
            if (value != TYPE_INT) {
                diag_error(diag, STAGE_TYPE, n->as.return_stmt.value->pos,
                           "return value must be int, found %s", type_name(value));
                return false;
            }
            return true;
        }
        default:
            break;
    }
    /* 할 일 11에서 채울 문장이 여기로 온다 */
    diag_error(diag, STAGE_TYPE, n->pos, "the type checker does not handle this yet");
    return false;
}

bool typecheck(const Node *program, Diag *diag) {
    /* 함수 본문의 문장을 소스에 나온 순서로 검사한다 */
    for (const Node *stmt = program->as.function.body; stmt != NULL; stmt = stmt->next) {
        if (!check_stmt(stmt, diag)) {
            return false;
        }
    }
    return true;
}
```

마지막 함수의 `for`는 문장을 `next`로 이었을 때의 모양입니다. 다르게 이었다면 그에 맞게 씁니다.

`return` 문의 진단 위치가 `n->pos`가 아니라 `n->as.return_stmt.value->pos`인 점을 보세요. 계약 6번대로 `return` 토큰이 아니라 식 노드의 위치입니다.

따라 친 뒤 6.1절의 두 프로그램을 다시 컴파일합니다.

```sh
make build/minic
build/minic /tmp/t1.mc
build/minic /tmp/t2.mc
```

이번에는 둘 다 거부됩니다. 위치는 각각 `+`와 `true`입니다.

```text
/tmp/t1.mc:1:23: error[type]: operands must be int, found int and bool
/tmp/t2.mc:1:21: error[type]: return value must be int, found bool
```

지금은 `<`, `&&`, `!`, `if`가 들어간 프로그램이 모두 `the type checker does not handle this yet`으로 거부됩니다. 할 일 11에서 고칩니다.

### 6.4 나머지 규칙

**▶ 할 일 11.** `check_expr`와 `check_stmt`를 넓혀 계약 3--7번을 지키게 합니다. 더할 것은 다섯 가지입니다.

| 더할 것 | 규칙 | 오류의 위치 |
|---|---|---|
| 단항 `!` | 피연산자가 `bool`, 결과는 `bool` | `!` 노드 |
| `<` `<=` `>` `>=` | 피연산자가 `int`, `int`, 결과는 `bool` | 연산자 노드 |
| `==` `!=` | 두 피연산자의 타입이 서로 같음, 결과는 `bool` | 연산자 노드 |
| `&&` `\|\|` | 피연산자가 `bool`, `bool`, 결과는 `bool` | 연산자 노드 |
| `if` 문 | 조건이 `bool`. 그다음 본문 문장을 검사 | 조건 식 노드 |

단항 `+`, `-`의 `case`는 지금 연산자를 구분하지 않고 `int`를 요구합니다. `!`를 넣으려면 `n->as.unary.op`로 갈라야 합니다.

진단 메시지의 문구는 자유입니다. 테스트는 단계와 위치만 봅니다.

다 넣은 뒤에는 **`default: break;` 세 곳을 지우고 빌드해 보세요.** 빠뜨린 `case`가 있으면 `-Wswitch`가 알려 줍니다. `check_expr`에 올 수 없는 노드(`NODE_FUNCTION`, `NODE_RETURN`, `if` 노드)는 `emit_expression`에서 한 것처럼 `case`를 나란히 적고 `break`합니다.

<details>
<summary>힌트: 이항 연산자를 세 묶음으로</summary>

이항 노드의 `switch`에서 연산자를 묶으면 `case`가 세 덩어리가 됩니다. 두 자식의 타입 `lhs`, `rhs`는 `switch` 앞에서 이미 구했습니다.

| 묶음 | 통과 조건 | `*type` |
|---|---|---|
| `+` `-` `*` `/` `%` (예제에 있음) | `lhs == TYPE_INT && rhs == TYPE_INT` | `TYPE_INT` |
| `<` `<=` `>` `>=` | `lhs == TYPE_INT && rhs == TYPE_INT` | `TYPE_BOOL` |
| `==` `!=` | `lhs == rhs` | `TYPE_BOOL` |

`&&`와 `||`를 `BinaryOp`에 넣었다면 넷째 묶음(`lhs == TYPE_BOOL && rhs == TYPE_BOOL`, 결과 `TYPE_BOOL`)이 됩니다. 노드를 따로 두었다면 `NODE_BINARY`와 같은 모양의 `case`를 하나 더 씁니다.

</details>

<details>
<summary>힌트: `if` 문의 의사코드</summary>

```text
check_stmt의 if 갈래:
    check_expr(조건)이 false이면 false
    조건의 타입이 bool이 아니면: 조건 식 노드의 위치에 진단, false
    check_stmt(본문)의 결과를 돌려준다
```

조건을 본문보다 먼저 검사합니다(계약 7번). 본문은 문장이므로 `check_expr`가 아니라 `check_stmt`를 부릅니다. `if` 안의 `if`도 이 재귀로 검사됩니다.

</details>

**확인 6.4.** 네 문제입니다.

**(1)** `if (1 < 2 < 3) return 1;`에서 오류가 보고되는 위치는 어디입니까?

① 첫째 `<`  ② 둘째 `<`  ③ `3`

**(2)** `if (true == false) return 1;`은 어떻게 됩니까?

① 타입 오류. `==`는 `int`끼리만 비교한다  ② 통과한다

**(3)** `if (1 + 2) return 1;`에서 오류가 보고되는 위치는 어디입니까?

① `if`  ② `1`  ③ `+`

**(4)** `return (1 + true) + (2 + false);`에서 보고되는 진단은 무엇입니까?

① 첫째 괄호 안의 `+` 하나  ② 두 괄호 안의 `+` 둘  ③ 가운데 `+` 하나

<details>
<summary>답 보기</summary>

- **(1)은 ②입니다.** 트리는 `(1 < 2) < 3`입니다. 첫째 `<`는 `int`, `int`라서 규칙을 지키고 타입은 `bool`입니다. 둘째 `<`의 왼쪽 자식이 `bool`이라서 규칙을 어깁니다. 테스트 `chained_less`입니다.
- **(2)는 ②입니다.** `==`의 규칙은 "두 피연산자의 타입이 서로 같다"입니다. `bool`과 `bool`은 같습니다. 테스트 `eq_bool_differ`가 이 프로그램을 실행합니다.
- **(3)은 ③입니다.** `1 + 2` 자체는 규칙을 지키고 타입은 `int`입니다. 어긴 것은 `if`의 규칙이고, 위치는 조건 식 노드의 위치입니다(계약 6번). 이항 노드의 위치는 연산자 토큰이므로 `+`입니다. 테스트 `if_arith`입니다.
- **(4)는 ①입니다.** 왼쪽 피연산자를 먼저 검사합니다. 첫째 괄호 안의 `+`에서 진단을 내고 `false`를 돌려주면, 가운데 `+`는 진단 없이 `false`를 돌려줍니다. 오른쪽 괄호는 검사하지 않습니다. 테스트 `left_error_first`입니다.

</details>

### 6.5 중간 점검

**▶ 할 일 12.** 5단원의 거부 테스트 54개가 모두 통과하는지 확인합니다. `make check` 전체는 아직 실패합니다. 코드 생성기가 남았기 때문입니다. 거부 테스트 가운데 실패한 것의 수만 셉니다.

```sh
make check 2>&1 | grep -c '^FAIL tests/golden/unit05/invalid'
```

0이 나와야 합니다. 0이 아니면 숫자 대신 목록을 봅니다.

```sh
make check 2>&1 | grep -A2 '^FAIL tests/golden/unit05/invalid'
```

실패한 테스트는 직접 실행해서 진단의 단계와 위치를 `.expect` 파일과 비교하세요.

```sh
build/minic tests/golden/unit05/invalid/chained_less.mc
cat tests/golden/unit05/invalid/chained_less.expect
```

## 7. 코드 생성

### 7.1 `bool` 값을 레지스터에 두는 방법

할 일 8에서 `true`를 1로, `false`를 0으로 넣었습니다. 이것을 약속으로 정합니다. 이 과정의 설계 결정입니다.

> **타입이 `bool`인 식의 코드는 `x0`에 1(`true`) 또는 0(`false`)을 남긴다.**

3단원의 약속("식의 코드는 값을 `x0`에 남기고 스택을 처음 높이로 돌려놓는다")에 한 줄이 더해진 것입니다. 이 절에서 만드는 모든 코드가 이 약속을 지켜야 합니다. 그리고 `cbz`나 `eor`처럼 `bool` 값을 받아 쓰는 코드는 값이 0 또는 1이라고 가정하고 짭니다.

### 7.2 `if`: 명령을 건너뛰기

`if (false) return 1; return 2;`가 실행되면 `return 1;`의 명령은 실행되지 않아야 합니다. 3단원에서 쓴 명령 하나가 이 일을 합니다.

| 명령 | 하는 일 |
|---|---|
| `cbz x0, L` | `x0`이 0이면 레이블 `L`로 건너뜁니다. 0이 아니면 다음 명령으로 갑니다 |

3단원에서는 나누는 수가 0일 때 `Lrt_div0`으로 건너뛰는 데 썼습니다. `if`에서는 조건의 값이 0(`false`)일 때 본문 뒤로 건너뛰는 데 씁니다.

```text
    <조건의 코드>            조건의 값이 x0에 있다. 1 또는 0이다
    cbz  x0, Lendif_0        0이면 본문 뒤로 건너뛴다
    <본문의 코드>
Lendif_0:
    <다음 문장의 코드>
```

레이블 이름은 프로그램 안에서 하나뿐이어야 합니다. `if`가 두 개인데 둘 다 `Lendif`라는 이름을 쓰면 어셈블러가 같은 레이블이 둘이라고 거부합니다(3단원 6.3절의 힌트 2). 그래서 이름 끝에 번호를 붙이고, 레이블을 쓸 때마다 번호를 1씩 늘립니다.

**▶ 할 일 13.** `src/codegen.c`의 `emit_statement`를 다음 코드로 바꿉니다. `next_label`은 `emit_expression`보다 **위에** 둡니다. 7.4절에서 `emit_expression`도 이 변수를 씁니다.

```c
/* 레이블 번호. 쓸 때마다 1씩 늘려서 이름이 겹치지 않게 한다. */
static int next_label;
```

```c
static void emit_statement(const Node *n, FILE *out) {
    if (n->kind == NODE_IF) {
        int label = next_label;
        next_label += 1;
        emit_expression(n->as.if_stmt.cond, out);         /* 조건의 값이 x0에 있다 */
        fprintf(out, "\tcbz\tx0, Lendif_%d\n", label);     /* 0이면 본문 뒤로 건너뛴다 */
        emit_statement(n->as.if_stmt.then_stmt, out);      /* 본문 */
        fprintf(out, "Lendif_%d:\n", label);               /* 본문 뒤 */
        return;
    }
    /* return 문: 값을 x0에 두고 호출자에게 돌아간다. */
    emit_expression(n->as.return_stmt.value, out);
    fputs("\tret\n", out);
}
```

`NODE_IF`, `if_stmt`, `cond`, `then_stmt`는 할 일 3에서 정한 이름으로 바꿉니다.

번호를 지역 변수 `label`에 먼저 옮겨 두는 점을 보세요. 본문이 다시 `if`이면 본문의 코드를 내는 동안 `next_label`이 늘어납니다. `cbz`와 `Lendif_%d:`가 같은 번호를 쓰려면 본문을 내기 전에 번호를 정해 둬야 합니다.

두 곳을 더 고칩니다.

- `emit_function`이 함수 본문의 문장을 모두 차례로 냅니다. 지금은 첫 문장 하나만 냅니다.
- `codegen` 함수 첫머리에서 `next_label = 0;`으로 시작합니다.

고친 뒤 `if (false) return 1; return 2;`를 컴파일합니다.

```sh
make build/minic
build/minic tests/golden/unit05/valid/if_false.mc
```

참조 구현의 출력은 다음과 같습니다. 여러분의 출력도 명령의 순서가 같아야 합니다.

```asm
_main:
    mov  x0, #0              // false
    cbz  x0, Lendif_0
    mov  x0, #1              // return 1;
    ret
Lendif_0:
    mov  x0, #2              // return 2;
    ret
```

이 코드를 실행하면 명령은 이 순서로 실행됩니다.

| 순서 | 실행되는 명령 | 결과 |
|---|---|---|
| 1 | `mov x0, #0` | `x0` = 0 |
| 2 | `cbz x0, Lendif_0` | `x0`이 0이다. `Lendif_0`으로 건너뛴다 |
| 3 | `mov x0, #2` | `x0` = 2 |
| 4 | `ret` | 종료 코드 2 |

`mov x0, #1`과 그 아래의 `ret`은 파일에 있지만 실행되지 않았습니다.

조건이 `true`인 `if_true.mc`에서는 1번이 `mov x0, #1`입니다. 2번의 `cbz`는 `x0`이 0이 아니므로 건너뛰지 않고, 바로 아래의 `mov x0, #1`, `ret`이 실행되어 종료 코드가 1입니다.

두 테스트를 실행해 확인합니다.

```sh
build/minic tests/golden/unit05/valid/if_false.mc -o build/out.s && cc build/out.s -o build/prog && ./build/prog; echo $?
build/minic tests/golden/unit05/valid/if_true.mc -o build/out.s && cc build/out.s -o build/prog && ./build/prog; echo $?
```

2와 1이 나옵니다.

<details>
<summary>파일 전체에서 보이는 변수가 마음에 걸린다면</summary>

`next_label`은 `src/codegen.c` 안의 모든 함수가 읽고 쓰는 변수입니다. 지금 크기에서는 문제가 없습니다. 렉서의 `Lexer`, 파서의 `Parser`처럼 `out`과 `next_label`을 구조체 하나에 넣고 모든 `emit_` 함수가 그 포인터를 받게 바꿀 수도 있습니다. 함수의 인자를 모두 고쳐야 하므로 선택 사항입니다.

</details>

**확인 7.2.** 두 문제입니다.

**(1)** 위 어셈블리에서 `mov x0, #1`은 언제 실행됩니까?

① 컴파일할 때  ② 조건의 값이 1일 때  ③ 항상

**(2)** `if`가 두 개인 프로그램에서 두 `if`가 모두 `Lendif_0`이라는 이름을 쓰면 어떻게 됩니까?

① 어셈블러가 같은 레이블이 두 번 정의되었다고 거부한다  ② 어셈블은 되고, 실행하면 값이 틀린다

<details>
<summary>답 보기</summary>

- **(1)은 ②입니다.** 컴파일러는 `mov x0, #1`이라는 글자를 출력할 뿐 실행하지 않습니다. 실행 파일이 실행될 때 `cbz`가 건너뛰지 않으면 실행됩니다. 조건이 `false`인 프로그램에서도 이 명령은 파일에 들어 있습니다.
- **(2)는 ①입니다.** 한 파일에서 같은 레이블은 한 번만 정의할 수 있습니다. 3단원에서 `Lrt_div0:`을 한 번만 내보낸 것과 같은 이유입니다. 테스트 `if_sequence`와 `many_labels`가 `if`를 여러 개 씁니다.

</details>

### 7.3 비교: `cmp`와 `cset`

`1 < 2`의 코드는 `x0`에 1을 남겨야 하고, `2 < 1`의 코드는 0을 남겨야 합니다. 명령 두 개로 합니다.

| 명령 | 하는 일 |
|---|---|
| `cmp x1, x0` | `x1`과 `x0`을 비교하고, 결과(같다, 작다, 크다)를 CPU의 상태 플래그에 적어 둡니다. 레지스터는 바꾸지 않습니다 |
| `cset x0, lt` | 직전 비교의 결과가 "작다"이면 `x0`에 1을, 아니면 0을 넣습니다 |

`cmp`는 비교만 하고, `cset`이 그 결과를 1 또는 0으로 바꿉니다. `cset`의 둘째 자리에는 어떤 결과를 물을지 적습니다.

| Mini-C 연산자 | `cset`에 적는 조건 | 뜻 |
|---|---|---|
| `<` | `lt` | less than |
| `<=` | `le` | less than or equal |
| `>` | `gt` | greater than |
| `>=` | `ge` | greater than or equal |
| `==` | `eq` | equal |
| `!=` | `ne` | not equal |

이 여섯 조건은 두 값을 **부호 있는** 정수로 보고 비교합니다(계약 8번). 부호 없는 정수로 보는 조건(`lo`, `hi` 등)은 따로 있고, 이 과정에서는 쓰지 않습니다.

피연산자의 순서는 3단원과 같습니다. 이항 노드의 틀이 `ldr x1, [sp], #16`까지 실행하면 왼쪽 값이 `x1`에, 오른쪽 값이 `x0`에 있습니다. `cmp x1, x0`은 "왼쪽을 오른쪽과 비교"입니다.

**▶ 할 일 14.** `emit_expression`의 이항 연산자 `switch`에 `<`의 `case`를 넣습니다. 연산자 이름은 할 일 3에서 정한 것으로 바꿉니다.

```c
            case BINARY_LESS:
                fputs("\tcmp\tx1, x0\n", out);
                fputs("\tcset\tx0, lt\n", out);
                break;
```

그다음 나머지 다섯 연산자의 `case`를 위 표를 보고 채웁니다.

단항 `!`도 넣습니다. 피연산자의 값은 약속대로 1 또는 0입니다. 1을 0으로, 0을 1으로 바꾸면 됩니다.

| 명령 | 하는 일 |
|---|---|
| `eor x0, x0, #1` | `x0`의 맨 아래 비트를 뒤집습니다. 0은 1이 되고 1은 0이 됩니다 |

`eor`은 exclusive or(배타적 논리합)입니다. 1과 배타적 논리합을 하면 맨 아래 비트만 뒤집힙니다.

`if (1 < 2) return 1; return 0;`을 컴파일해 봅니다.

```sh
make build/minic
build/minic tests/golden/unit05/valid/lt_true.mc
```

```asm
_main:
    mov  x0, #1
    str  x0, [sp, #-16]!
    mov  x0, #2
    ldr  x1, [sp], #16
    cmp  x1, x0
    cset x0, lt
    cbz  x0, Lendif_0
    mov  x0, #1
    ret
Lendif_0:
    mov  x0, #0
    ret
```

실행을 따라갑니다.

| 순서 | 실행되는 명령 | `x0` | `x1` | 비고 |
|---|---|---|---|---|
| 1 | `mov x0, #1` | 1 | | 왼쪽 값 |
| 2 | `str x0, [sp, #-16]!` | 1 | | 왼쪽 값을 맡긴다 |
| 3 | `mov x0, #2` | 2 | | 오른쪽 값 |
| 4 | `ldr x1, [sp], #16` | 2 | 1 | 왼쪽 값을 찾아온다 |
| 5 | `cmp x1, x0` | 2 | 1 | 1과 2를 비교한다. 결과는 "작다" |
| 6 | `cset x0, lt` | 1 | 1 | "작다"가 맞으므로 `x0` = 1 |
| 7 | `cbz x0, Lendif_0` | 1 | 1 | 0이 아니다. 건너뛰지 않는다 |
| 8 | `mov x0, #1` | 1 | 1 | |
| 9 | `ret` | | | 종료 코드 1 |

6번이 끝난 시점에 `1 < 2`의 값 `true`가 약속대로 `x0`에 1로 있습니다. 7번의 `cbz`는 그 값이 어떤 식에서 나왔는지 모릅니다. `x0`이 0인지만 봅니다.

**확인 7.3.** 세 문제입니다.

**(1)** `cmp x1, x0` 다음에 `cset x0, gt`를 쓰면 어느 Mini-C 연산입니까?

① 왼쪽 `>` 오른쪽  ② 오른쪽 `>` 왼쪽

**(2)** `-1 < 1`을 부호 없는 조건으로 비교하면 결과는 무엇입니까?

① `true`  ② `false`

**(3)** `!`를 `neg x0, x0`으로 구현하면 `if (!true) return 1; return 0;`의 종료 코드는 무엇입니까?

① 0  ② 1

<details>
<summary>답 보기</summary>

- **(1)은 ①입니다.** `x1`이 왼쪽 값이고 `cmp x1, x0`은 `x1`을 `x0`과 비교합니다. `gt`는 "`x1`이 `x0`보다 크다"입니다.
- **(2)는 ②입니다.** -1은 64비트가 모두 1인 값입니다. 부호 없는 정수로 읽으면 가장 큰 수(18446744073709551615)라서 1보다 큽니다. 테스트 `less_is_signed`가 이 실수를 잡습니다.
- **(3)은 ②입니다.** `true`는 1이고 `neg`는 -1을 만듭니다. -1은 0이 아니므로 `cbz`는 건너뛰지 않고, `return 1;`이 실행됩니다. `!true`가 `true`처럼 동작합니다. `bool` 식의 코드가 0과 1만 남겨야 한다는 약속을 어긴 결과입니다. 테스트 `not_true`가 잡습니다.

</details>

### 7.4 `&&`와 `||`: 오른쪽을 건너뛰기

**▶ 할 일 15.** 「트리 순회 해석기」([reference/tree-walk-interpreter.md](../reference/tree-walk-interpreter.md))의 3--4절을 읽고 끝의 확인 문제를 풉니다. `&&`와 `||`가 다른 연산자와 무엇이 다른지, 왜 오른쪽을 계산하지 않아야 하는지가 거기 있습니다.

**▶ 할 일 16.** `&&`와 `||`의 코드 생성을 구현합니다. 계약은 9번입니다.

- 왼쪽 피연산자의 코드가 먼저 실행됩니다.
- `&&`: 왼쪽 값이 `false`이면 결과는 `false`이고, 오른쪽 피연산자의 코드는 실행되지 않습니다. 왼쪽 값이 `true`이면 결과는 오른쪽 값입니다.
- `||`: 왼쪽 값이 `true`이면 결과는 `true`이고, 오른쪽 피연산자의 코드는 실행되지 않습니다. 왼쪽 값이 `false`이면 결과는 오른쪽 값입니다.
- 결과는 약속대로 `x0`에 1 또는 0으로 남습니다. 스택은 처음 높이로 돌아옵니다.

7.2절에서 `if`에 쓴 도구(번호 붙인 레이블, `cbz`)를 그대로 씁니다. 처음 보는 명령은 하나입니다.

| 명령 | 하는 일 |
|---|---|
| `cbnz x0, L` | `x0`이 0이 **아니면** 레이블 `L`로 건너뜁니다. `cbz`의 반대입니다 |

`if`의 코드를 한 번 짜 봤으니 먼저 직접 시도해 보세요.

<details>
<summary>힌트 1: 방향</summary>

왼쪽 피연산자의 코드를 내면 왼쪽 값이 `x0`에 있습니다.

`&&`에서 이 값이 0이라고 합시다. 결과도 0이어야 합니다. 그런데 `x0`에 이미 0이 있습니다. 더 할 일이 없으므로 `&&`의 코드 끝으로 건너뛰면 됩니다.

이 값이 1이라고 합시다. 결과는 오른쪽 값입니다. 오른쪽 피연산자의 코드를 내면 그 값이 `x0`에 들어갑니다. 그것이 결과입니다.

</details>

<details>
<summary>힌트 2: 출력할 어셈블리의 모양</summary>

```text
    <왼쪽의 코드>            x0 = 왼쪽 값
    cbz  x0, Lskip_N         &&: 왼쪽이 0이면 끝으로. x0에는 결과 0이 이미 있다
    <오른쪽의 코드>          x0 = 오른쪽 값. 이것이 결과다
Lskip_N:
```

`||`는 `cbz`를 `cbnz`로 바꾼 것입니다. 왼쪽이 1이면 끝으로 건너뛰고, `x0`에는 결과 1이 이미 있습니다.

번호 `N`은 `if`와 같은 방법으로 `next_label`에서 얻습니다.

</details>

<details>
<summary>힌트 3: 왼쪽 값을 스택에 맡기지 않는 이유</summary>

다른 이항 연산자는 왼쪽 값을 `str`로 맡겼다가 `ldr`로 찾아옵니다. 오른쪽을 계산한 뒤에 왼쪽 값이 다시 필요하기 때문입니다.

`&&`는 오른쪽을 계산한 뒤에 왼쪽 값이 필요 없습니다. 오른쪽을 계산한다는 것은 왼쪽이 `true`였다는 뜻이고, 그때 결과는 오른쪽 값 그대로입니다.

맡기면 오히려 틀립니다. `str`로 맡긴 뒤 `cbz`로 건너뛰면 `ldr`이 실행되지 않아서, 스택이 16바이트 내려간 채로 남습니다. 그 상태로 `ret`하면 프로세스가 죽습니다.

</details>

`if (false && 1 / 0 == 0) return 1; return 2;`로 확인합니다. 이 프로그램은 런타임 오류 없이 2로 끝나야 합니다.

```sh
make build/minic
build/minic tests/golden/unit05/valid/and_skips_rhs.mc -o build/out.s && cc build/out.s -o build/prog && ./build/prog; echo $?
```

**확인 7.4.** 세 문제입니다.

**(1)** `false && 1 / 0 == 0`을 컴파일한 어셈블리에 `sdiv` 명령이 있습니까?

- ① 없다. 오른쪽은 계산하지 않으므로 코드도 내지 않는다
- ② 있다. 코드는 내지만 실행할 때 건너뛴다

**(2)** `&&`의 코드에서 왼쪽 값을 `str`로 맡기고, `cbz`로 건너뛰고, 오른쪽 뒤에서 `ldr`로 찾아오게 짰습니다. `if (true == (false && true)) return 5; return 6;`은 어떻게 됩니까?

- ① 올바르게 6으로 끝난다
- ② `false && true`에서 건너뛸 때 `ldr`이 실행되지 않는다. 바깥 `==`가 `ldr`로 찾아오는 값이 자기가 맡긴 값이 아니고, 프로세스는 `ret` 뒤에 죽는다

**(3)** `||`의 코드에 `cbnz` 대신 `cbz`를 쓰면 `false || true`의 값은 무엇이 됩니까?

① `true`  ② `false`

<details>
<summary>답 보기</summary>

- **(1)은 ②입니다.** 컴파일러는 왼쪽 값을 모릅니다. 왼쪽이 리터럴 `false`여도 코드 생성기는 값을 계산하지 않고 명령을 출력할 뿐입니다. 오른쪽의 코드는 항상 출력하고, 실행 파일이 실행될 때 `cbz`가 그 코드를 건너뜁니다. 컴파일할 때 값을 미리 계산해 코드를 지우는 것은 17단원의 최적화입니다.
- **(2)는 ②입니다.** `==`가 왼쪽 값 `true`를 맡깁니다. 그 위에 `&&`가 `false`를 맡기고 건너뜁니다. `==`의 `ldr`은 스택 꼭대기에 있는 `&&`의 `false`를 찾아옵니다. `false == false`가 되어 `return 5;`로 갑니다. 그리고 `sp`가 16바이트 내려간 채로 `ret`하므로 프로세스가 SIGSEGV로 죽고 `$?`는 139입니다. 「코드 생성 기초」의 확인 2에 나온 것과 같은 결과입니다. 참조 구현을 이렇게 고쳐서 실행해 확인했습니다. 테스트 `short_circuit_under_eq_differs`가 이 프로그램입니다.
- **(3)은 ②입니다.** 왼쪽 값 0에서 `cbz`가 건너뛰므로 `x0`에 0이 남습니다. 오른쪽 `true`는 계산되지 않습니다. `&&`처럼 동작합니다. 테스트 `or_ft`가 잡습니다.

</details>

더 알고 싶으면 「코드 생성 기초」([reference/codegen-basics.md](../reference/codegen-basics.md))의 1절과 2.3절을 다시 보세요. 3단원까지의 명령과 "값은 `x0`에, 기다리는 값은 스택에"라는 약속이 정리되어 있습니다. 이 단원에서 더한 명령은 단원을 마친 뒤 그 문서에 절로 더합니다.

## 8. 테스트

**▶ 할 일 17.** 다음 두 명령이 모두 통과할 때까지 고칩니다. 골든 테스트는 1--4단원 110개와 5단원 132개, 모두 242개입니다.

```sh
make check
make sanitize
```

5단원 테스트는 두 종류입니다.

| 디렉터리 | 개수 | 검사하는 것 |
|---|---|---|
| `valid/` | 78 | 컴파일되고, 실행한 종료 코드가 정답과 같은지 |
| `invalid/` | 54 | 거부한 단계와 위치. `type`이 38개, `parse`가 16개 |

`valid/`의 정답은 대부분 clang의 결과입니다. 단락 평가와 런타임 오류를 보는 테스트 8개는 `.exit` 파일에 정답을 적었습니다. `1 / 0`은 C에서 정의되지 않은 동작이라 clang의 결과를 정답으로 쓸 수 없기 때문입니다.

실패한 테스트는 직접 실행해 봅니다. 값이 틀리면 `--ast`로 트리부터 보고, 트리가 맞으면 어셈블리를 봅니다.

**▶ 할 일 18.** 내 컴파일러를 깨뜨릴 것 같은 입력을 두 개 이상 테스트로 추가합니다. `tests/golden/unit05/valid/`나 `tests/golden/unit05/invalid/`에 넣습니다. `invalid`의 `.expect`는 `type 줄:열` 또는 `parse 줄:열` 한 줄입니다.

| 방향 | 스스로 던져 볼 질문 |
|---|---|
| 비교의 경계 | 두 값이 같을 때 `<`와 `<=`가 다르게 나오나요? 음수끼리는요? |
| 우선순위 | 연산자 세 종류가 괄호 없이 섞인 식이 내가 생각한 대로 묶이나요? |
| 단락 평가 | `&&`와 `\|\|`가 중첩되었을 때, 건너뛰어야 할 `1 / 0`이 정말 실행되지 않나요? |
| 타입 오류의 위치 | 오류가 둘째 줄이나 셋째 줄에 있으면 위치가 맞나요? 괄호가 여러 겹이면요? |

뒤 단원에서 뜻이 바뀔 입력은 넣지 않습니다. `else`, 블록 `{ }`, 변수, `return;`, 식 문장(`1 + 2;`)이 들어간 프로그램은 지금은 구문 오류이지만 뒤에서 올바른 프로그램이 되거나 다른 단계의 오류가 됩니다.

## 9. 형식화

**▶ 할 일 19.** 다섯 문제입니다. 1번과 3번은 노트에 답하고, 나머지는 객관식입니다. 1번은 「타입 검사」 5절의 표기를 씁니다.

1. **규칙 쓰기.** (노트) `||`와 `==`의 타입 규칙을 추론 규칙으로 적습니다. 노트에 틀이 있으니 빈칸만 채우면 됩니다. `T`는 `int` 또는 `bool` 가운데 하나를 뜻합니다.

   ```text
    e1 : ____     e2 : ____              e1 : T     e2 : ____
   ──────────────────────────          ───────────────────────
        e1 || e2 : ____                    e1 == e2 : ____
   ```

2. **규칙 쌓기.** 다음은 `1 < 2 == true`에 규칙을 적용한 그림입니다.

   ```text
    1 : int     2 : int
   ─────────────────────
       1 < 2 : bool              true : bool
   ──────────────────────────────────────────
             1 < 2 == true : bool
   ```

   **2-1.** 맨 아래 가로선은 어느 연산자의 규칙을 적용한 것입니까?

   ① `<`  ② `==`  ③ bool 리터럴

   **2-2.** 식을 `1 < 2 == 3`으로 바꾸면 이 그림은 어디까지 쌓을 수 있습니까?

   - ① 맨 아래 가로선의 위까지. `1 < 2 : bool`과 `3 : int`는 얻지만, `==` 규칙의 두 전제가 같은 타입이 아니다
   - ② 아무것도 쌓을 수 없다. `1 < 2`부터 규칙에 맞지 않는다

3. **변환이 없다는 결정.** (노트, 한 줄) C는 `if (1) return 2;`를 받아들이고 Mini-C는 거부합니다. Mini-C처럼 정하면 컴파일할 때 잡히는 실수를 하나 예로 드세요.

4. **어느 단계가 거부하는가.** 다음 네 프로그램 조각을 각각 어느 단계가 거부하는지, 또는 실행 중에 멈추는지 머릿속으로 짝지어 보세요.

   | 조각 | 렉서 / 파서 / 타입 검사기 / 실행 중 |
   |---|---|
   | `return 1 @ 2;` | |
   | `return 1 + ;` | |
   | `return 1 + true;` | |
   | `return 1 / 0;` | |

5. **생성된 코드 읽기.**

   **5-1.** 다음은 어느 식의 코드입니까?

   ```asm
       mov  x0, #1
       cbnz x0, Lskip_0
       mov  x0, #0
   Lskip_0:
   ```

   ① `true && false`  ② `true || false`  ③ `!true`

   **5-2.** 이 코드를 실행하면 `mov x0, #0`은 실행됩니까?

   ① 실행된다  ② 실행되지 않는다

   **5-3.** `false && 1 / 0 == 0`과 `1 / 0 == 0 && false` 가운데 런타임 오류로 멈추는 것은 무엇입니까?

   ① 앞의 것만  ② 뒤의 것만  ③ 둘 다

   <details>
   <summary>2, 4, 5번 답 보기</summary>

   - **2-1은 ②입니다.** 맨 아래 결론이 `... == ... : bool`입니다. 그 위의 두 전제가 `==`의 두 피연산자입니다.
   - **2-2는 ①입니다.** `1 < 2`는 규칙을 지키고 `bool`입니다. `3`은 `int`입니다. `==`의 규칙은 두 전제의 타입이 같기를 요구하는데 `bool`과 `int`라서 마지막 가로선을 그을 수 없습니다. 타입 검사기는 그 자리, `==`에서 오류를 보고합니다.
   - **4번.** `1 @ 2`는 렉서(`@`는 토큰이 아님), `1 + ;`는 파서(피연산자가 올 자리에 `;`), `1 + true`는 타입 검사기, `1 / 0`은 실행 중입니다. 뒤로 갈수록 프로그램을 더 많이 알아야 찾을 수 있는 오류입니다. 글자만 보고, 토큰의 순서를 보고, 값의 종류를 보고, 마지막은 값 자체를 봐야 압니다.
   - **5-1은 ②입니다.** 왼쪽 값을 넣고, 0이 아니면 건너뛰는 것은 `||`입니다. `&&`라면 `cbz`입니다.
   - **5-2는 ②입니다.** `x0`이 1이므로 `cbnz`가 `Lskip_0`으로 건너뜁니다. `false`를 넣는 명령은 실행되지 않고 `x0`에 1이 남습니다.
   - **5-3은 ②입니다.** 앞의 식은 왼쪽이 `false`라서 오른쪽의 나눗셈을 건너뜁니다. 뒤의 식은 왼쪽을 먼저 계산하는데 거기에 나눗셈이 있습니다.

   </details>

## 10. 돌아보기

**▶ 할 일 20.** 다음 질문에 노트에 2--3문장으로 답합니다.

- `&&`와 `||`를 `BinaryOp`에 넣었나요, 노드를 따로 두었나요? 그 선택이 타입 검사기와 코드 생성기에서 각각 어떻게 드러났나요? 다시 정한다면 같은 선택을 할까요?

## 11. 리뷰 요청

**▶ 할 일 21.** 다음 세 가지를 보내 리뷰를 요청합니다.

- `make check && make sanitize`의 마지막 출력
- `note/unit05.md`
- 할 일 18에서 추가한 테스트

리뷰는 정확성 버그와 메모리 안전성만 지적하고, 지적마다 재현하는 반례를 붙입니다.

## 다음 단원에서 물을 것

6단원의 첫머리에서 다음 세 가지를 객관식으로 묻습니다. 지금은 답하지 않습니다.

1. `1 < 2 < 3`을 거부하는 단계와 위치, 그리고 그 이유
2. `false && 1 / 0 == 0`이 런타임 오류 없이 끝나는 이유를 생성된 코드로 설명하기
3. `if`가 여러 개인 프로그램에서 레이블 이름이 겹치지 않게 한 방법
