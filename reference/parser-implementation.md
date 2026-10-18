# 파서 구현: 재귀 하강과 Pratt, 오류 복구

> **개편 전 문서.** 예전 순서(렉서, 파서, 의미 분석을 단계별로 끝까지 배우는 순서)로 쓰여서, 본문의 "N단계"와 "다음 강의"는 지금 단원 순서와 맞지 않는다. 3단원에서 지금 순서에 맞게 다시 쓴다. 그 전에는 단원 문서가 가리킬 때만 연다.

[「하향식 파싱」](top-down-parsing.md)과 [「상향식 파싱」](bottom-up-parsing.md)에서 구문 분석의 이론을 다뤘다. 이 강의는 그 이론을 실제로 구현할 Mini-C 파서의 설계로 옮긴다. Mini-C 프로젝트의 설계 결정은 다음 한 줄이다. **문장과 선언은 재귀 하강으로, 식은 Pratt 구문 분석으로, 오류는 패닉 모드로 복구한다.**

지도는 다음과 같다.

1. **파서의 계약**(1절): 무엇을 받고 무엇을 내놓는가
2. **문장과 선언**(2절): 「연산자 문법」 5.2절의 대응표를 Mini-C 문장 문법 전체로
3. **식 사다리의 비용**(3절): 모양이 같은 함수 열 개라는 문제
4. **결합력과 핵심 루프**(4절): 사다리를 함수 하나로 접기
5. **결합 방향과 단항**(5절): 숫자 두 개가 결합 방향을 정한다
6. **추적**(6절): `a = b + 2 * -c`
7. **AST 노드와 source span**(7절)
8. **패닉 모드 오류 복구**(8절): 동기화 토큰과 한 실행 두 오류

관통 예제로 다음 Mini-C 프로그램을 사용한다. v1 기능만 쓴다.

```c
int main() {
    int b = 7;
    int c = 3;
    int a = 0;
    a = b + 2 * -c;
    return a;
}
```

## 1. 파서의 계약

「렉서 설계」 1절이 렉서의 계약을 정했듯 파서의 계약을 먼저 정한다.

- **입력**: 렉서가 만든 토큰 나열. 각 토큰은 종류, lexeme, span을 가진다.
- **출력**: 프로그램 전체의 추상 구문 트리와, 별도 목록에 쌓인 진단들.
- **불변 조건**: 구문 오류가 있어도 크래시 없이 끝까지 진행하고, 가능한 한 많은 진짜 오류를 한 번의 실행에서 보고한다(`LANGUAGE.md` 9절의 요건이다).

파서가 검사하지 **않는** 것도 계약이다. `(1 + 2) = 3;`이나 `true + 1;`은 구문 구조로는 성립하므로 파서를 통과하고, 대입 가능성과 타입은 뒤 단계가 검사한다. 이 경계는 「연산자 문법」 7절에서 정한 그대로다.

## 2. 문장과 선언: 재귀 하강

「연산자 문법」 5.2절의 대응표(단말→소비, 비단말→함수 호출, `|`→switch, `{ }`→while, `[ ]`→if)를 Mini-C 문장 문법 전체에 적용한다. 「하향식 파싱」에서 배운 언어로 말하면, 이 switch가 성립하는 이유는 `statement`의 선택지들의 FIRST가 서로소이기 때문이다.

```text
statement     = block
              | if_statement
              | while_statement
              | return_statement
              | expression_statement ;
```

| 미리보기 토큰 | 선택 | 함수 (예시 이름) |
|---|---|---|
| `"{"` | `block` | `parse_block` |
| `"if"` | `if_statement` | `parse_if_statement` |
| `"while"` | `while_statement` | `parse_while_statement` |
| `"return"` | `return_statement` | `parse_return_statement` |
| 그 외 (`";"` 포함) | `expression_statement` | `parse_expression_statement` |

