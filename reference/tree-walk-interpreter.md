# 트리 순회 해석기: 식의 값을 정하는 함수

> 5단원에서 파서까지 고친 독자(할 일 8까지 마친 독자)를 기준으로 쓴 문서입니다. 위에서 아래로 한 번 읽는 강의입니다. 1--2절은 5단원의 할 일 9에서 읽고, 3--4절은 할 일 15에서 읽습니다. 변수(6단원), 함수 호출(9단원), 해석기를 실제로 만드는 일(15단원)은 그 단원에서 이 문서에 절을 더합니다.

## 이 문서의 순서

코드 생성기는 식을 계산하는 명령을 냅니다. 그 명령이 맞는지 틀린지를 말하려면 "이 식의 값은 이것이다"라는 기준이 먼저 있어야 합니다. 이 문서는 그 기준을 C 함수 하나로 적습니다.

| 절 | 답하는 질문 | 읽는 때 |
|---|---|---|
| 1 | 식의 값은 어떻게 정해지나요? | 할 일 9 |
| 2 | 값이 두 종류가 되면 무엇이 달라지나요? | 할 일 9 |
| 3 | 트리의 모양이 계산하는 순서까지 정하나요? | 할 일 15 |
| 4 | `&&`와 `\|\|`의 값은 어떻게 정해지나요? | 할 일 15 |

코드에 나오는 이름은 여러분의 `src/ast.h`에 있는 이름입니다(`NODE_BINARY`, `as.binary.lhs`, `BINARY_MINUS` 등). 5단원에서 새로 정하는 이름은 이 문서에서 다음과 같이 부릅니다. 다르게 지었다면 바꿔 읽으세요.

| 이 문서의 이름 | 뜻 |
|---|---|
| `NODE_BOOL_LITERAL`, `as.bool_literal.value` | `true`, `false` 노드와 그 값 |
| `UNARY_NOT` | 단항 `!` |
| `BINARY_LESS`, `BINARY_EQUAL` | 이항 `<`, `==` |
| `NODE_LOGICAL`, `LOGICAL_AND`, `LOGICAL_OR` | `&&`, `\|\|` 노드와 그 연산자 |
| `TYPE_INT`, `TYPE_BOOL` | 값의 종류 두 가지 |

---

## 1. 식의 값은 어떻게 정해지나요?

3단원까지의 식을 예로 듭니다.

```text
1 - 2 * 3
```

파서가 만든 트리는 다음과 같습니다.

```text
BINARY_MINUS
├── 1
└── BINARY_MULTIPLY
    ├── 2
    └── 3
```

이 식의 값은 -5입니다. -5라는 답은 다음 두 규칙을 트리에 적용해서 나옵니다.

- 정수 리터럴 노드의 값은 거기 적힌 수입니다.
- 이항 노드의 값은 왼쪽 자식의 값과 오른쪽 자식의 값을 구한 다음, 그 둘을 연산자로 계산한 결과입니다.

두 규칙을 그대로 C 함수로 적으면 이렇습니다. 짧게 하려고 `+`, `-`, `*`만 적었습니다.

```c
/* 식 n의 값을 돌려준다. */
static int64_t eval(const Node *n) {
    switch (n->kind) {
        case NODE_INT_LITERAL:
            return n->as.int_literal.value;
        case NODE_BINARY: {
            int64_t left = eval(n->as.binary.lhs);
            int64_t right = eval(n->as.binary.rhs);
            switch (n->as.binary.op) {
                case BINARY_PLUS:
                    return left + right;
                case BINARY_MINUS:
                    return left - right;
                case BINARY_MULTIPLY:
                    return left * right;
                default:
                    break;
            }
            break;
        }
        default:
            break;
    }
    return 0;
}
```

`1 - 2 * 3`의 트리를 넣고 실행합니다. 들여쓰기는 호출의 깊이이고, `→` 뒤는 그 호출이 돌려주는 값입니다.

