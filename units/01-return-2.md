# 1단원: `return 2;`를 실행 파일로

이 단원이 끝나면 다음 세 줄이 동작합니다.

```sh
build/minic tests/golden/unit01/valid/return_2.mc -o build/out.s
cc build/out.s -o build/prog
./build/prog; echo $?       # 2
```

`int main() { return 2; }`라는 한 줄짜리 프로그램이 우리 컴파일러를 거쳐 AArch64 어셈블리가 되고, 실행 파일이 되어, 종료 코드 2를 냅니다. 프로그램은 작지만 소스에서 실행 파일까지 가는 길은 실제 컴파일러와 똑같습니다. 렉서, 파서, 코드 생성기, 어셈블러를 모두 이번에 처음 거칩니다.

처음 만드는 것들이라 이 단원은 대부분 이 문서의 코드를 **따라 치는** 방식으로 진행합니다. 그 대신 그냥 치지 않고, 칠 때마다 "이 코드가 무엇을 낼지"를 먼저 예측하고 실행해서 맞혀 봅니다. 마지막에는 따라 친 코드가 통과하지 못하는 테스트 세 개가 남는데, 그것을 혼자 고치는 것이 이 단원의 변형 과제입니다. 다음 단원부터는 따라 치는 부분이 점점 줄어듭니다.

## 할 일 목록

이 단원에서 할 일은 아래 표가 전부입니다. 위에서부터 하나씩 하면 되고, 본문에서 `▶ 할 일 N` 표시를 찾으면 그 번호의 설명이 있습니다. 표시가 없는 본문은 읽기만 하면 됩니다. "노트" 열에 ○가 있는 항목은 [`note/unit01.md`](../note/unit01.md)의 같은 번호 칸에 답을 씁니다.

| 번호 | 할 일 | 절 | 노트 | 예상 시간 |
|---|---|---|---|---|
| 1 | 지난 내용 세 문제에 보지 않고 답하기 | 1 | ○ | 10분 |
| 2 | clang으로 목표 입력의 정답 확인하기 | 2 | | 5분 |
| 3 | `src/lexer.c` 따라 치기 | 3.2 | | 40분 |
| 4 | 토큰 열을 예측하고 실행해 비교하기 | 3.2 | ○ | 15분 |
| 5 | `src/parser.c` 따라 치기 | 3.3 | | 30분 |
| 6 | 진단 두 줄과 AST를 예측하고 실행해 비교하기 | 3.3 | ○ | 10분 |
| 7 | `src/codegen.c` 따라 치기 | 3.4 | | 10분 |
| 8 | 어셈블리를 예측하고 실행해 비교하기 | 3.4 | ○ | 5분 |
| 9 | 손으로 어셈블하고 링크해서 실행하기 | 3.5 | | 5분 |
| 10 | 테스트 통과 개수를 예측하고 `make check` 실행하기 | 4 | ○ | 10분 |
| 11 | 실패한 테스트 두 종류의 원인을 조사해 적기 | 4 | ○ | 20분 |
| 12 | 조사 결과를 5절의 설명과 비교하기 | 5 | | 15분 |
| 13 | 변형 과제 V1: 큰 정수 리터럴 | 6 | | 30--60분 |
| 14 | 변형 과제 V2: `123abc`를 렉서에서 거부하기 | 6 | | 20분 |
| 15 | `make check`와 `make sanitize`를 모두 통과시키기 | 6 | | - |
| 16 | 형식화 문제 네 개 풀기 | 7 | ○ | 60분 |
| 17 | 돌아보기 2--3문장 쓰기 | 8 | ○ | 10분 |
| 18 | 리뷰 요청하기 | 9 | | - |

할 일과 별개로, 몇몇 절 끝에는 **확인 문제**가 있습니다. 방금 읽은 내용을 제대로 잡았는지 스스로 보는 문제라서 노트에 쓰지 않아도 됩니다. 머릿속으로 답한 뒤 "답 보기"를 열어 보세요.

막히면 20--30분 뒤에 도움을 요청하세요. 처음 읽을 때는 표만 훑어보고 바로 1절로 가면 됩니다.

## 0. 이 단원의 파일

`src/`를 열어 보면 파일이 꽤 많지만, 이번에 직접 채울 파일은 세 개뿐입니다. 나머지는 미리 제공했습니다. 드라이버, 오류 출력, 디버그 출력은 컴파일러를 배우는 데 핵심이 아니고, 각 단계의 헤더는 "이 단계가 무엇을 받아서 무엇을 내야 하는가"라는 계약을 정해 두기 위해 미리 둔 것입니다.

| 파일 | 누가 | 내용 |
|---|---|---|
| `src/main.c` | 제공 | 드라이버. 파일을 읽고 렉서, 파서, 코드 생성기를 차례로 부릅니다 |
| `src/diag.h`, `src/diag.c` | 제공 | 위치와 단계가 붙은 오류 출력 |
| `src/dump.h`, `src/dump.c` | 제공 | `--tokens`, `--ast` 출력. 노드 종류가 늘면 학습자가 갈래를 추가합니다 |
| `src/lexer.h`, `src/ast.h`, `src/parser.h`, `src/codegen.h` | 제공 | 각 단계의 데이터 모양과 계약 |
| `src/lexer.c`, `src/parser.c`, `src/codegen.c` | **학습자** | 지금은 빈 스텁입니다. 할 일 3, 5, 7에서 채웁니다 |
| `tests/golden.sh`, `tests/golden/unit01/` | 제공 | clang과 결과를 비교하는 골든 테스트 18개. 지금은 전부 실패합니다 |
| `note/unit01.md` | 틀 제공, 학습자가 채움 | 예측, 조사, 형식화, 돌아보기의 답 |

테스트 파일 형식과 하네스 동작은 [docs/build.md](../docs/build.md)의 "골든 테스트" 절에 있습니다. 지금 읽지 않아도 됩니다.

## 1. 지난 내용 떠올리기

0단계에서 만든 `StringSlice`, `DynArray`, `Arena`는 이 단원 코드에서 바로 쓰입니다. 렉서는 토큰 글자를 슬라이스로 빌리고, 토큰들을 동적 배열에 담고, 파서는 AST 노드를 아레나에서 꺼냅니다. 그래서 따라 치기 전에 세 도구의 규칙을 한 번 떠올려 둡니다. 이 세 질문의 답은 3절의 코드 설명에서 다시 나옵니다.

**▶ 할 일 1.** 다음 세 문제에 보지 않고 답합니다. 다 쓴 뒤에 [archive/01-c-foundations.md](../archive/01-c-foundations.md)나 `src/*.h`의 계약 주석과 비교합니다.