블록 안에서는 선언이 하나 더 낀다. `block_item = variable_declaration | statement`인데, 변수 선언은 반드시 `type`으로 시작하므로 이 분기도 토큰 하나로 갈린다. 명세의 `type`에는 `"void"`도 포함된다는 점에 주의하자. `void x;`는 문법상으로는 변수 선언으로 파싱되고, "변수 타입으로 `void`를 쓸 수 없다"는 거부는 타입 검사의 몫이다(단계 책임 배정은 LANGUAGE.md 6절).

```text
parse_block:
    expect(LBRACE)
    items = []
    while 다음 토큰이 RBRACE도 EOF도 아닌 동안:        # { block_item } → while
        if 다음 토큰이 KW_INT, KW_BOOL 또는 KW_VOID:
            items에 parse_variable_declaration() 추가
        else:
            items에 parse_statement() 추가
    expect(RBRACE)
    return Block(items)

parse_if_statement:
    expect(KW_IF); expect(LPAREN)
    cond = parse_expression()
    expect(RPAREN)
    then = parse_statement()
    els = 없음
    if match(KW_ELSE):                                  # [ "else" statement ] → if
        els = parse_statement()
    return If(cond, then, els)
```

`parse_if_statement`의 마지막 if가 「하향식 파싱」 8절에서 본 dangling else 판정 규칙의 구현 전부다. `else`를 보는 즉시 소비하므로 가장 가까운 `if`가 가져간다. 최상위의 `declaration`은 명세가 이미 좌인수분해해 둔 규칙(「연산자 문법」 6절)이라, `type IDENT`를 읽은 뒤 다음 토큰이 `"("`인지로 전역 변수와 함수 정의를 가른다. 토큰 확인·소비 도구는 「렉서 설계」 4절의 렉서와 같은 삼총사다. `peek()`, `advance()`, `match(kind)`에 더해, 파서에는 "이 토큰이 아니면 구문 오류"인 `expect(kind)`가 추가된다. `expect`의 실패가 8절 오류 복구의 진입점이 된다.

여기까지는 「연산자 문법」 대응표의 기계적 적용이고, 실무에서도 문장·선언 파싱은 이렇게 손으로 쓴 재귀 하강이 표준이다(「연산자 문법」 5절). 문제는 식이다.

## 3. 식 사다리의 비용

같은 대응표를 Mini-C 식 사다리(「연산자 문법」 3절)에 적용하면 층마다 함수가 하나씩 나온다.

```text
parse_term:
    left = parse_factor()
    while 다음 토큰이 PLUS 또는 MINUS:
        op = advance()
        right = parse_factor()
        left = Binary(op, left, right)
    return left
```

이제 `parse_factor`를 쓸 차례인데, 적어 보면 위 함수에서 연산자 집합을 `* / %`로, 아래층 호출을 `parse_unary`로 바꾼 것뿐이다. `parse_comparison`, `parse_equality`, `parse_logical_and`, `parse_logical_or`도 마찬가지다. Mini-C의 사다리를 다 옮기면 `parse_expression`부터 `parse_primary`까지 함수가 열 개 나오는데, 그중 이항 연산자 여섯 층은 **연산자 집합과 아래층 이름만 다른 복사본**이다.