```text
eval(BINARY_MINUS)
    eval(1)                      → 1
    eval(BINARY_MULTIPLY)
        eval(2)                  → 2
        eval(3)                  → 3
                                 → 2 * 3 = 6
                                 → 1 - 6 = -5
```

`eval`은 부모 노드에서 자식 노드로 호출이 이어지고, 값은 자식의 호출에서 부모의 호출로 돌아옵니다. 이렇게 트리를 따라 돌면서 그 자리에서 값을 계산하는 프로그램을 **트리 순회 해석기**(tree-walk interpreter)라고 합니다. `eval`은 식만 다루는 가장 작은 트리 순회 해석기입니다.

### `eval`과 `emit_expression`

여러분의 `src/codegen.c`에 있는 `emit_expression`도 같은 트리를 받습니다. 두 함수가 노드마다 하는 일을 나란히 적습니다.

| 노드 | `eval`이 하는 일 | `emit_expression`이 하는 일 |
|---|---|---|
| 정수 리터럴 | 값을 돌려준다 | 값을 `x0`에 넣는 명령을 출력한다 |
| 이항 | 왼쪽 자식의 값을 구한다 | 왼쪽 자식의 코드를 출력한다 |
| | 오른쪽 자식의 값을 구한다 | 오른쪽 자식의 코드를 출력한다 |
| | 두 값을 계산해 돌려준다 | 두 값을 계산하는 명령을 출력한다 |

두 함수는 같은 순서로 트리를 돕니다. 다른 것은 계산이 일어나는 때입니다. `eval`은 호출된 그 자리에서 계산합니다. `emit_expression`은 계산하지 않고, 나중에 실행 파일이 실행될 때 계산할 명령을 적습니다.

그래서 두 함수의 관계는 이렇게 말할 수 있습니다.

> 코드 생성기가 옳다는 것은, 생성된 프로그램을 실행해서 `x0`에 남는 값이 `eval`이 돌려주는 값과 같다는 뜻이다.

지금 골든 테스트에서는 clang이 `eval`의 자리에 있습니다. 15단원에서 `eval`을 문장과 함수까지 넓혀 실제 해석기를 만들고, 그것을 둘째 정답으로 씁니다.

<details>
<summary>위 코드를 그대로 쓰면 안 되는 곳</summary>

`left + right`는 결과가 `int64_t`의 범위를 넘으면 C에서 정의되지 않은 동작입니다. Mini-C는 넘친 결과의 아래 64비트만 남긴다고 정했으므로(명세 7절), 실제 해석기는 이 줄을 그대로 쓸 수 없습니다. 나눗셈의 0 검사도 빠져 있습니다. 15단원에서 다룹니다. 이 문서의 `eval`은 값을 정하는 방식을 보이는 용도입니다.

</details>

## 2. 값이 두 종류가 되면 무엇이 달라지나요?

5단원의 식에는 정수가 아닌 값이 나옵니다.

```text
1 < 2
```

이 식의 값은 수가 아니라 `true`입니다. 그래서 `eval`이 돌려주는 것이 `int64_t` 하나로는 모자랍니다. 값마다 "어떤 종류의 값인가"를 함께 적어야 합니다.

```c
typedef struct {
    Type type;      /* TYPE_INT 또는 TYPE_BOOL */
    int64_t i;      /* type이 TYPE_INT일 때의 값 */
    bool b;         /* type이 TYPE_BOOL일 때의 값 */
} Value;

static Value int_value(int64_t i) {
    return (Value){ TYPE_INT, i, false };
}

static Value bool_value(bool b) {
    return (Value){ TYPE_BOOL, 0, b };
}
```

`eval`은 이제 `Value`를 돌려줍니다. 1절의 함수에서 바뀌는 곳만 적습니다.