1. `StringSlice`는 NUL 종료 문자열과 무엇이 다를까요? 소스 `"return 2;"` 안의 `return`을 예로 들어 답하세요.
2. `da_at`이 돌려준 포인터는 언제 무효가 될까요?
3. AST 노드를 아레나에 두면 노드는 언제, 어떻게 해제될까요?

## 2. 정답은 clang에게 묻습니다

우리 컴파일러가 만든 실행 파일이 맞게 동작하는지는 어떻게 알 수 있을까요? Mini-C 프로그램은 대부분 그대로 C 프로그램이기도 합니다. 그래서 같은 소스를 clang으로 컴파일해서 실행해 보면 정답이 나옵니다. 골든 테스트도 이 방식으로 정답을 정합니다.

```c
int main() { return 2; }
```

**▶ 할 일 2.** 다음을 실행합니다.

```sh
cc -x c tests/golden/unit01/valid/return_2.mc -o build/ref
./build/ref; echo $?        # 2
```

여기서 `$?`가 보여 주는 값이 프로세스의 **종료 코드**입니다. `main`이 돌려준 값이 그대로 나오는 것처럼 보이지만, 정확히는 그 값의 하위 8비트만 남습니다. 그래서 종료 코드는 0부터 255까지만 나옵니다. 예를 들어 `return 300;`이면 300을 256으로 나눈 나머지인 44가 나옵니다. 테스트 중 `exit_code_wraps`가 바로 이 경우입니다. 우리 컴파일러가 만든 실행 파일도 clang과 같은 값을 내야 합니다.

**확인 2.** `return 256;`과 `return 511;`을 실행하면 `$?`는 각각 얼마일까요?

<details>
<summary>답 보기</summary>

256은 256으로 나눈 나머지가 0이므로 **0**입니다. 511은 256 + 255이므로 **255**입니다. 종료 코드 0은 보통 "성공"을 뜻하므로, `return 256;`은 셸에서 성공한 것처럼 보입니다.

</details>

## 3. 렉서, 파서, 코드 생성기 따라 치기

따라 칠 때 지킬 것이 두 가지 있습니다.

첫째, 코드를 복사해 붙이지 말고 직접 칩니다. 손으로 치면 한 줄 한 줄을 읽게 되고, 읽으면서 "이 줄은 계약의 어느 문장을 지키는가"를 생각할 시간이 생깁니다.

둘째, 예측 할 일(4, 6, 8)에서는 반드시 노트에 먼저 적고 나서 실행합니다. 예측이 틀렸으면 왜 틀렸는지 한 줄 덧붙입니다. 틀린 예측이야말로 이 단원에서 가장 쓸모 있는 기록입니다. 무엇을 잘못 알고 있었는지가 거기에 정확히 남기 때문입니다.

### 3.1 전체 지도: 한 줄이 네 번 모양을 바꿉니다

컴파일러는 소스를 한 번에 어셈블리로 바꾸지 않습니다. 여러 단계를 거치며 조금씩 다른 모양으로 바꿉니다. 목표 입력이 어떻게 바뀌는지 보면 이렇습니다.

```text
소스 바이트       int main() { return 2; }
   │ 렉서
   ▼
토큰 열          'int'  identifier(main)  '('  ')'  '{'  'return'  integer(2)  ';'  '}'  EOF
   │ 파서
   ▼
AST              Function main
                 └── Return
                     └── IntLiteral 2
   │ 코드 생성기
   ▼
어셈블리 텍스트   _main:  mov x0, #2   ret
   │ 어셈블러와 링커 (cc)
   ▼
실행 파일         실행하면 종료 코드 2
```

렉서는 글자들을 의미 있는 덩어리(토큰)로 묶습니다. 파서는 토큰들이 문법에 맞는 순서로 놓였는지 확인하면서, 프로그램의 구조를 트리(AST)로 만듭니다. 코드 생성기는 그 트리를 따라가며 CPU 명령을 씁니다. 이 단원에서 할 일은 이 그림의 화살표 세 개를 직접 짜는 것입니다.

단계를 나누면 각 단계가 거부하는 입력도 나뉩니다.

| 단계 | 받는 것 | 내놓는 것 | 이 단계가 거부하는 입력의 예 |
|---|---|---|---|
| 렉서 | 바이트 열 | 토큰 열 | `@`처럼 어떤 토큰도 될 수 없는 글자 |
| 파서 | 토큰 열 | AST | `return 2 }`처럼 토큰은 맞지만 순서가 틀린 입력 |
| 코드 생성기 | AST | 어셈블리 텍스트 | 이 단원에서는 없습니다 |

**확인 3.1.** 다음 입력은 어느 단계가 거부할까요?

1. `int main() { return 2; } @`
2. `int return() { return 2; }`

<details>
<summary>답 보기</summary>

1. **렉서**입니다. 함수 자체는 멀쩡하지만, 렉서는 파서보다 먼저 소스 전체를 토큰으로 나눕니다. 맨 끝의 `@`에서 토큰을 만들 수 없으니 파서는 시작조차 하지 못합니다.
2. **파서**입니다. `return`은 렉서 입장에서 정상적인 키워드 토큰입니다. 문제는 함수 이름 자리에 식별자가 아니라 키워드가 왔다는 것이고, 이것은 순서의 문제입니다. 테스트 `keyword_as_name`이 이 경우입니다.

</details>

더 알고 싶으면 「소스에서 실행 파일까지」 2--3절과 6절([reference/source-to-executable.md](../reference/source-to-executable.md))을 보세요.

### 3.2 렉서

렉서는 소스를 처음부터 한 글자씩 봅니다. `int main()`을 읽는다면 이렇게 진행됩니다. `i`가 보이면 식별자가 시작된다는 뜻이니, 식별자에 쓸 수 있는 글자가 계속되는 동안 읽습니다. `i`, `n`, `t`까지 읽고 공백에서 멈춥니다. 읽은 글자 `int`가 키워드 표에 있으니 이 토큰은 `'int'`입니다. 공백은 건너뜁니다. 다시 `m`에서 식별자를 시작해 `main`까지 읽습니다. 이번에는 표에 없으니 식별자입니다. `(`는 그 자체로 토큰 하나입니다. 아래 코드는 이 과정을 그대로 옮긴 것입니다.

**토큰 하나의 모양.** 렉서가 만들어 내는 토큰은 `src/lexer.h`의 `Token`입니다.

