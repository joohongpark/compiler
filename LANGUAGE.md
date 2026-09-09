# Mini-C v1 언어 명세

이 문서는 첫 컴파일러가 받아들일 언어의 규범적 기준이다. 예제 코드나 현재 구현이 이 문서와 충돌하면 이 문서를 우선하며, 의미를 바꿀 때는 명세와 테스트를 먼저 갱신한다.

## 1. 설계 목표

Mini-C는 C의 문법적 외형 일부를 사용하지만 C의 부분집합과 정확히 같지는 않다. 학습에 방해되는 우연한 복잡성은 제거하고, 컴파일러의 핵심 단계를 드러내는 규칙은 명시적으로 정의한다.

- 정적 타입 언어다.
- 모든 식의 평가 순서는 왼쪽에서 오른쪽이다.
- `bool`과 `int` 사이에 암시적 변환이 없다.
- 함수 이름은 중복될 수 없고 함수 overloading은 없다.
- 함수 시그니처는 프로그램 전체에서 먼저 수집하므로 상호 재귀를 허용한다.
- v1에는 전처리기, 포인터, 배열, 구조체, 부동소수점, 문자열이 없다.

## 2. 소스 텍스트와 위치

- 소스는 v1에서 ASCII 바이트열로 제한한다.
- 탭, 공백, carriage return, line feed는 토큰 사이의 공백이다.
- `CRLF`는 하나의 줄바꿈으로 센다.
- source span은 반열린 구간 `[start, end)`이며 byte offset, 1부터 시작하는 line과 column을 보관한다.
- 탭의 column 증가는 v1에서 1이다. 화면 정렬은 진단 renderer의 책임이다.

## 3. 주석과 토큰

다음 두 주석을 허용한다.

```c
// 줄 끝까지 주석
/* 블록 주석 */
```

블록 주석은 중첩되지 않는다. 닫히지 않은 블록 주석은 lexing 오류다.

### 키워드

```text
bool  else  false  if  int  return  true  void  while
```

### 식별자

```text
IDENT = [A-Za-z_][A-Za-z0-9_]*
```

키워드 전체와 정확히 일치하는 lexeme만 키워드다. 예를 들어 `ifx`는 식별자다. 이름 비교는 대소문자를 구분한다.

### 정수 리터럴

```text
INT_LITERAL = [0-9]+
```

정수 리터럴은 부호 없는 10진수로 lexing한 뒤 값 범위를 검사한다. 음수는 리터럴의 일부가 아니라 unary `-` 식이다. `123abc`는 `INT_LITERAL("123")`와 `IDENT("abc")`가 아니라 하나의 잘못된 숫자 lexeme으로 진단한다.

허용되는 리터럴 값은 `0`부터 `9223372036854775807`까지다. 최소 정수 `-9223372036854775808` 표기는 v1에서 별도 예외 없이 범위 밖 리터럴로 거부한다.

### 기호

```text
( ) { } , ;
+ - * / %
! && ||
= == != < <= > >=
```

여러 길이의 연산자는 maximal munch를 따른다. 예를 들어 `==`는 `=` 두 개가 아니라 하나의 토큰이다.

## 4. 문법

문법은 EBNF로 표기한다. `{ X }`는 0회 이상, `[ X ]`는 선택을 뜻한다.

```text
program       = { declaration } EOF ;

declaration   = type IDENT declaration_rest ;
declaration_rest
              = [ "=" expression ] ";"
              | "(" [ parameters ] ")" block ;

parameters    = parameter { "," parameter } ;
parameter     = type IDENT ;
type          = "int" | "bool" | "void" ;

block         = "{" { block_item } "}" ;
block_item    = variable_declaration | statement ;
variable_declaration
              = type IDENT [ "=" expression ] ";" ;

statement     = block
              | if_statement
              | while_statement
              | return_statement
              | expression_statement ;

if_statement  = "if" "(" expression ")" statement
                [ "else" statement ] ;
while_statement
              = "while" "(" expression ")" statement ;
return_statement
              = "return" [ expression ] ";" ;
expression_statement
              = [ expression ] ";" ;

expression    = assignment ;
assignment    = logical_or [ "=" assignment ] ;
logical_or    = logical_and { "||" logical_and } ;
logical_and   = equality { "&&" equality } ;
equality      = comparison { ( "==" | "!=" ) comparison } ;
comparison    = term { ( "<" | "<=" | ">" | ">=" ) term } ;
term          = factor { ( "+" | "-" ) factor } ;
factor        = unary { ( "*" | "/" | "%" ) unary } ;
unary         = ( "!" | "+" | "-" ) unary | primary ;
primary       = INT_LITERAL
              | "true"
              | "false"
              | IDENT [ "(" [ arguments ] ")" ]
              | "(" expression ")" ;
arguments     = expression { "," expression } ;
```

`else`는 가장 가까운 아직 `else`가 없는 `if`에 결합한다. 파서는 이 규칙을 적용하며 dangling-else에 대해 경고하지 않는다.

## 5. 이름과 스코프