```c
static Value eval(const Node *n) {
    switch (n->kind) {
        case NODE_INT_LITERAL:
            return int_value(n->as.int_literal.value);
        case NODE_BOOL_LITERAL:
            return bool_value(n->as.bool_literal.value);
        case NODE_UNARY: {
            Value target = eval(n->as.unary.target);
            if (n->as.unary.op == UNARY_NOT) {
                return bool_value(!target.b);
            }
            /* 단항 +, -는 줄였습니다 */
            break;
        }
        case NODE_BINARY: {
            Value left = eval(n->as.binary.lhs);
            Value right = eval(n->as.binary.rhs);
            switch (n->as.binary.op) {
                case BINARY_MINUS:
                    return int_value(left.i - right.i);
                case BINARY_LESS:
                    return bool_value(left.i < right.i);
                /* 나머지 연산자는 줄였습니다 */
                default:
                    break;
            }
            break;
        }
        default:
            break;
    }
    return int_value(0);
}
```

연산자마다 "어떤 종류의 값을 받아 어떤 종류의 값을 내는가"가 코드에 드러납니다.

| 연산자 | 읽는 칸 | 만드는 값 |
|---|---|---|
| `-` | `left.i`, `right.i` | `int_value(...)` |
| `<` | `left.i`, `right.i` | `bool_value(...)` |
| `!` | `target.b` | `bool_value(...)` |

`1 < 2`를 넣고 실행합니다.

```text
eval(BINARY_LESS)
    eval(1)                      → int 1
    eval(2)                      → int 2
                                 → 1 < 2 는 bool true
```

`!false`를 넣고 실행합니다.

```text
eval(UNARY_NOT)
    eval(false)                  → bool false
                                 → !false 는 bool true
```

### 규칙표에 없는 식

이번에는 다음 식을 넣습니다.

```text
1 + true
```

1. `eval(1)`은 `int 1`을 돌려줍니다.
2. `eval(true)`는 `bool true`를 돌려줍니다.
3. `+`는 `left.i + right.i`를 계산합니다. 그런데 오른쪽 값은 `bool`이라서 `right.i`에는 뜻이 있는 값이 없습니다.

명세 6절의 연산자 표에서 `+`의 줄은 "`int`, `int` → `int`" 하나입니다. `int + bool`에 해당하는 줄이 없습니다. 그래서 이 식에는 **정해진 값이 없습니다.** `eval`이 무엇을 돌려주든 명세에 근거가 없습니다.

값이 없는 식을 다루는 방법은 두 가지입니다.

| 방법 | 언제 알아내는가 | 예 |
|---|---|---|
| 실행하다가 3번에 왔을 때 오류를 낸다 | 실행 중 | Python. `1 + "a"`는 실행 중에 `TypeError`가 납니다 |
| 실행하기 전에 모든 식을 살펴 이런 식이 없는지 확인한다 | 컴파일할 때 | C, Java, Mini-C |

Mini-C는 둘째 방법입니다. 그 확인을 하는 단계가 타입 검사이고, 「타입 검사」가 이어서 설명합니다. 타입 검사를 통과한 프로그램에서는 3번 같은 일이 생기지 않으므로, `eval`은 값의 종류를 확인하지 않고 `left.i`를 바로 읽어도 됩니다.

### 확인 (1--2절)

**1.** `eval`과 `emit_expression`에서 다른 것은 무엇입니까?

① 트리를 도는 순서  ② 계산이 일어나는 때  ③ 다룰 수 있는 노드의 종류

**2.** `eval`에 `2 < 1`의 트리를 넣으면 무엇을 돌려줍니까?

① `int 0`  ② `bool false`  ③ 값이 없다

**3.** `1 + true`에 정해진 값이 없다고 한 근거는 무엇입니까?

① 파서가 이 식의 트리를 만들지 못한다  ② `true`를 `x0`에 넣을 방법이 없다  ③ 명세의 연산자 표에 `int + bool`에 해당하는 줄이 없다

<details>
<summary>답 보기</summary>