| 필드 | 뜻 |
|---|---|
| `kind` | 토큰 종류. `TOK_KW_INT`, `TOK_IDENT` 같은 이름은 이 프로젝트가 붙인 것입니다 |
| `text` | 소스 버퍼 안의 이 토큰 글자들. 복사하지 않고 **빌립니다** |
| `pos` | 첫 글자의 줄과 열 |
| `value` | 정수 리터럴의 값. 다른 종류에서는 쓰지 않습니다 |

`text`가 왜 슬라이스일까요? 할 일 1의 1번 문제가 바로 이것입니다. 소스 `return 2;`에서 `return`의 여섯 바이트 바로 뒤에는 NUL이 아니라 공백이 있습니다. 그래서 NUL 종료 문자열로 만들려면 글자들을 어딘가에 복사하고 끝에 NUL을 붙여야 합니다. 슬라이스는 그럴 필요 없이 "소스의 몇 번째 바이트부터 몇 바이트"라고만 가리킵니다. 대신 토큰은 소스 버퍼를 빌려 쓰는 것이므로 소스 버퍼보다 오래 살 수 없습니다. `main.c`가 버퍼를 프로그램 끝까지 유지하는 이유가 이것입니다.

**계약.** `lex`는 소스 전체를 토큰으로 나눠 동적 배열에 넣고, 마지막에 `TOK_EOF`를 하나 더 넣습니다. 이 EOF 토큰은 파서를 편하게 해 줍니다. 파서는 "입력이 끝났나?"를 따로 묻지 않고, 다른 토큰과 똑같이 종류만 비교하면 됩니다.

**▶ 할 일 3.** 다음 코드를 `src/lexer.c`에 칩니다. 파일 전체입니다.

```c
#include <ctype.h>

#include "lexer.h"

const char *token_kind_name(TokenKind kind) {
    switch (kind) {
    case TOK_EOF:         return "end of file";
    case TOK_INT_LITERAL: return "integer literal";
    case TOK_IDENT:       return "identifier";
    case TOK_KW_INT:      return "'int'";
    case TOK_KW_RETURN:   return "'return'";
    case TOK_LPAREN:      return "'('";
    case TOK_RPAREN:      return "')'";
    case TOK_LBRACE:      return "'{'";
    case TOK_RBRACE:      return "'}'";
    case TOK_SEMICOLON:   return "';'";
    }
    return "?";
}

/* 렉서가 지금 어디를 읽고 있는가. 위치는 한 글자씩 전진할 때만 바뀐다. */
typedef struct {
    StringSlice src;
    size_t offset;
    size_t line;
    size_t column;
} Lexer;

static bool at_end(const Lexer *lx) {
    return lx->offset >= lx->src.length;
}

static char current(const Lexer *lx) {
    return lx->src.data[lx->offset];
}

static SourcePos here(const Lexer *lx) {
    return (SourcePos){ lx->offset, lx->line, lx->column };
}

/* 한 글자 전진한다. 줄바꿈은 '\n'만 센다. CRLF의 '\r'은 열만 하나 늘리고
   바로 뒤 '\n'이 줄을 바꾸므로, CRLF는 줄바꿈 하나가 된다. */
static void step(Lexer *lx) {
    if (current(lx) == '\n') {
        lx->line += 1;
        lx->column = 1;
    } else {
        lx->column += 1;
    }
    lx->offset += 1;
}

static bool is_digit(char c) {
    return c >= '0' && c <= '9';
}

static bool is_ident_start(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static bool is_ident_rest(char c) {
    return is_ident_start(c) || is_digit(c);
}

static TokenKind keyword_or_ident(StringSlice text) {
    if (slice_eq(text, slice_from_cstr("int"))) {
        return TOK_KW_INT;
    }
    if (slice_eq(text, slice_from_cstr("return"))) {
        return TOK_KW_RETURN;
    }
    return TOK_IDENT;
}

static bool single_char_kind(char c, TokenKind *kind) {
    switch (c) {
    case '(': *kind = TOK_LPAREN;    return true;
    case ')': *kind = TOK_RPAREN;    return true;
    case '{': *kind = TOK_LBRACE;    return true;
    case '}': *kind = TOK_RBRACE;    return true;
    case ';': *kind = TOK_SEMICOLON; return true;
    default:  return false;
    }
}

bool lex(StringSlice source, DynArray *tokens, Diag *diag) {
    Lexer lx = { source, 0, 1, 1 };
    while (!at_end(&lx)) {
        char c = current(&lx);
        SourcePos start = here(&lx);
        Token t = { TOK_EOF, { NULL, 0 }, start, 0 };

        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            step(&lx);
            continue;
        } else if (is_digit(c)) {
            while (!at_end(&lx) && is_digit(current(&lx))) {
                step(&lx);
            }
            t.kind = TOK_INT_LITERAL;
        } else if (is_ident_start(c)) {
            while (!at_end(&lx) && is_ident_rest(current(&lx))) {
                step(&lx);
            }
            t.kind = TOK_IDENT;
        } else if (single_char_kind(c, &t.kind)) {
            step(&lx);
        } else if (isprint((unsigned char)c)) {
            diag_error(diag, STAGE_LEX, start, "unexpected character '%c'", c);
            return false;
        } else {
            diag_error(diag, STAGE_LEX, start, "unexpected byte 0x%02x", (unsigned)(unsigned char)c);
            return false;
        }

        t.text = (StringSlice){ source.data + start.offset, lx.offset - start.offset };
        if (t.kind == TOK_IDENT) {
            t.kind = keyword_or_ident(t.text);
        }
        if (t.kind == TOK_INT_LITERAL && !slice_parse_i64(t.text, &t.value)) {
            diag_error(diag, STAGE_LEX, start, "integer literal is too large");
            return false;
        }
        if (!da_push(tokens, &t)) {
            diag_error(diag, STAGE_LEX, start, "out of memory");
            return false;
        }
    }
    Token eof = { TOK_EOF, { source.data + lx.offset, 0 }, here(&lx), 0 };
    if (!da_push(tokens, &eof)) {
        diag_error(diag, STAGE_LEX, eof.pos, "out of memory");
        return false;
    }
    return true;
}
```

다 쳤으면 코드에서 네 군데를 다시 보세요.

