# 소스 코드가 실행 파일이 되기까지

> 0단계에서 읽은 기초 문서다. 지금 단원 순서에서도 그대로 쓴다. 단원 문서가 가리키는 절만 다시 펼치면 된다.

다음 Mini-C 프로그램을 하나의 예로 삼아, 소스 파일이 실행 파일로 바뀌는 전체 과정을 살펴본다.

```c
int main() {
    int total = 40 + 2;
    return total;
}
```

이 강의의 목표는 각 단계를 구현하는 것이 아니라 다음 세 가지를 구분하는 것이다.

- 각 단계는 무엇을 입력받고 무엇을 출력하는가?
- 같은 프로그램이 단계마다 어떤 모습으로 표현되는가?
- 잘못된 프로그램을 어느 단계가 거부해야 하는가?

전체 경로부터 보면 다음과 같다.

```text
source
  → lexer
  → tokens
  → parser
  → AST
  → semantic analysis
  → IR
  → code generation
  → assembly
  → object file
  → executable
```

실제 컴파일러는 단계를 더 잘게 나누거나 일부를 합치기도 한다. 이 문서에서는 우리가 만들 Mini-C 컴파일러의 구조를 기준으로 설명한다.

## 1. 출발점은 구조 없는 문자들의 나열이다

사람은 소스 코드를 보자마자 `int`를 타입으로, `main`을 함수 이름으로 이해한다. 하지만 컴파일러가 파일에서 처음 읽는 것은 문자로 해석될 바이트들의 나열이다.

```text
i n t   m a i n ( )   { ...
```

이 상태에는 아직 함수, 선언, 덧셈 같은 계층 구조가 없다. 컴파일러는 입력을 읽으면서 각 문자의 위치도 함께 추적한다. 그래야 나중에 오류가 난 곳을 `2행 20열`처럼 알려 줄 수 있다.

공백을 모두 지워도 같은 프로그램이 되는 것은 아니다. 예를 들어 `int main`을 `intmain`으로 붙이면 두 단어가 아니라 하나의 이름으로 읽힌다. 첫 단계에서는 이처럼 **어디까지를 한 조각으로 볼 것인지** 결정해야 한다.

## 2. Lexer: 원문을 분류된 조각으로 바꾼다

`lexical`은 “어휘의”라는 뜻이다. **어휘 분석기(lexer)**는 원문을 언어의 어휘 규칙에 따라 나누고, 각 조각을 분류한다.