1. ②입니다. 두 함수는 같은 순서로 같은 노드를 돕니다. `eval`은 그 자리에서 계산하고, `emit_expression`은 나중에 계산할 명령을 출력합니다.
2. ②입니다. `<`는 `int` 두 개를 받아 `bool`을 만듭니다. `0`이 아닙니다. Mini-C에서 `false`와 `0`은 종류가 다른 값입니다.
3. ③입니다. 파서는 트리를 만듭니다(5단원 할 일 8에서 확인했습니다). 코드 생성기도 `true`를 1로 넣을 수 있습니다. 값이 없는 이유는 명세가 그 계산을 정의하지 않았기 때문입니다.

</details>

여기까지 읽었으면 「타입 검사」([type-checking.md](type-checking.md))로 갑니다. 3--4절은 5단원의 할 일 15에서 읽습니다.

---

## 3. 트리의 모양이 계산하는 순서까지 정하나요?

1절의 예를 다시 봅니다.

```text
BINARY_MINUS
├── 1
└── BINARY_MULTIPLY
    ├── 2
    └── 3
```

이 트리는 "`2`와 `3`을 곱하고, `1`에서 그 결과를 뺀다"고 말합니다. 무엇과 무엇을 계산하는지가 정해져 있습니다. 이것은 우선순위와 결합 방향이 정한 것입니다.

그런데 트리가 말하지 않는 것이 하나 있습니다. `BINARY_MINUS`의 두 자식 가운데 **어느 쪽을 먼저 계산하는가**입니다. 1절의 `eval`은 이렇게 적었습니다.

```c
int64_t left = eval(n->as.binary.lhs);     /* 먼저 */
int64_t right = eval(n->as.binary.rhs);    /* 나중 */
```

두 줄의 순서를 바꿔도 `1 - 2 * 3`의 값은 -5입니다. 자식을 계산하는 순서는 트리의 모양과 별개의 규칙이고, 언어가 따로 정합니다.

| 정하는 것 | 정하는 규칙 | 드러나는 곳 |
|---|---|---|
| 무엇과 무엇을 계산하는가 | 우선순위, 결합 방향 | 트리의 모양 |
| 자식 가운데 어느 쪽을 먼저 계산하는가 | 평가 순서 | `eval`에서 두 줄의 순서 |

Mini-C는 평가 순서를 왼쪽부터로 정했습니다(명세 7절: "식과 함수 인자는 왼쪽에서 오른쪽으로 평가한다"). 여러분의 `emit_expression`도 왼쪽 자식의 코드를 먼저 출력하므로 이 규칙을 이미 지킵니다.

순서를 바꿔도 값이 같다면 이 규칙은 왜 필요할까요? 자식을 계산하는 일이 값을 내는 것 말고 다른 일도 할 때 순서가 드러나기 때문입니다.

| 값을 내는 것 말고 하는 일 | 생기는 단원 |
|---|---|
| 프로그램을 멈춘다 (0으로 나누기) | 3단원 |
| 변수의 값을 바꾼다 (대입) | 6단원 |
| 다른 함수를 부른다 | 9단원 |

지금 있는 것은 첫째뿐입니다. 그리고 `+`나 `-`에서는 첫째만으로 순서의 차이를 볼 수 없습니다. 두 자식을 어차피 모두 계산하므로, 어느 한쪽이 0으로 나누면 순서와 상관없이 프로그램이 멈춥니다.

순서가 지금 바로 드러나는 연산자는 `&&`와 `||`입니다. 이 둘은 **한쪽 자식을 계산하지 않을 수 있기** 때문입니다.

## 4. `&&`와 `||`의 값은 어떻게 정해지나요?

이 절은 입력 두 개를 끝까지 씁니다.

| 이름 | 식 | 왼쪽의 값 |
|---|---|---|
| (가) | `1 < 2 && !false` | `true` |
| (나) | `2 < 1 && 10 / 0 == 5` | `false` |

### 첫 시도: `<`처럼 계산하기

`&&`를 2절의 `<`와 같은 틀로 적어 봅니다. 두 자식의 값을 구하고, 둘을 합칩니다.

```c
case NODE_LOGICAL: {                            /* 첫 시도. 틀린 코드입니다 */
    Value left = eval(n->as.logical.lhs);
    Value right = eval(n->as.logical.rhs);
    return bool_value(left.b && right.b);
}
```