**위치는 `step` 한 곳에서만 바뀝니다.** 렉서가 앞으로 나아가는 길은 `step` 하나뿐이고, 줄과 열도 거기서만 바뀝니다. 공백을 건너뛸 때도 `step`을 부르는 이유가 이것입니다. 공백을 세지 않으면 다음 토큰의 열이 틀어집니다. 줄은 `'\n'`을 지날 때만 바뀝니다. 그러면 Windows식 줄바꿈인 CRLF(`\r\n`)는 어떻게 될까요? `int\r\nx`를 따라가 보면, `\r`은 열을 하나 늘릴 뿐이고 바로 뒤의 `\n`이 줄을 바꿉니다. 그래서 `x`는 2줄 1열에 놓입니다. 명세 2절의 "CRLF는 줄바꿈 하나"라는 규칙이 따로 코드를 쓰지 않아도 저절로 지켜집니다. 탭도 다른 글자처럼 열을 1만 늘립니다(명세 2절).

**각 규칙은 가능한 한 길게 읽습니다.** `123;`에서 숫자 갈래는 `1`, `2`, `3`을 읽고 `;`에서 멈춥니다. `1`에서 멈추지 않고 숫자가 아닌 글자가 나올 때까지 읽습니다. 식별자도 마찬가지입니다. 이렇게 한 토큰을 될 수 있는 한 길게 잡는 원칙을 최장 일치(maximal munch)라고 합니다.

**키워드는 식별자로 다 읽은 뒤에 표에서 찾습니다.** `intx`를 생각해 보세요. `int`까지만 읽고 "키워드다!" 하고 끊으면 `int`와 `x` 두 토큰이 되어 버립니다. 이 렉서는 먼저 식별자 규칙으로 `intx` 전체를 읽고, 그 결과를 `keyword_or_ident`로 표와 비교합니다. `intx`는 표에 없으니 식별자 하나가 됩니다. 반대로 `int`처럼 키워드와 식별자 규칙에 똑같은 길이로 맞으면 키워드가 이깁니다. 이 "같은 길이면 키워드 우선"을 우선순위 규칙이라고 합니다.

**정수 값은 0단계의 `slice_parse_i64`로 바꿉니다.** 값이 범위를 넘으면 렉서가 거부합니다. 한 가지 주의할 점이 있습니다. C에서 `010`은 8진수라서 8이지만, Mini-C에서는 그냥 10진수 10입니다(명세 3절). 여기서는 clang이 정답을 알려 줄 수 없으므로 `leading_zeros` 테스트는 `.exit` 파일에 정답 10을 직접 적어 두었습니다.

**확인 3.2.** 따라 친 렉서에 다음을 넣으면 어떻게 될까요?

1. `return(7)` — 토큰이 EOF까지 몇 개 나오고, 각각 무슨 종류일까요?
2. `int\r\n  x` — `x`의 위치(줄:열)는 어디일까요?

<details>
<summary>답 보기</summary>

1. `'return'`, `'('`, `integer literal`(값 7), `')'`, `end of file`로 **다섯 개**입니다. `return` 뒤에 공백이 없어도 식별자 갈래는 `(`에서 멈춥니다. `(`는 식별자 글자가 아니기 때문입니다. 이 입력은 문법에 맞지 않지만, 그건 파서가 판단할 일입니다.
2. **2:3**입니다. `\r\n`이 줄을 하나 바꿔 2줄 1열이 되고, 공백 두 개가 열을 두 번 늘립니다.

</details>

**▶ 할 일 4.** 다음 두 입력의 토큰 열을 각 토큰의 `줄:열`과 함께 노트에 먼저 적습니다. 입력 파일은 열어 봐도 됩니다. `layout.mc`는 토큰마다 줄을 바꾸고 탭으로 들여 쓴 파일입니다. EOF 토큰의 위치도 예측하세요. 그다음 실행해서 비교합니다. 파서와 코드 생성기는 아직 스텁이지만 `--tokens`는 렉서만 쓰므로 동작합니다.

```sh
make build/minic
build/minic --tokens tests/golden/unit01/valid/no_spaces.mc
build/minic --tokens tests/golden/unit01/valid/layout.mc
```

더 알고 싶으면 「렉서 설계」([reference/lexer-design.md](../reference/lexer-design.md))를 보세요. 최장 일치와 우선순위가 왜 필요한지, 그리고 이 렉서가 아직 하지 않는 결정들을 다룹니다.

### 3.3 파서

렉서가 만든 토큰 열은 아직 "단어를 늘어놓은 것"일 뿐입니다. `int main ( ) { return 2 ; }`이 함수 하나라는 것, 그 함수의 본문이 `return` 문이라는 것, `2`가 반환할 값이라는 것은 파서가 알아냅니다. 그러려면 먼저 "올바른 순서"가 무엇인지 적어 두어야 합니다. 그것이 문법입니다.

**문법.** 이 단원이 받아들이는 문법은 [LANGUAGE.md](../LANGUAGE.md) 4절의 아주 작은 부분입니다.

```text
program    = function EOF ;
function   = "int" IDENT "(" ")" "{" statement "}" ;
statement  = "return" expression ";" ;
expression = INT_LITERAL ;
```

한 줄씩 읽으면 이렇습니다. 프로그램은 함수 하나 뒤에 입력의 끝이 오는 것입니다. 함수는 `int`, 이름, 괄호 한 쌍, 그리고 중괄호로 감싼 문장 하나입니다. 문장은 `return`, 식, 세미콜론입니다. 식은 정수 리터럴 하나입니다.

**문법을 코드로 옮기는 법.** 이 문법을 코드로 옮기는 방법이 놀랍도록 기계적입니다. 규칙 하나를 함수 하나로 만들고, 규칙의 오른쪽을 왼쪽부터 읽으면서 따옴표로 쓴 토큰(단말 기호)이 나오면 `expect`로 그 토큰을 소비하고, 다른 규칙의 이름(비단말 기호)이 나오면 그 규칙의 함수를 부릅니다. 이런 파서를 재귀 하강(recursive descent) 파서라고 합니다.

| 문법 규칙 | 함수 | 오른쪽의 각 기호가 되는 코드 |
|---|---|---|
| `program` | `parse` | `parse_function` 호출, `expect(TOK_EOF)` |
| `function` | `parse_function` | `expect` 다섯 번, `parse_statement` 호출, `expect` 한 번 |
| `statement` | `parse_statement` | `expect(TOK_KW_RETURN)`, `parse_expression` 호출, `expect(TOK_SEMICOLON)` |
| `expression` | `parse_expression` | `expect(TOK_INT_LITERAL)` |

이 단원의 문법에는 "이것 아니면 저것"(`|`)도, "여러 번 반복"(`{ }`)도 없습니다. 그래서 규칙과 함수가 가장 단순하게 일대일로 대응합니다. 선택과 반복은 2단원부터 들어옵니다.