복사본의 비용은 두 가지다. 첫째, 리터럴 `7` 하나를 파싱해도 사다리 열 층을 전부 통과하는 호출이 일어난다. 둘째, 연산자를 추가하거나 우선순위를 조정하려면 함수들을 만들고 호출 사슬을 다시 잇는 수술이 필요하다. 모양이 같은 함수가 줄지어 있다는 것은 **차이가 코드가 아니라 데이터라는 신호**다. 층마다 다른 것은 "이 연산자가 얼마나 세게 묶이는가"라는 숫자 하나뿐이다. 그 숫자를 표로 빼내고 함수를 하나로 접은 것이 **Pratt 구문 분석(Pratt parsing)**이다. 바이트코드 컴파일러 교재의 [clox가 식 파싱에 쓰는 방식](https://craftinginterpreters.com/compiling-expressions.html)이고, [rust-analyzer를 만든 matklad의 글](https://matklad.github.io/2020/04/13/simple-but-powerful-pratt-parsing.html)이 손 구현 관점을 잘 정리한다. 아래 설계는 후자의 결합력 표기를 따른다.

## 4. 결합력과 핵심 루프

**결합력(binding power)**은 연산자가 양옆의 피연산자를 끌어당기는 세기다. `b + 2 * -c`에서 `2`는 `+`와 `*` 사이에 끼어 있는데, `*`의 왼쪽 결합력이 `+`의 오른쪽 결합력보다 세므로 `2`는 `*`에게 간다. 우선순위 사다리의 층 번호를 숫자로 편 것이라고 생각하면 된다.

Mini-C의 표는 사다리(`LANGUAGE.md` 4절)를 그대로 숫자로 옮긴 것이다. 숫자가 클수록 세고, 왼쪽·오른쪽 결합력을 쌍으로 가진다. 쌍이 비대칭인 이유는 5절에서 설명한다.

| 연산자 | 왼쪽 결합력 | 오른쪽 결합력 |
|---|---|---|
| `=` | 2 | 1 |
| `\|\|` | 3 | 4 |
| `&&` | 5 | 6 |
| `==` `!=` | 7 | 8 |
| `<` `<=` `>` `>=` | 9 | 10 |
| `+` `-` (이항) | 11 | 12 |
| `*` `/` `%` | 13 | 14 |
| `!` `+` `-` (전위) | — | 15 |

핵심 루프는 함수 하나다. 인자 `min_bp`는 "이 호출이 받아들일 연산자의 최소 왼쪽 결합력", 즉 문턱이다.

```text
parse_expr(min_bp):
    # 1) 전위 단계: 왼쪽 조각 하나를 만든다
    left = switch 다음 토큰:
        INT_LITERAL, KW_TRUE, KW_FALSE → 소비하고 리터럴 노드
        IDENT                          → 소비하고 이름 노드.
                                         바로 뒤가 LPAREN이면 인자 목록을
                                         읽어 호출 노드로 감싼다
        LPAREN                         → 소비, parse_expr(0), RPAREN 기대
        BANG, PLUS, MINUS              → op 소비,
                                         피연산자 = parse_expr(15),
                                         단항 노드
        그 외                          → 구문 오류 "식이 필요합니다"

    # 2) 중위 루프: 왼쪽 조각을 키운다
    while 다음 토큰 op가 이항·대입 연산자이고 왼쪽결합력(op) >= min_bp:
        op를 소비
        right = parse_expr(오른쪽결합력(op))
        left = op가 EQUAL이면 Assign(left, right)
               아니면 Binary(op, left, right)
    return left

parse_expression:
    return parse_expr(0)      # 문턱 0 = 모든 연산자를 받아들인다
```

읽는 법은 이렇다. 전위 단계가 피연산자 하나를 만들고, 중위 루프가 그 뒤의 연산자를 검사한다. 연산자의 왼쪽 결합력이 내 문턱 이상이면 그 연산자는 내가 처리하고, 오른쪽 피연산자는 **그 연산자의 오른쪽 결합력을 새 문턱으로** 재귀 호출해 읽는다. 문턱보다 약한 연산자를 만나면 루프를 멈추고 지금까지의 `left`를 바깥 호출에게 돌려준다. 바깥 호출의 문턱은 더 낮으므로 그 연산자는 바깥에서 처리된다.

「연산자 문법」 사다리와의 관계는 정확히 이렇다. 사다리의 각 함수는 `parse_expr`을 특정 문턱으로 고정한 특수판이었다. `parse_term`은 `parse_expr(11)` 근방의 일을, `parse_factor`는 `parse_expr(13)` 근방의 일을 했던 것이다. 층을 인자로 바꾸는 순간 함수 열 개가 표 여덟 줄과 루프 하나로 접힌다.

괄호와 호출은 표에 없다는 점도 짚어 두자. `( )`는 전위 단계에서 문턱 0으로 새 판을 여는 통로(「연산자 문법」 1절의 "아래층에서 위층으로 돌아가는 통로")이고, Mini-C의 호출은 문법상 `IDENT [ "(" ... ")" ]`, 즉 이름 바로 뒤에서만 허용되므로 전위 단계에서 함께 처리한다. `f()()`처럼 임의의 식을 호출하는 언어라면 `(`를 중위 연산자처럼 표에 넣어야 하지만, v1 문법은 그럴 필요가 없다. 이것은 Mini-C 명세가 파서를 단순하게 만들어 주는 지점이다.

## 5. 결합 방향과 단항: 숫자 두 개의 의미

결합력 쌍이 비대칭인 이유가 결합 방향이다.

**왼쪽 결합: 오른쪽 결합력을 1 크게.** `-`(이항)는 (11, 12)다. `8 - 3 - 1`을 문턱 0으로 파싱하면, 첫 `-`를 소비한 뒤 오른쪽을 `parse_expr(12)`로 읽는다. 이 재귀 호출은 `3`을 만든 뒤 다음 `-`를 보지만 왼쪽 결합력 11이 문턱 12보다 **약해서** 삼키지 못하고 `3`만 반환한다. 바깥 루프가 `Sub(8, 3)`을 만들고 나서 두 번째 `-`를 자기 차례에 처리하므로 `(8 - 3) - 1`, 왼쪽 결합이다. 「연산자 문법」 5.1절에서 while 루프가 왼쪽으로 누적하던 것과 같은 결과를, 여기서는 `11 < 12`라는 부등식이 만든다.

**오른쪽 결합: 왼쪽 결합력을 1 크게.** `=`는 (2, 1)이다. `a = b = 1`에서 첫 `=`의 오른쪽을 `parse_expr(1)`로 읽는데, 안쪽 호출이 다음 `=`를 보면 왼쪽 결합력 2가 문턱 1 **이상이라** 삼킨다. 그래서 `b = 1`이 먼저 완성되고 `a = (b = 1)`, 오른쪽 결합이다. 명세의 `assignment = logical_or [ "=" assignment ]` 재귀와 같은 구조다.

**전위 연산자: 오른쪽 결합력만.** `!`, 단항 `+`, `-`는 왼쪽에 피연산자가 없으므로 오른쪽 결합력 15 하나만 갖고, 전위 단계에서 `parse_expr(15)`로 피연산자를 읽는다. 15는 모든 이항 연산자의 왼쪽 결합력보다 세므로 `-c * 2`에서 안쪽 호출은 `*`(13)를 삼키지 못하고 `c`에서 멈춘다. 결과는 `(-c) * 2`로, 단항이 곱셈보다 강하다는 명세와 일치한다. `- -c`처럼 겹치면 전위 단계가 재귀적으로 다시 전위 단계를 만나 안쪽부터 묶인다.

한 가지 명세 확인. `=`가 표에서 가장 약하므로 `1 + 2 = 3`은 `Assign(Add(1,2), 3)`으로 **파싱은 된다**. 명세의 `assignment = logical_or [ "=" assignment ]` 구조상 왼쪽이 일반 식일 수 있기 때문이고, "왼쪽이 대입 가능한 변수인가"는 1절 계약대로 의미 분석이 검사한다.

## 6. 추적: `a = b + 2 * -c`

관통 예제의 네 번째 문장을 끝까지 따라가자. `parse_expression_statement`가 `parse_expr(0)`을 부른 시점부터다. 들여쓰기가 호출 깊이다.

```text
parse_expr(0)
├ 전위: IDENT(a) 소비                       left = a
├ 중위: "=" 왼쪽결합력 2 ≥ 0 → 소비
│   parse_expr(1)                            # "="의 오른쪽결합력
│   ├ 전위: IDENT(b) 소비                   left = b
│   ├ 중위: "+" 11 ≥ 1 → 소비
│   │   parse_expr(12)                       # "+"의 오른쪽결합력
│   │   ├ 전위: INT_LITERAL(2) 소비         left = 2
│   │   ├ 중위: "*" 13 ≥ 12 → 소비
│   │   │   parse_expr(14)                   # "*"의 오른쪽결합력
│   │   │   ├ 전위: "-" 소비 → parse_expr(15)
│   │   │   │   ├ 전위: IDENT(c) 소비       left = c
│   │   │   │   └ 중위: ";"는 연산자 아님 → 반환 c
│   │   │   ├ left = Neg(c)
│   │   │   └ 중위: ";" → 반환 Neg(c)
│   │   ├ left = Mul(2, Neg(c))
│   │   └ 중위: ";" → 반환 Mul(2, Neg(c))
│   ├ left = Add(b, Mul(2, Neg(c)))
│   └ 중위: ";" → 반환 Add(...)
├ left = Assign(a, Add(b, Mul(2, Neg(c))))
└ 중위: ";" → 반환
```

결과 트리는 다음과 같고, 명세의 사다리가 요구하는 구조와 정확히 같다.

```text
Assign
├── Name(a)
└── Add
    ├── Name(b)
    └── Mul
        ├── Integer(2)
        └── Neg
            └── Name(c)
```

핵심 장면은 두 곳이다. `parse_expr(12)`가 `2`를 읽고 `*`(13 ≥ 12)를 삼키는 곳에서 `2`가 곱셈에게 가고, 만약 입력이 `b * 2 + c`였다면 `parse_expr(14)`가 `+`(11 < 14)를 거절해 `2`가 곱셈에서 멈췄을 것이다. 문턱 비교 한 줄이 사다리 전체를 대신한다.

## 7. AST 노드와 source span

파서의 출력물을 C 자료 구조로 그린다. 아래 이름들은 예시 이름이고, 「C 수명과 소유권」에서 설계한 대로 노드는 arena에 할당하며 이름 문자열은 소스 버퍼를 빌리는 슬라이스로 둔다.

```c
typedef enum {
    EXPR_INT_LITERAL, EXPR_BOOL_LITERAL, EXPR_NAME,
    EXPR_UNARY, EXPR_BINARY, EXPR_ASSIGN, EXPR_CALL,
} ExprKind;

typedef struct Expr Expr;
struct Expr {
    ExprKind kind;
    SourceSpan span;              // 이 식 전체를 덮는 [start, end)
    union {
        int64_t   int_value;
        bool      bool_value;
        StrSlice  name;
        struct { TokenKind op; SourceSpan op_span; Expr *operand; } unary;
        struct { TokenKind op; SourceSpan op_span; Expr *lhs, *rhs; } binary;
        struct { Expr *target; Expr *value; } assign;
        struct { StrSlice callee; SourceSpan callee_span;
                 Expr **args; size_t arg_count; } call;
    };
};
```

문장·선언 쪽도 같은 방식으로 `STMT_BLOCK`, `STMT_IF`, `STMT_WHILE`, `STMT_RETURN`, `STMT_EXPR`, 그리고 `DECL_VAR`, `DECL_FUNC` 종류를 갖는 구조체를 만든다. `return;`처럼 생략된 부분은 널 포인터로 표현한다.

span의 규칙은 두 가지다.

- **노드의 span은 그 구조의 첫 토큰 시작부터 마지막 토큰 끝까지**다. 반열린 구간과 byte offset 규약은 `LANGUAGE.md` 2절을 그대로 따른다. 트리를 아래에서 위로 만들므로 계산도 자연스럽다. `Binary`의 span은 `lhs->span.start`부터 `rhs->span.end`까지다. 6절의 `Mul` 노드라면 원문 조각 `2 * -c` 전체를 덮는다.
- **연산자 토큰의 span은 따로 보관한다**(`op_span`). 나중에 타입 검사가 `true + 1`을 진단할 때 primary span으로 식 전체보다 `+` 위치를 가리키는 편이 정확하기 때문이다. 이것은 3단계 진단(primary/secondary span)을 위한 준비다.

출력기도 이 단계의 산출물이다. AST를 들여쓰기 트리나 S-식 텍스트로 찍는 함수를 만들고, 커리큘럼의 평가 관문대로 golden 출력과 비교하는 snapshot test로 파서를 검증한다. 「렉서 설계」 7절에서 렉서에 했던 것과 같은 원리다.

## 8. 패닉 모드 오류 복구

`expect`가 실패하거나 전위 단계에서 식이 시작되지 않으면 구문 오류다. 가장 쉬운 대응은 첫 오류에서 멈추는 것이지만, 1절 계약은 한 실행에서 여러 오류 보고를 요구한다. 그렇다고 오류 지점에서 아무 일 없다는 듯 계속 읽으면, 실수 하나가 이후 토큰 전부를 어긋나게 해 가짜 오류가 폭포처럼 쏟아진다. 필요한 것은 **멈추지도, 그대로 가지도 않는 세 번째 길**이다.

**패닉 모드(panic mode)** 복구는 이렇게 동작한다.

1. 오류를 진단 목록에 기록하고 패닉 상태에 들어간다. 패닉 중에는 추가 오류를 기록하지 않는다(연쇄 억제).
2. 확실하게 다시 시작할 수 있는 **동기화 토큰(synchronizing token)**이 나올 때까지 토큰을 버린다.
3. 동기화 지점에서 패닉을 풀고 정상 파싱을 재개한다.

일반 이론에서 동기화 집합의 고전적 선택은 지금 파싱하던 비단말의 FOLLOW다(「하향식 파싱」 5절의 집합이 여기서 다시 쓰인다). 실전 관례는 더 단순하게 **문장 경계**에서 동기화하는 것으로, [Crafting Interpreters 6장의 synchronize()](https://craftinginterpreters.com/parsing-expressions.html)가 이 방식이고 연쇄 억제 플래그는 [clox의 panicMode](https://craftinginterpreters.com/compiling-expressions.html)와 같은 장치다. Mini-C의 설계 결정은 다음과 같다.

- `";"` → 문장이 끝났다는 뜻이므로 **소비하고** 재개한다.
- 문장을 시작할 수 있는 토큰 `"{"`, `"if"`, `"while"`, `"return"`, `"int"`, `"bool"` → 다음 문장의 첫 토큰이므로 **소비하지 않고** 재개한다.
- `"}"`와 EOF → 소비하지 않고 멈춘다. 블록을 닫는 일은 `parse_block`의 몫이다.
- 그 외 토큰은 버린다. 이 루프는 매 회전 반드시 전진하므로 「렉서 설계」 5.5절의 "복구는 반드시 전진한다" invariant를 지킨다.

관통 예제를 두 군데 망가뜨려 전체 흐름을 추적하자.

```c
int main() {
    int a = 1 + ;
    int b = 2
    return a + b;
}
```

| 단계 | 위치 | 행동 |
|---|---|---|
| 1 | `int a = 1 +` 뒤 | `parse_expr(12)`의 전위 단계가 `";"`을 만남 → **진단 1** "식이 필요합니다", primary span은 `";"` 위치. 패닉 시작 |
| 2 | 동기화 | 현재 토큰 `";"`이 동기화 집합에 있음 → 소비하고 패닉 해제. 선언 `a`는 initializer가 없는 것으로 트리에 남긴다 |
| 3 | `int b = 2` | 정상 파싱. initializer `2`까지 읽고 `expect(SEMICOLON)` |
| 4 | `return` 앞 | 다음 토큰이 `"return"` → **진단 2** "';'가 필요합니다", primary span은 직전 토큰 `2`의 끝 위치. 패닉 시작 |
| 5 | 동기화 | `"return"`은 문장 시작 토큰 → 소비하지 않고 패닉 해제 |
| 6 | `return a + b;` | 정상 파싱. `"}"`에서 블록 종료 |

한 번의 실행으로 진단 두 건과, 문장 세 개가 살아 있는 부분 AST를 얻었다. 커리큘럼이 요구하는 "최소 두 개의 구문 오류를 한 번의 실행에서 보고"가 이 동작이다. 단계 4에서 span을 `"return"`이 아니라 `2`의 끝에 둔 것도 설계 결정이다. 빠진 세미콜론의 자리는 다음 토큰이 아니라 이전 줄의 끝이기 때문이다.

복구의 한계도 알고 있어야 한다. 동기화는 문장 하나를 통째로 버릴 수 있으므로, 버려진 문장 안의 다른 오류는 이번 실행에서 보이지 않고, 버려진 선언을 참조하는 뒤 코드가 다음 단계에서 가짜 이름 오류를 만들 수 있다. 패닉 모드는 "모든 오류를 정확히"가 아니라 "실행 한 번에 진짜 오류를 최대한 많이, 가짜 오류 없이"를 노리는 타협이다.

## 9. 이해 점검

각 문제는 답의 형태를 구체적으로 지정한다. 문서를 보지 않고 답한 뒤 보내면, 정의 암기보다 설계를 새 입력에 적용했는지를 평가한다.

### 1. 대응표 확장하기

`LANGUAGE.md`의 `while_statement = "while" "(" expression ")" statement ;` 규칙을 2절의 `parse_if_statement`와 같은 형식의 의사코드로 옮겨라. 각 줄 옆에 어떤 문법 기호를 처리하는지 주석을 달아라.

### 2. Pratt 추적하기

식 `!f(1) && x < 3`을 6절 형식(호출 깊이 들여쓰기, 각 호출의 문턱, 삼킴/거절 판단)으로 추적하고 최종 트리를 그려라. `!`의 피연산자가 어디까지인지가 핵심이다.

### 3. 결합력 쌍 해석하기

거듭제곱 연산자 `**`를 결합력 (16, 15)로 표에 추가했다고 하자. ① `2 ** 3 ** 2`와 ② `-2 ** 2`가 각각 어떤 구조(괄호 표기)로 파싱되는지, 루프의 문턱 비교(어떤 왼쪽 결합력이 어떤 문턱과 비교되어 삼켜지거나 거절되는지)를 인용해 답하라.

### 4. 단계 책임 구분하기

`(a + 1) = 5;`는 4절의 파서를 통과하는가? 통과한다면 어떤 트리가 되는지 적고, 최종적으로 어느 단계가 무엇을 근거로 이 프로그램을 거부하는지 답하라.

### 5. 복구 예측하기

다음 프로그램을 8절의 파서에 넣으면 진단이 몇 건 나오는가? 각 진단의 primary span 위치, 동기화 과정에서 버려지는 토큰들, 최종적으로 트리에 살아남는 문장을 표로 예측하라.

```c
int main() {
    int a = ;
    a = a + 1
    while (a < ) a = a + 1;
    return a;
}
```

### 6. span 계산하기

6절의 트리에서 `Mul` 노드, `Neg` 노드, `Assign` 노드의 span이 각각 원문의 어느 조각(`a = b + 2 * -c;`의 부분 문자열)을 덮는지 적어라. 타입 검사가 `Mul`의 피연산자 타입 오류를 보고할 때 노드 span 대신 무엇을 primary로 쓰는 것이 좋은지, 이유와 함께 답하라.

## 더 읽을거리

같은 내용을 다른 설명으로 다시 보고 싶을 때 참고할 수 있는 공개 자료다.

- [Crafting Interpreters 6장 Parsing Expressions](https://craftinginterpreters.com/parsing-expressions.html): 사다리형 재귀 하강과 패닉 모드 synchronize의 완전한 구현
- [matklad, Simple but Powerful Pratt Parsing](https://matklad.github.io/2020/04/13/simple-but-powerful-pratt-parsing.html): 결합력 쌍으로 결합 방향을 표현하는 이 강의 설계의 원전
- [Crafting Interpreters 17장 Compiling Expressions](https://craftinginterpreters.com/compiling-expressions.html): 같은 Pratt 파서를 함수 포인터 표로 구현한 변형과 panicMode 오류 억제

다음 강의: [이름 해석과 스코프](names-and-scopes.md)