(나)를 넣고 실행합니다.

1. `eval(2 < 1)`은 `bool false`를 돌려줍니다.
2. `eval(10 / 0 == 5)`를 부릅니다. 이 안에서 `eval(10 / 0)`을 부릅니다.
3. `10 / 0`은 0으로 나누기입니다. 런타임 오류로 프로그램이 멈춥니다.

명세 7절은 "`&&`와 `||`는 short-circuit한다"고 정했습니다. 뜻은 이렇습니다.

> `&&`는 왼쪽을 먼저 계산한다. 왼쪽이 `false`이면 결과는 `false`이고, **오른쪽은 계산하지 않는다.**

이 규칙대로면 (나)의 값은 `false`입니다. 1번에서 왼쪽이 `false`로 나왔으므로 2번과 3번은 일어나지 않아야 합니다. 첫 시도는 명세와 다른 결과를 냅니다.

오른쪽을 계산하지 않는 규칙을 **단락 평가**(short-circuit evaluation)라고 합니다. 이렇게 정한 이유는 프로그래머가 왼쪽을 오른쪽의 안전 검사로 쓰기 때문입니다. 변수가 생기면(6단원) `b != 0 && a / b == 5`처럼 씁니다. `b`가 0일 때 `a / b`가 계산되면 안 됩니다.

### 고친 코드

```c
case NODE_LOGICAL: {
    Value left = eval(n->as.logical.lhs);
    if (n->as.logical.op == LOGICAL_AND) {
        if (!left.b) {
            return left;                        /* 왼쪽이 false이면 결과는 false */
        }
        return eval(n->as.logical.rhs);         /* 왼쪽이 true이면 결과는 오른쪽의 값 */
    }
    if (left.b) {
        return left;                            /* ||: 왼쪽이 true이면 결과는 true */
    }
    return eval(n->as.logical.rhs);             /* ||: 왼쪽이 false이면 결과는 오른쪽의 값 */
}
```

첫 시도와 달라진 점은 하나입니다. `eval(n->as.logical.rhs)`가 `if` 뒤로 갔습니다. 왼쪽 값을 본 다음에, 필요할 때만 오른쪽을 계산합니다.

(나) `2 < 1 && 10 / 0 == 5`를 넣고 실행합니다.

1. `eval(2 < 1)`은 `bool false`를 돌려줍니다.
2. 연산자가 `&&`이고 `left.b`가 `false`입니다. `left`를 돌려줍니다.
3. 값은 `false`입니다. `eval(10 / 0 == 5)`는 호출되지 않았습니다.

(가) `1 < 2 && !false`를 넣고 실행합니다.

1. `eval(1 < 2)`는 `bool true`를 돌려줍니다.
2. 연산자가 `&&`이고 `left.b`가 `true`입니다. `eval(!false)`를 부릅니다.
3. `eval(!false)`는 `bool true`를 돌려줍니다.
4. 값은 `true`입니다.

`||`는 `&&`와 판정이 반대입니다. 두 연산자를 한 표에 적습니다.

| 왼쪽의 값 | `&&`의 결과 | `&&`가 오른쪽을 계산하는가 | `\|\|`의 결과 | `\|\|`가 오른쪽을 계산하는가 |
|---|---|---|---|---|
| `false` | `false` | 아니오 | 오른쪽의 값 | 예 |
| `true` | 오른쪽의 값 | 예 | `true` | 아니오 |

### 다른 연산자와 다른 점

`<`의 `eval`은 두 자식을 모두 계산한 다음 값을 합칩니다. `&&`의 `eval`에는 `if`가 있습니다. 왼쪽 값을 보고, 오른쪽을 계산할지 말지를 정합니다.