**AST 노드의 모양.** AST 노드는 `src/ast.h`의 `Node`입니다. 노드에는 함수, return 문, 정수 리터럴처럼 여러 종류가 있고 종류마다 필요한 필드가 다릅니다. 그래서 `kind` 필드로 종류를 적어 두고, `as` 공용체(union) 안에는 그 종류에 해당하는 멤버 하나만 채웁니다. 이렇게 종류 꼬리표와 공용체를 함께 쓰는 방식을 꼬리표 붙은 공용체(tagged union)라고 합니다. 노드는 전부 아레나에서 할당하므로 노드마다 따로 해제하지 않습니다. 컴파일이 끝나면 아레나를 한 번에 해제합니다. 할 일 1의 3번 문제의 답이 이 설계입니다.

**▶ 할 일 5.** 다음 코드를 `src/parser.c`에 칩니다. 파일 전체입니다.

```c
#include "parser.h"
#include "lexer.h"

typedef struct {
    const DynArray *tokens;
    size_t index;          /* 다음에 읽을 토큰 */
    Arena *arena;
    Diag *diag;
} Parser;

/* 다음 토큰을 보기만 한다. 마지막 토큰이 TOK_EOF이고 advance가 그 너머로
   가지 않으므로 index는 항상 범위 안이다. tokens는 파싱 중에 바뀌지 않으므로
   da_at이 돌려준 포인터는 파싱이 끝날 때까지 유효하다. */
static const Token *peek(const Parser *p) {
    return da_at(p->tokens, p->index);
}

static const Token *advance(Parser *p) {
    const Token *t = peek(p);
    if (t->kind != TOK_EOF) {
        p->index += 1;
    }
    return t;
}

/* 다음 토큰이 kind면 소비해서 돌려준다. 아니면 그 토큰 위치에 진단을 내고 NULL. */
static const Token *expect(Parser *p, TokenKind kind) {
    const Token *t = peek(p);
    if (t->kind != kind) {
        diag_error(p->diag, STAGE_PARSE, t->pos, "expected %s, found %s",
                   token_kind_name(kind), token_kind_name(t->kind));
        return NULL;
    }
    return advance(p);
}

static Node *new_node(Parser *p, NodeKind kind, SourcePos pos) {
    Node *n = arena_alloc(p->arena, sizeof(Node), _Alignof(Node));
    if (n == NULL) {
        diag_error(p->diag, STAGE_PARSE, pos, "out of memory");
        return NULL;
    }
    n->kind = kind;
    n->pos = pos;
    return n;
}

/* expression = INT_LITERAL ; */
static Node *parse_expression(Parser *p) {
    const Token *lit = expect(p, TOK_INT_LITERAL);
    if (lit == NULL) {
        return NULL;
    }
    Node *n = new_node(p, NODE_INT_LITERAL, lit->pos);
    if (n == NULL) {
        return NULL;
    }
    n->as.int_literal.value = lit->value;
    return n;
}

/* statement = "return" expression ";" ; */
static Node *parse_statement(Parser *p) {
    const Token *kw = expect(p, TOK_KW_RETURN);
    if (kw == NULL) {
        return NULL;
    }
    Node *value = parse_expression(p);
    if (value == NULL || expect(p, TOK_SEMICOLON) == NULL) {
        return NULL;
    }
    Node *n = new_node(p, NODE_RETURN, kw->pos);
    if (n == NULL) {
        return NULL;
    }
    n->as.return_stmt.value = value;
    return n;
}

/* function = "int" IDENT "(" ")" "{" statement "}" ; */
static Node *parse_function(Parser *p) {
    const Token *kw = expect(p, TOK_KW_INT);
    if (kw == NULL) {
        return NULL;
    }
    const Token *name = expect(p, TOK_IDENT);
    if (name == NULL || expect(p, TOK_LPAREN) == NULL || expect(p, TOK_RPAREN) == NULL
        || expect(p, TOK_LBRACE) == NULL) {
        return NULL;
    }
    Node *body = parse_statement(p);
    if (body == NULL || expect(p, TOK_RBRACE) == NULL) {
        return NULL;
    }
    Node *n = new_node(p, NODE_FUNCTION, kw->pos);
    if (n == NULL) {
        return NULL;
    }
    n->as.function.name = name->text;
    n->as.function.body = body;
    return n;
}

/* program = function EOF ; */
Node *parse(const DynArray *tokens, Arena *arena, Diag *diag) {
    Parser p = { tokens, 0, arena, diag };
    Node *fn = parse_function(&p);
    if (fn == NULL || expect(&p, TOK_EOF) == NULL) {
        return NULL;
    }
    return fn;
}
```

다 쳤으면 세 가지를 다시 보세요.

**파서는 토큰 배열을 읽기만 합니다.** `parse_function`은 `peek`이 `da_at`으로 받은 포인터를 `kw`, `name`에 담아 함수 끝까지 들고 있습니다. 할 일 1의 2번 문제를 떠올려 보면, `da_at`이 준 포인터는 배열이 커지면서 다시 할당될 때 무효가 됩니다. 그런데 파싱하는 동안에는 아무도 토큰 배열에 새 토큰을 넣지 않습니다. 그래서 이 포인터들은 파싱이 끝날 때까지 안전합니다.

**오류는 기대와 다른 토큰의 위치에서 냅니다.** `return 2 }`를 보면 세미콜론이 와야 할 자리에 `}`가 왔습니다. 그러면 `}`의 위치를 보고합니다. 사람이 "여기가 이상하다"고 느끼는 곳과 같은 곳입니다.

**노드의 위치는 그 구문의 첫 토큰입니다.** `Return` 노드의 위치는 `return` 키워드의 위치입니다. 지금은 쓰이지 않지만, 이후 단원에서 "이 return 문의 타입이 틀렸다" 같은 오류를 낼 때 이 위치를 씁니다.

**확인 3.3.** `int main() { return; }`을 넣으면 어떤 진단이 나올까요? 위치(줄:열), 단계, 메시지까지 답해 보세요. 메시지의 토큰 이름은 `token_kind_name`이 정합니다.

<details>
<summary>답 보기</summary>

```text
<파일>:1:20: error[parse]: expected integer literal, found ';'
```

`parse_statement`가 `return`을 소비한 뒤 `parse_expression`을 부르고, `parse_expression`은 정수 리터럴을 기대합니다. 그런데 실제로 온 것은 `;`이므로 그 `;`의 위치인 1줄 20열에서 오류를 냅니다. 렉서는 아무 문제 없이 통과했다는 점도 보세요. `;`는 정상 토큰입니다.

</details>