컴파일러 문맥에서 `lexer`, `tokenizer`, `scanner`는 흔히 같은 역할을 가리킨다. 이 과정에서는 구성요소를 `lexer`, 그 작업을 `lexing`이라고 부른다. 별도의 `tokenizer → lexer` 두 단계는 두지 않는다. [Python 언어 문서도 lexical analyzer를 tokenizer라고도 부르며, 그 결과가 parser의 입력이 된다고 설명한다.](https://docs.python.org/3/reference/lexical_analysis.html)

### 2.1 Lexeme, token kind, token

다음 한 줄을 lexer가 읽는다고 하자.

```c
int age = 42;
```

Lexer는 이를 다음과 같이 처리한다.

| 실제 원문 조각 | 분류 |
|---|---|
| `int` | `TOKEN_KW_INT` |
| `age` | `TOKEN_IDENTIFIER` |
| `=` | `TOKEN_EQUAL` |
| `42` | `TOKEN_INTEGER_LITERAL` |
| `;` | `TOKEN_SEMICOLON` |

여기에서 비슷해 보이는 세 용어를 구분해야 한다.

| 용어 | 이 과정에서의 뜻 | 위 예 |
|---|---|---|
| lexeme | token 하나로 인식한 실제 원문 구간 | `age` |
| token kind | 그 원문 구간의 종류 | `TOKEN_IDENTIFIER` |
| token | kind, 위치, 선택적 값을 묶어 lexer가 내보내는 기록 | `{ kind, start, length }` |

`lexeme`은 “의미를 가진 최소 단위”가 아니다. `;`도 lexeme이고, `<=`처럼 두 글자가 lexeme 하나가 될 수도 있다. 정확히는 **어휘 규칙에 따라 token 하나로 인식된 연속된 원문 구간**이다.

`token`이라는 말은 원래 작은 표지나 증표라는 느낌의 단어다. 여기서는 lexer가 parser에게 넘기는 **분류된 조각의 기록 한 건**이라고 생각하면 된다. 예를 들어 정수 리터럴 token은 다음 정보를 가질 수 있다.

```text
Token {
    kind: TOKEN_INTEGER_LITERAL,
    start: 10,
    length: 2,
    integer_value: 42
}
```

원문 `"42"`를 구조체 안에 복사할 필요는 없다. 원본 source buffer와 `start`, `length`를 보관하면 lexeme을 다시 찾을 수 있다.

Token kind는 컴파일러 내부의 enum 이름이므로 구현자가 정한다.

- `KW`는 keyword의 약자다. 따라서 `TOKEN_KW_INT`는 “`int` 키워드”라는 뜻이다.
- `IDENTIFIER`는 변수나 함수 등에 붙이는 이름을 뜻한다.
- `INTEGER_LITERAL`은 소스에 직접 적힌 정수 값을 뜻한다.
- `EOF`는 end of file의 약자로, 입력이 끝났음을 parser에 알리는 특별한 kind다.

이 철자들은 이론에서 강제하는 표준 명칭이 아니다. 예를 들어 실제 Clang은 비슷한 종류에 `tok::kw_int`, `tok::identifier`, `tok::numeric_constant` 같은 이름을 사용한다. [Clang의 실제 token kind 정의](https://github.com/llvm/llvm-project/blob/main/clang/include/clang/Basic/TokenKinds.def)

### 2.2 경계를 찾는 일과 분류하는 일

우리 lexer는 원문을 미리 모두 잘라 놓은 뒤 나중에 분류하지 않는다. 입력을 왼쪽에서 오른쪽으로 읽으면서 **경계와 kind를 함께 결정해 token을 반환한다.**

식별자처럼 생긴 입력은 다음 순서로 처리한다.

```text
영문자 또는 '_'로 시작했는가?
  → 식별자에 올 수 있는 문자를 끝까지 읽는다.
  → 완성된 lexeme이 keyword table에 있는가?
      예: "int"     → TOKEN_KW_INT
      예: "integer" → TOKEN_IDENTIFIER
```

`integer`를 읽다가 앞의 `int`에서 멈추면 안 된다. 먼저 식별자 규칙에 맞는 가장 긴 구간을 읽고, 완성된 `integer` 전체가 키워드인지 확인한다.

기호도 마찬가지다. 현재 문자가 `=`일 때 다음 문자까지 `=`이면 `==` token을 만들고, 아니면 `=` token을 만든다.

Lexer가 붙이는 분류는 아직 프로그램의 완전한 의미가 아니다. `TOKEN_IDENTIFIER`만으로는 그 이름이 변수인지 함수인지, 어느 선언을 가리키는지 알 수 없다. Lexer의 출력은 다음 단계가 문법 구조를 찾을 수 있을 정도의 **어휘적 분류**다.

## 3. Parser: 평평한 token 나열에서 구조를 찾는다

Token stream에는 순서만 있고 부모·자식 관계는 없다.

```text
INTEGER_LITERAL(1) PLUS INTEGER_LITERAL(2) STAR INTEGER_LITERAL(3)
```

**구문 분석기(parser)**는 문법을 사용해 이 나열이 유효한 프로그램인지 검사하고, 어떤 token들이 하나의 식·문장·선언을 이루는지 결정한다. 예를 들어 곱셈의 우선순위가 덧셈보다 높다면 위 token들은 `1 + (2 * 3)` 구조가 된다.

Lexer와 parser의 책임은 다르다.

- Lexer는 `total`을 identifier로 분류한다.
- Parser는 `int total = ...;`이라는 배열을 보고 `total`이 변수 선언의 이름 자리에 있다고 판단한다.

### 3.1 Parse tree와 AST

다음과 같은 단순한 문법으로 `40 + 2`를 분석한다고 하자.

```text
Expression → Expression "+" Term | Term
Term       → INTEGER_LITERAL
```

문법 규칙이 적용된 모습을 그대로 보존한 **parse tree**는 다음과 같다.

```text
Expression
├── Expression
│   └── Term
│       └── INTEGER_LITERAL("40")
├── "+"
└── Term
    └── INTEGER_LITERAL("2")
```

Parse tree에는 문법의 중간 단계와 구두점이 드러난다. 반면 **AST(Abstract Syntax Tree, 추상 구문 트리)**는 이후 분석과 실행에 필요한 관계를 중심으로 압축한다.

```text
BinaryAdd
├── Integer(40)
└── Integer(2)
```

Parser는 알고리즘 또는 프로그램 구성요소이고, parse tree와 AST는 자료구조다. Parser가 반드시 parse tree를 먼저 만들어야 하는 것은 아니다. 우리 Mini-C parser는 token을 소비하면서 **AST를 직접 만든다.** Parse tree는 문법이 어떻게 적용되는지 배우기 위한 개념으로 사용하되 별도 자료구조로 구현하지 않는다.

전체 예제의 AST를 단순화하면 다음과 같다.

```text
FunctionDecl
├── return_type: Int
├── name: "main"
└── body: Block
    ├── VariableDecl
    │   ├── name: "total"
    │   └── initializer: BinaryAdd
    │       ├── Integer(40)
    │       └── Integer(2)
    └── Return
        └── Name("total")
```

괄호, 중괄호, 세미콜론은 구조를 알아내는 데 사용되었지만 AST 노드로 남지 않았다. 원문을 그대로 복원해야 하는 formatter 같은 도구는 이런 정보도 보존하는 concrete syntax tree를 선택할 수 있다.

## 4. Semantic analysis: 구조가 언어 규칙에 맞는지 검사한다

AST가 만들어졌다고 프로그램의 의미가 모두 정해진 것은 아니다. **의미 분석(semantic analysis)**에서는 주로 이름과 타입을 검사한다.

### 4.1 Name resolution

다음 코드에는 철자가 같은 `total`이 두 개 있다.

```c
int total = 1;
{
    int total = 2;
    return total;
}
```

안쪽 `return total`은 가까운 블록에서 선언한 `total`을 가리킨다. **Name resolution**은 이름이 사용된 AST 노드를 실제 선언과 연결한다.

```text
Name("total") → Symbol(local variable #7)
```

선언되지 않은 이름을 사용했다면 이 단계에서 오류를 낸다.

### 4.2 Type checking

이름을 찾았더라도 그 값을 해당 위치에서 사용할 수 있는지는 별개의 문제다.

```c
bool ready = true;
int result = ready + 1;
```

`ready`의 선언은 찾을 수 있지만 Mini-C에서 `+`는 정수끼리만 허용한다. **Type checker**는 각 식의 타입을 계산하고 이런 위반을 거부한다.

```text
BinaryAdd : int
├── Name("a") : int
└── Integer(1) : int
```

이 단계가 끝나면 identifier가 어느 선언을 가리키는지, 각 식의 타입이 무엇인지가 확정된다. 이것이 lexer의 token kind보다 더 깊은 의미 정보다.

## 5. IR: 소스 중심의 구조를 단순한 연산으로 낮춘다

AST는 소스 언어의 문법과 가깝다. 코드 생성과 최적화에는 연산을 더 단순하고 일정한 형태로 펼친 **IR(Intermediate Representation, 중간 표현)**이 편리하다.

예를 들어 다음 대입을 보자.

```c
x = a + b * c;
```

AST는 식의 계층을 나타낸다.

```text
Assign(x)
└── Add
    ├── Name(a)
    └── Multiply
        ├── Name(b)
        └── Name(c)
```

이를 three-address 형태의 IR로 낮추면 각 명령이 단순해진다.

```text
t1 = mul b, c
t2 = add a, t1
store x, t2
```

IR을 두는 이유는 다음과 같다.

- 복잡한 식을 작은 연산으로 나눌 수 있다.
- 값이 정의되고 사용되는 지점을 추적하기 쉽다.
- 최적화를 소스 문법과 기계 명령 사이의 공통 표현에서 수행할 수 있다.
- 하나의 front end에 여러 target backend를 연결하기 쉽다.

IR은 LLVM만의 개념이 아니다. GCC도 source에 가까운 tree 표현을 GIMPLE로 낮춰 최적화하고, 이후 더 기계에 가까운 RTL을 거쳐 코드를 생성한다. 우리 컴파일러도 같은 일반 원리를 작은 선형 IR로 경험한다. [GCC의 GIMPLE 설명](https://gcc.gnu.org/onlinedocs/gccint/GIMPLE.html), [GCC의 RTL 설명](https://gcc.gnu.org/onlinedocs/gccint/Reading-RTL.html)

## 6. Code generation과 시스템 도구

**Code generator**는 IR 연산을 대상 CPU의 명령으로 바꾼다. 이 프로젝트의 첫 native target은 AArch64다.

`40 + 2`가 컴파일 중 미리 계산되었다면 함수의 핵심은 다음과 같은 assembly가 될 수 있다.

```asm
mov w0, #42
ret
```

우리는 assembly text까지 생성하고, 그 뒤에는 시스템 도구를 사용한다.

```text
Mini-C source
  → 우리 compiler
  → AArch64 assembly
  → assembler
  → object file
  → linker
  → executable
```

- **Assembler**는 assembly를 기계 명령과 부가 정보가 든 object file로 바꾼다.
- **Linker**는 여러 object file과 필요한 runtime·library를 연결하고 주소를 확정해 executable을 만든다.

첫 버전에서 object-file 형식까지 직접 만들지 않는 이유는 lexer, parser, semantic analysis, IR, code generation이라는 핵심 학습 범위에 집중하기 위해서다.

## 7. 단계마다 책임지는 오류가 다르다

각 단계는 자신이 이해할 수 있는 정보만 검사한다.

| 입력 예 | 문제 | 담당 단계 |
|---|---|---|
| `@` | Mini-C token을 시작할 수 없는 문자 | lexer |
| `int main( {` | 문법상 `)`가 필요한 위치 | parser |
| `return missing;` | 연결할 선언이 없음 | name resolution |
| `bool x = 3;` | 선언 타입과 초기값 타입이 다름 | type checker |
| `return 10 / n;`에서 `n == 0` | 실행 중 0으로 나눔 | runtime |

Lexer가 타입 오류를 판단하려면 scope와 타입 규칙까지 알아야 하므로 단계의 경계가 무너진다. 오류는 일반적으로 그 오류를 정확히 설명할 수 있는 가장 이른 단계에서 보고한다.

전체 변환을 한 줄의 예로 다시 연결하면 다음과 같다.

```text
"int total = 40 + 2;"
  → lexer
TOKEN_KW_INT TOKEN_IDENTIFIER TOKEN_EQUAL
TOKEN_INTEGER_LITERAL TOKEN_PLUS TOKEN_INTEGER_LITERAL TOKEN_SEMICOLON
  → parser
VariableDecl(name=total, initializer=Add(Integer(40), Integer(2)))
  → semantic analysis
VariableDecl(symbol=#3, type=int, initializer=Add<int>)
  → IR lowering
t1 = add 40, 2
store #3, t1
  → code generation / assembler / linker
executable
```

각 단계는 같은 내용을 보기 좋게 다시 쓰는 데 그치지 않는다. 다음 단계에 필요한 정보를 명시하고, 더는 필요 없는 표면적 세부사항을 버린다.

## 8. 이해 점검

문서를 보지 않고 다음 질문에 답해 본다. 답을 보내면 용어 암기보다 단계의 책임을 제대로 구분했는지를 기준으로 평가한다.

1. `TOKEN_IDENTIFIER("apple")`에서 lexeme과 token kind는 각각 무엇인가?
2. Lexer는 `int`와 `integer`를 어떤 순서로 구분하는가?
3. Token에 변수의 타입이나 연결된 선언 정보가 아직 없는 이유는 무엇인가?
4. Parser, parse tree, AST는 각각 프로그램 구성요소인가, 자료구조인가?
5. 우리 Mini-C parser가 parse tree를 별도로 만들지 않아도 되는 이유는 무엇인가?
6. Name resolution과 type checking은 무엇을 서로 다르게 검사하는가?
7. AST가 있는데도 IR을 만드는 이유를 두 가지 설명하라.
8. Assembler와 linker의 역할을 각각 한 문장으로 설명하라.

다음 강의: [문법은 토큰의 구조를 어떻게 표현하는가](grammar-basics.md)