| | `<`, `+` 등 | `&&`, `\|\|` |
|---|---|---|
| 왼쪽 자식 | 항상 계산한다 | 항상 계산한다 |
| 오른쪽 자식 | 항상 계산한다 | 왼쪽 값에 따라 계산하거나 계산하지 않는다 |
| `eval` 코드의 모양 | 값 두 개를 구해 합친다 | 값 하나를 구하고 `if`로 나눈다 |

이 차이는 코드 생성기에 그대로 옮겨 갑니다. `<`는 두 자식의 코드를 차례로 실행한 뒤 `cmp` 명령으로 합칩니다. `&&`는 왼쪽 자식의 코드를 실행한 뒤, 결과에 따라 오른쪽 자식의 코드를 건너뜁니다. 건너뛰는 데에는 `if` 문의 코드와 같은 도구(레이블과 조건 분기)를 씁니다. 5단원 7.4절에서 직접 짭니다.

위 코드는 `&&`와 `||`를 `NODE_LOGICAL`이라는 노드로 따로 둔 모양입니다. 두 연산자를 `BinaryOp`에 넣었다면, `NODE_BINARY`의 `case`에서 두 자식을 계산하는 줄보다 **앞에서** `&&`와 `||`를 갈라야 합니다. 두 자식을 계산한 뒤에 가르면 첫 시도와 같은 코드가 됩니다.

---

## 한 문장 정리

식의 값은 트리를 따라 도는 함수 `eval`로 정해지고, `&&`와 `||`는 왼쪽 값을 보고 오른쪽을 계산할지 정한다는 점에서 다른 연산자와 다릅니다.

## 확인 (3--4절)

**1.** `2 * 3 + 4 * 5`에서 트리의 모양이 정하는 것은 무엇입니까?

① `2 * 3`을 `4 * 5`보다 먼저 계산한다  ② 두 곱셈의 결과를 더한다  ③ 둘 다

**2.** `true || 10 / 0 == 5`의 값은 무엇입니까?

① 런타임 오류  ② `true`  ③ `false`

**3.** `true && 10 / 0 == 5`의 값은 무엇입니까?

① 런타임 오류  ② `true`  ③ `false`

**4.** `10 / 0 == 5 && false`의 값은 무엇입니까?

① 런타임 오류  ② `false`. 오른쪽이 `false`이므로 왼쪽을 계산하지 않는다  ③ `true`

<details>
<summary>답 보기</summary>

1. ②입니다. 트리는 무엇과 무엇을 계산하는지만 정합니다. 두 곱셈 가운데 어느 쪽을 먼저 계산하는지는 평가 순서가 정합니다(Mini-C는 왼쪽부터).
2. ②입니다. `||`는 왼쪽이 `true`이면 오른쪽을 계산하지 않습니다. `10 / 0`은 계산되지 않습니다.
3. ①입니다. `&&`는 왼쪽이 `true`이면 오른쪽을 계산합니다. `10 / 0`이 계산되어 프로그램이 멈춥니다.
4. ①입니다. 왼쪽을 항상 먼저 계산합니다. 왼쪽에서 0으로 나누므로 오른쪽을 볼 기회가 없습니다. 단락 평가는 왼쪽 값을 보고 오른쪽을 건너뛰는 규칙이고, 그 반대 방향은 없습니다.

</details>

<details>
<summary>더 알고 싶으면</summary>

- C는 `+` 같은 대부분의 이항 연산자에서 두 피연산자의 평가 순서를 정하지 않습니다([C11 N1570 6.5절](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf)). `&&`와 `||`는 C에서도 왼쪽부터 계산하고 단락 평가합니다. Java는 모든 피연산자를 왼쪽부터 평가한다고 정했습니다([JLS 15.7](https://docs.oracle.com/javase/specs/jls/se17/html/jls-15.html)). Mini-C는 Java와 같은 선택입니다.
- [Crafting Interpreters 7장](https://craftinginterpreters.com/evaluating-expressions.html)이 같은 `eval`을 Java로 만듭니다. [9장](https://craftinginterpreters.com/control-flow.html)은 `&&`와 `||`를 다른 이항 연산자와 다른 노드로 둡니다.

</details>