**▶ 할 일 6.** 처음 두 입력은 진단 한 줄을 줄, 열, 단계, 메시지까지 노트에 예측해 적습니다. 진단 형식은 `파일:줄:열: error[단계]: 메시지`입니다. 세 번째는 AST 출력을 예측합니다. 그다음 실행해서 비교합니다.

```sh
make build/minic
build/minic tests/golden/unit01/invalid/missing_semicolon.mc
build/minic tests/golden/unit01/invalid/missing_rbrace.mc
build/minic --ast tests/golden/unit01/valid/return_2.mc
```

더 알고 싶으면 「연산자 문법」 5.2절([reference/operator-grammar.md](../reference/operator-grammar.md))을 보세요. 문법 규칙을 함수로 옮기는 일반적인 대응표가 있습니다.

### 3.4 코드 생성기

이제 AST가 있습니다. 남은 일은 CPU에게 "2를 돌려주고 끝내라"를 CPU의 말로 전하는 것입니다. AArch64 명령은 수백 개지만 이 단원에서 쓰는 것은 다섯 가지뿐입니다.

| 쓰는 것 | 뜻 |
|---|---|
| `x0` 레지스터 | 함수의 반환값을 두는 곳. 호출 규약(AAPCS64)이 정합니다 |
| `mov x0, #2` | `x0`에 상수 2를 넣습니다 |
| `ret` | 호출한 쪽으로 돌아갑니다 |
| `_main:` | 레이블. macOS에서는 C 함수 `main`이 기호 `_main`이 됩니다 |
| `.globl _main`, `.p2align 2` | 링커가 `_main`을 밖에서 찾을 수 있게 공개하고, 명령을 4바이트 경계에 맞춥니다 |

**값은 `x0`에 둡니다.** 이 코드 생성기는 "식을 계산한 값은 `x0`에 둔다"는 규칙 하나로 움직입니다. 그런데 호출 규약도 마침 반환값을 `x0`에 두라고 합니다. 그래서 `return` 문은 식의 코드를 내보낸 뒤 `ret`만 붙이면 끝납니다. `1 + 2`처럼 식이 복잡해지는 3단원에서 이 규칙을 넓힙니다.

**▶ 할 일 7.** 다음 코드를 `src/codegen.c`에 칩니다. 파일 전체입니다. 함수들이 AST 노드 종류와 하나씩 짝을 이룬다는 점을 보세요. 함수 노드는 `emit_function`이, return 노드는 `emit_statement`가, 정수 리터럴 노드는 `emit_expression`이 맡습니다.

```c
#include <inttypes.h>

#include "codegen.h"

/* 식 하나의 값을 x0에 둔다. 1단원의 식은 정수 리터럴 하나뿐이다. */
static void emit_expression(const Node *n, FILE *out) {
    fprintf(out, "\tmov\tx0, #%" PRId64 "\n", n->as.int_literal.value);
}

/* return 문: 값을 x0에 두고 호출자에게 돌아간다. */
static void emit_statement(const Node *n, FILE *out) {
    emit_expression(n->as.return_stmt.value, out);
    fputs("\tret\n", out);
}

/* macOS에서 C의 함수 이름 f는 어셈블리 기호 _f가 된다. */
static void emit_function(const Node *n, FILE *out) {
    int len = (int)n->as.function.name.length;
    const char *name = n->as.function.name.data;
    fprintf(out, "\t.globl\t_%.*s\n", len, name);
    fputs("\t.p2align\t2\n", out);
    fprintf(out, "_%.*s:\n", len, name);
    emit_statement(n->as.function.body, out);
}

bool codegen(const Node *program, FILE *out) {
    emit_function(program, out);
    return !ferror(out);
}
```

**▶ 할 일 8.** `return_2.mc`에 대해 나올 어셈블리 다섯 줄을 노트에 먼저 적고, 실행해서 비교합니다.

```sh
make build/minic
build/minic tests/golden/unit01/valid/return_2.mc
```

### 3.5 어셈블러와 링커

우리 컴파일러가 내놓는 것은 아직 텍스트일 뿐입니다. 그것을 실행 파일로 만드는 일은 `cc`에게 맡깁니다. `cc out.s -o prog` 한 줄이 사실은 두 가지 일을 합니다. 먼저 어셈블러가 어셈블리 텍스트를 기계어로 바꿔 목적 파일을 만듭니다. 그다음 링커가 목적 파일을 C 런타임의 시작 코드와 묶어 실행 파일을 만듭니다. 프로그램을 실행하면 가장 먼저 도는 것은 이 시작 코드입니다. 시작 코드가 `_main`을 부르고, `_main`이 돌려준 값으로 프로세스를 끝냅니다.

**▶ 할 일 9.** 다음을 실행해 종료 코드 2를 확인합니다.

```sh
build/minic tests/golden/unit01/valid/return_2.mc -o build/out.s
cc build/out.s -o build/prog
./build/prog; echo $?       # 2
```

**확인 3.5.** 코드 생성기가 `.globl _main` 줄을 빠뜨렸다고 해 봅시다. 어셈블러와 링커 중 어느 쪽이 실패할까요?

<details>
<summary>답 보기</summary>

**링커**입니다. 어셈블러는 `_main` 레이블을 정상적으로 기계어로 바꿉니다. 다만 `.globl`이 없으면 `_main`은 이 목적 파일 안에서만 보이는 기호가 됩니다. 링커가 시작 코드를 묶으면서 시작 코드가 부르는 `_main`을 찾는데, 밖에 공개된 `_main`이 없으니 "Undefined symbols ... _main" 같은 오류를 냅니다.

</details>

더 알고 싶으면 「소스에서 실행 파일까지」 6절을 보세요.

## 4. 테스트 돌리고 실패 조사하기

지금까지는 입력 몇 개를 손으로 넣어 봤습니다. 이제 테스트 18개를 한꺼번에 돌립니다.

**▶ 할 일 10.** 테스트 18개 중 몇 개가 통과할지, 어느 것이 실패할지 노트에 먼저 적습니다. 테스트 이름과 입력은 `tests/golden/unit01/`에서 볼 수 있습니다. 그다음 실행합니다.

```sh
make check
```

따라 친 코드가 정확하면 15개가 통과하고 3개가 실패합니다.

```text
FAIL tests/golden/unit01/valid/big_4294967298.mc: assembler or linker rejected the output
FAIL tests/golden/unit01/valid/big_70000.mc: assembler or linker rejected the output
FAIL tests/golden/unit01/invalid/digits_then_letters.mc: expected a diagnostic at 1:21 from stage 'lex'
golden: 15 passed, 3 failed
```