- 최상위 이름 공간에는 전역 변수와 함수가 함께 들어간다.
- 같은 스코프에서 이름을 두 번 선언할 수 없다.
- 내부 블록은 외부 지역 변수 또는 전역 변수와 같은 이름을 선언해 shadowing할 수 있다.
- 함수 매개변수와 함수 본문의 최상위 지역 변수는 같은 스코프에 속한다.
- 변수의 이름은 initializer를 포함한 선언 전체가 끝난 뒤부터 유효하다. 따라서 `int x = x;`의 initializer에서 새 `x`는 아직 보이지 않는다.
- 전역 변수 initializer에서는 앞에서 선언된 전역 변수만 참조할 수 있다.
- 함수 본문에서는 뒤에 정의된 함수를 포함해 모든 함수 시그니처를 참조할 수 있고, 선언 위치와 무관하게 모든 전역 변수를 참조할 수 있다. 전역 initializer의 실행은 모든 함수 본문 실행보다 앞서기 때문이다.
- 함수와 전역 변수의 initializer 실행 순환은 허용하지 않는다.

## 6. 타입 규칙

### 선언

- 함수 반환 타입만 `void`일 수 있다.
- 변수와 매개변수의 타입으로 `void`를 사용할 수 없다.
- initializer가 있으면 선언된 변수 타입과 정확히 같아야 한다.
- initializer가 없는 `int` 변수는 `0`, `bool` 변수는 `false`로 초기화된다.

### 연산자

| 형태 | 피연산자 | 결과 |
|---|---|---|
| unary `+`, `-` | `int` | `int` |
| `+`, `-`, `*`, `/`, `%` | `int`, `int` | `int` |
| `<`, `<=`, `>`, `>=` | `int`, `int` | `bool` |
| `==`, `!=` | 서로 같은 비-`void` 타입 | `bool` |
| unary `!` | `bool` | `bool` |
| `&&`, `||` | `bool`, `bool` | `bool` |
| `=` | 할당 가능한 변수, 같은 타입의 값 | 변수 타입 |

assignment의 왼쪽은 이름 해석된 변수여야 한다. 리터럴, 함수 호출 결과, 일반 식에는 할당할 수 없다. assignment는 오른쪽 결합이고 나머지 이항 연산자는 왼쪽 결합이다.

### 제어 흐름과 반환

- `if`와 `while`의 조건은 `bool`이어야 한다.
- `void` 함수의 `return`에는 값이 없어야 한다.
- 비-`void` 함수의 `return`에는 함수 반환 타입과 같은 값이 있어야 한다.
- 비-`void` 함수는 모든 도달 가능한 경로에서 값을 반환해야 한다.
- `void` 함수가 본문의 끝에 도달하면 암시적으로 반환한다.

### 함수 호출

- 호출 대상은 함수 이름이어야 한다.
- 인자 수와 각 인자 타입은 매개변수와 정확히 일치해야 한다.
- v1에는 variadic function과 default argument가 없다.
- `void` 함수 호출은 expression statement로만 사용할 수 있다.

## 7. 실행 의미

- `int`는 64비트 2의 보수 정수다.
- `+`, `-`, `*`, unary `-`는 64비트 modulo 연산이다.
- `/`는 0 방향으로 버림하고 `%`는 `a == (a / b) * b + (a % b)`를 만족한다.
- 0으로 나누거나 나머지를 구하면 런타임 오류다.
- `INT64_MIN / -1`의 결과는 `INT64_MIN`, 나머지는 0으로 정의한다.
- 비교는 signed 비교다.
- 식과 함수 인자는 왼쪽에서 오른쪽으로 평가한다.
- `&&`와 `||`는 short-circuit한다.
- `while`은 조건을 각 반복 전에 평가한다.
- 전역 initializer는 소스에 나타나는 순서로, `main` 호출 전에 한 번 실행한다.
- 함수 호출 깊이에는 한도가 있으며, 한도를 넘는 호출은 런타임 오류다. 한도 값은 구현이 정하되 1024 이상이어야 하고, 해석기·VM·네이티브 실행이 같은 한도를 공유한다. 잘못된 입력이 깊은 재귀로 구현을 crash시키는 것은 9절에 따라 버그다.

컴파일러 자체의 C 연산에서 signed overflow를 일으켜 Mini-C의 modulo 의미를 구현해서는 안 된다. 해석기와 상수 접기는 unsigned 연산이나 명시적인 검사로 같은 의미를 구현해야 한다.

## 8. 프로그램 시작과 종료

- 실행 가능한 프로그램에는 정확히 하나의 `int main()`이 있어야 한다.
- `main`은 매개변수를 받지 않는다.
- `main`의 반환값은 프로세스 종료 코드로 전달된다. 운영체제에서 관찰되는 종료 코드의 비트 폭은 호스트 규칙을 따른다.

## 9. 진단 최소 요건

각 진단은 다음 정보를 갖는다.

- 안정적인 오류 코드
- 짧은 제목
- primary source span
- 필요한 경우 관련 선언의 secondary span
- 구문 분석을 계속할 수 있는지 여부

v1 컴파일러는 적어도 lexing, parsing, name resolution, type checking, runtime 오류를 구분한다. 잘못된 사용자 입력으로 assertion failure나 compiler crash가 발생하면 버그다.

## 10. 단계별 기능 개방

구현은 전체 문법을 한 번에 받지 않는다.

1. L0: 정수·불리언 리터럴과 연산자
2. L1: 지역 변수, block, `if`, `while`
3. L2: 함수, 호출, 재귀
4. L3: 전역 변수와 상호 재귀
5. L4: 전체 진단 및 오류 복구

각 수준의 테스트는 이후 수준에서도 계속 통과해야 한다.

## 11. v2 후보

다음 기능은 v1을 완성한 뒤 별도 명세 변경으로 추가한다.

- `char`, 문자열, 배열
- 포인터와 address/dereference
- `for`, `break`, `continue`
- 구조체와 필드 접근
- 명시적 형 변환
- 별도 compilation unit과 external linkage