이와 다른 결과가 나오면 친 코드에 이 문서와 다른 곳이 있다는 뜻입니다. 실패 목록에서 위의 세 개가 아닌 테스트를 하나 골라 직접 실행해 보세요. 진단의 위치가 기대와 다르면 `build/minic --tokens`로 렉서가 매긴 위치부터 확인하는 것이 빠릅니다. 위치는 렉서가 정하고 파서는 그것을 그대로 쓰기 때문입니다.

남은 세 개는 두 종류입니다. 큰 수 두 개가 한 종류, `digits_then_letters`가 다른 한 종류입니다.

**▶ 할 일 11.** 실패한 두 종류를 직접 실행해 보고, 각각 "어느 단계가 무엇 때문에 실패했는가"를 노트에 한두 문장으로 적습니다. 같은 큰 수인데 `int64_max`는 왜 통과했는지도 추측해 적습니다.

```sh
build/minic tests/golden/unit01/valid/big_70000.mc -o build/out.s && cc build/out.s -o build/prog
build/minic tests/golden/unit01/invalid/digits_then_letters.mc
```

5절이 할 일 11의 답입니다. **노트에 다 적은 뒤에** 5절로 넘어가세요.

## 5. 실패의 원인

**▶ 할 일 12.** 다음 두 절을 읽고, 할 일 11에 적은 내용과 다른 점이 있으면 노트에 한 줄 덧붙입니다.

### 5.1 왜 2는 되고 70000은 안 될까요?

`mov x0, #2`는 어셈블되는데 `mov x0, #70000`은 어셈블러가 거부합니다. 그 이유는 명령의 크기에 있습니다. AArch64 명령은 모두 정확히 32비트입니다. 그 32비트 안에 "무슨 명령인지", "어느 레지스터인지"를 적고 나면 상수를 담을 자리는 일부만 남습니다. 그러니 64비트 값을 아무거나 한 명령에 넣을 수는 없고, 정해진 꼴의 값만 들어갑니다.

| 꼴 | 예 | 실제 명령 |
|---|---|---|
| 16비트 값을 0, 16, 32, 48비트 위치 중 하나에 둔 값 | `2`, `300`, `65535` | `movz` |
| 위 꼴의 비트를 뒤집은 값 | `-1` | `movn` |
| 비트 패턴이 반복되는 특정 값(bitmask immediate) | `0x7fffffffffffffff` | `orr` |

우리가 쓴 `mov`는 진짜 명령이 아니라, 어셈블러가 값을 보고 이 셋 중 맞는 것으로 바꿔 주는 별칭입니다. 70000은 16진수로 `0x11170`입니다. 16비트(최대 `0xffff`)를 넘고, 비트를 뒤집은 꼴도 아니고, 반복 패턴도 아닙니다. 그래서 어떤 명령으로도 바꿀 수 없어 거부됩니다. INT64_MAX는 훨씬 큰 수인데도 세 번째 꼴(0 하나 뒤에 1이 63개)에 해당해서 우연히 통과했습니다.

그러면 아무 64비트 값이나 넣으려면 어떻게 할까요? 값을 16비트 조각 넷으로 나누고, 명령 두 종류를 함께 써서 한 조각씩 넣습니다.

| 명령 | 하는 일 |
|---|---|
| `movz x0, #a, lsl #s` | `x0`을 0으로 만들고, 16비트 값 `a`를 `s`비트 위치(0, 16, 32, 48 중 하나)에 넣습니다 |
| `movk x0, #a, lsl #s` | `x0`의 나머지 비트는 그대로 두고, `s`비트 위치의 16비트만 `a`로 바꿉니다 |

`movz`는 레지스터를 지우고 처음 조각을 넣고, `movk`는 지우지 않고(k는 keep) 조각을 덧붙입니다. 예를 들어 `0x0003_0000_0000_0005`는 조각이 위에서부터 `0003`, `0000`, `0000`, `0005`입니다. 이것은 두 줄이 됩니다.

```text
movz x0, #5
movk x0, #3, lsl #48
```

가운데 두 조각은 0입니다. `movz`가 이미 레지스터 전체를 0으로 만들었으므로 0인 조각은 건너뛰어도 됩니다.

**확인 5.1.** `65536`(= `0x1_0000`)과 `0x2_0001`을 `x0`에 넣는 명령을 써 보세요.

<details>
<summary>답 보기</summary>

`65536`은 조각이 `0001`(16비트 위치)과 `0000`(0비트 위치)입니다. 0인 조각은 건너뛰므로 한 줄이면 됩니다.

```text
movz x0, #1, lsl #16
```

`0x2_0001`은 조각이 `0002`(16비트 위치)와 `0001`(0비트 위치)입니다.

```text
movz x0, #1
movk x0, #2, lsl #16
```

순서를 바꿔 `movz x0, #2, lsl #16` 다음에 `movk x0, #1`로 써도 결과는 같습니다. 중요한 것은 첫 줄이 `movz`여야 한다는 점입니다. 첫 줄부터 `movk`를 쓰면 `x0`에 남아 있던 이전 값의 비트가 섞입니다.

</details>

### 5.2 `123abc`는 누가 거부해야 할까요?

따라 친 렉서에 `return 123abc;`를 넣으면 무슨 일이 일어나는지 따라가 봅시다. 숫자 갈래는 최장 일치대로 `1`, `2`, `3`을 읽고 `a`에서 멈춥니다. 숫자가 아니니까요. 그래서 정수 리터럴 `123`이 나옵니다. 이어서 `a`에서 식별자 갈래가 시작되어 `abc`가 나옵니다. 렉서 입장에서는 아무 문제가 없습니다.

문제를 처음 알아채는 것은 파서입니다. `return` 다음 정수 리터럴을 받았고, 이제 `;`를 기대하는데 식별자가 왔습니다. 그래서 `abc`의 위치에서 "`;`가 와야 한다"고 말합니다. 틀린 말은 아니지만, 프로그래머가 쓴 것은 "숫자 뒤에 이름"이 아니라 "잘못된 숫자 하나"일 가능성이 훨씬 높습니다.

그래서 명세 3절은 `123abc`를 **하나의 잘못된 숫자 lexeme**으로 진단하라고 정합니다. 여기서 볼 점은, 이 결정이 최장 일치나 우선순위에서 나오지 않는다는 것입니다. 그 두 원칙은 "어디서 자를까"만 정할 뿐 "잘린 결과가 오류인가"는 정하지 않습니다. 이것은 언어를 설계하는 사람이 따로 내린 결정입니다. 그리고 이 결정을 지킬 수 있는 단계는 렉서뿐입니다. 파서에 도착했을 때는 이미 `123`과 `abc`라는 토큰 두 개로 나뉘어 있어서, 둘이 붙어 있었는지 떨어져 있었는지 알 수 없기 때문입니다.

**확인 5.2.** Mini-C에는 16진수 리터럴이 없습니다. 누군가 C 습관대로 `return 0x1F;`라고 쓰면, 지금의 렉서와 V2를 마친 렉서에서 각각 어떤 진단이 나올까요?

<details>
<summary>답 보기</summary>

- **지금의 렉서**: `0`이 정수 리터럴, `x1F`가 식별자가 됩니다. 파서가 `x1F`의 위치에서 `';'`를 기대했다고 보고합니다.
- **V2를 마친 렉서**: 숫자 `0` 바로 뒤에 글자 `x`가 붙었으므로 `0x1F` 전체가 잘못된 정수 리터럴입니다. 렉서가 `0`의 위치에서 `error[lex]`로 보고합니다.

두 번째 진단이 프로그래머가 실제로 저지른 실수(16진수 표기를 썼다)에 더 가깝습니다.

</details>

## 6. 변형 과제

이제부터는 따라 칠 코드가 없습니다. 각 과제에는 지켜야 할 계약, 통과시킬 테스트, 고칠 곳만 적혀 있습니다. 20--30분 안에 방향이 잡히지 않으면 힌트를 요청하세요.

**▶ 할 일 13. V1. 정수 리터럴 전체 범위.**
- 계약: 0부터 INT64_MAX까지 모든 정수 리터럴에 대해, 그 값을 `x0`에 넣는 어셈블리를 냅니다.
- 테스트: `big_70000`, `big_4294967298`. 이미 통과하던 `int64_max`도 계속 통과해야 합니다.
- 고칠 곳: `src/codegen.c`의 `emit_expression`.
- 쓸 재료: 5.1절의 `movz`/`movk`.

**▶ 할 일 14. V2. 숫자 바로 뒤에 글자가 오는 경우.**
- 계약: 숫자 열 바로 뒤에 `[A-Za-z_]`가 붙으면 그 전체가 잘못된 정수 리터럴 하나입니다. 렉서가 첫 숫자의 위치에서 `error[lex]`로 보고합니다.
- 테스트: `digits_then_letters`.
- 고칠 곳: `src/lexer.c`의 숫자 갈래.

**▶ 할 일 15.** 다음 두 명령이 모두 통과할 때까지 고칩니다. `make sanitize`는 같은 테스트를 AddressSanitizer와 UndefinedBehaviorSanitizer를 켜고 돌립니다. 테스트 결과는 맞는데 메모리를 잘못 건드리는 코드를 여기서 잡습니다.

```sh
make check
make sanitize
```

## 7. 형식화

지금까지는 만들면서 배웠습니다. 이 절에서는 방금 만든 것을 이론의 말로 다시 써 봅니다. 손으로 만든 경험이 있으니 정의가 훨씬 덜 낯설게 느껴질 것입니다.

**▶ 할 일 16.** 다음 네 문제를 노트에 풉니다.

1. **구문 트리와 AST.** 3.3절의 문법으로 목표 입력의 구문 트리를 그리세요. 구문 트리는 문법 규칙을 한 번 적용할 때마다 노드를 하나 만들고, 모든 토큰을 잎으로 갖는 트리입니다. 그다음 `--ast` 출력과 비교해서, AST가 버린 토큰을 모두 적고 각각 왜 버려도 되는지 한 줄씩 쓰세요.
2. **토큰의 정규식.** 이 단원의 토큰 종류 중 `TOK_EOF`를 뺀 아홉 가지 각각에 정규식을 쓰세요. 표기는 문자 그대로(`int`), 문자 집합(`[0-9]`), 하나 이상 반복(`+`), 0개 이상 반복(`*`)만 쓰면 됩니다. 예를 들어 이 단원에 없는 16진수 리터럴은 `0x[0-9a-f]+`입니다. 그 정규식들만으로 `int`, `intx`, `123abc`를 나누면 어떻게 되는지 쓰고, 셋 중 어느 것이 최장 일치로, 어느 것이 우선순위로, 어느 것이 명세의 별도 규칙으로 결정되는지 표시하세요.
3. **손으로 하는 코드 생성.** 다음 값을 `x0`에 넣는 `movz`/`movk` 나열을 손으로 쓰세요. `100000`, `2^32 + 5`, `2^48`.
4. **생략된 반환 식.** 10단원에서는 `void f() { return; }`처럼 반환할 식이 없는 return 문이 나옵니다. 지금의 `Node`로 이것을 나타내는 방법 두 가지를 제안하세요. 각 방법에서 지금 짠 `parser.c`, `codegen.c`, `dump.c` 중 어디를 어떻게 고쳐야 하는지 쓰세요.

더 알고 싶으면 구문 트리와 AST의 차이는 「소스에서 실행 파일까지」 3.1절을 보세요. 정규식의 정식 정의는 「정규 언어」([reference/regular-languages.md](../reference/regular-languages.md))에 있고, 4단원에서 본격적으로 다룹니다.

## 8. 돌아보기

**▶ 할 일 17.** 다음 질문에 노트에 2--3문장으로 답합니다.

- V2에서 `123abc`를 렉서에서 거부하도록 고쳤습니다. 같은 검사를 파서에 두었다면 진단이 어떻게 달라졌을까요? 이것을 일반화하면 "어떤 오류를 어느 단계가 보고해야 하는가"에 대해 무엇을 말할 수 있을까요?

## 9. 리뷰 요청

**▶ 할 일 18.** 다음 세 가지를 보내 리뷰를 요청합니다.

- `make check && make sanitize`의 마지막 출력
- `note/unit01.md`
- 따라 친 코드에서 이해가 안 된 줄이 있으면 그 줄

리뷰는 정확성 버그와 메모리 안전성만 지적하고, 지적마다 그 버그를 재현하는 반례를 붙입니다.

## 다음 단원 시작 때 답할 질문

지금은 답하지 않습니다. 2단원의 할 일 1에서 이 문서를 보지 않고 답합니다.

1. 렉서, 파서, 코드 생성기는 각각 무엇을 받아 무엇을 내놓나요? 목표 입력으로 답하세요.
2. `mov x0, #70000`은 왜 어셈블되지 않나요? 어떻게 고쳤나요?
3. `123abc`를 파서에 맡기면 어떤 진단이 나오나요? 왜 렉서가 거부하는 편이 나을까요?
