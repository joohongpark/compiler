# 1단원: `return 2;`를 실행 파일로

이 단원이 끝나면 `build/minic`이 `int main() { return 2; }`를 AArch64 어셈블리로 바꾸고, 그것을 어셈블해 만든 실행 파일이 종료 코드 2로 끝난다. 소스에서 실행 파일까지 컴파일러의 전체 경로가 처음으로 한 번 이어진다.

렉서, 파서, 코드 생성기, 어셈블러를 모두 처음 쓰는 단원이다. 그래서 대부분은 이 문서의 코드를 **따라 치고**, 마지막에 변형 과제 두 개를 혼자 한다. 다음 단원부터는 따라 치는 부분이 줄어든다.

## 할 일 목록

이 목록이 이 단원에서 할 일 전부다. 위에서부터 하나씩 하고, 본문의 `▶ 할 일 N` 표시에서 같은 번호를 찾는다. 표시가 없는 본문은 읽기만 하면 된다. "노트" 열이 있는 항목은 [`note/unit01.md`](../note/unit01.md)의 같은 번호 칸에 답을 쓴다.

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

막히면 20--30분 뒤에 도움을 요청한다. 처음 읽을 때는 목록만 보고 바로 1절로 가면 된다.

## 0. 이 단원의 파일

| 파일 | 누가 | 내용 |
|---|---|---|
| `src/main.c` | 제공 | 드라이버. 파일을 읽고 렉서, 파서, 코드 생성기를 차례로 부른다 |
| `src/diag.h`, `src/diag.c` | 제공 | 위치와 단계가 붙은 오류 출력 |
| `src/dump.h`, `src/dump.c` | 제공 | `--tokens`, `--ast` 출력. 노드 종류가 늘면 학습자가 갈래를 추가한다 |
| `src/lexer.h`, `src/ast.h`, `src/parser.h`, `src/codegen.h` | 제공 | 각 단계의 데이터 모양과 계약 |
| `src/lexer.c`, `src/parser.c`, `src/codegen.c` | **학습자** | 지금은 빈 스텁. 할 일 3, 5, 7에서 채운다 |
| `tests/golden.sh`, `tests/golden/unit01/` | 제공 | clang과 결과를 비교하는 골든 테스트 18개. 지금은 전부 실패한다 |
| `note/unit01.md` | 틀 제공, 학습자가 채움 | 예측, 조사, 형식화, 돌아보기의 답 |

테스트 파일 형식과 하네스 동작은 [docs/build.md](../docs/build.md)의 "골든 테스트" 절에 있다. 지금 읽지 않아도 된다.

## 1. 지난 내용 떠올리기

**▶ 할 일 1.** 다음 세 문제에 보지 않고 답한다. 셋 다 이 단원 코드에서 바로 쓰인다. 답을 다 쓴 뒤에 [archive/01-c-foundations.md](../archive/01-c-foundations.md)나 `src/*.h`의 계약 주석과 비교한다.

1. `StringSlice`는 NUL 종료 문자열과 무엇이 다른가? 소스 `"return 2;"` 안의 `return`을 예로 든다.
2. `da_at`이 돌려준 포인터는 언제 무효가 되는가?
3. AST 노드를 아레나에 두면 노드는 언제, 어떻게 해제되는가?

## 2. 목표 입력과 정답

```c
int main() { return 2; }
```

Mini-C 프로그램은 대부분 그대로 C 프로그램이므로 clang이 정답을 알려 준다.

**▶ 할 일 2.** 다음을 실행한다.

```sh
cc -x c tests/golden/unit01/valid/return_2.mc -o build/ref
./build/ref; echo $?        # 2
```

프로세스의 종료 코드는 `main`이 돌려준 값의 하위 8비트다. 셸의 `$?`가 그것을 보여 주며, 0부터 255까지만 나온다. 그래서 `return 300;`의 종료 코드는 300을 256으로 나눈 나머지인 44다(`exit_code_wraps` 테스트). 우리 컴파일러가 만든 실행 파일도 같은 값을 내야 한다.

## 3. 렉서, 파서, 코드 생성기 따라 치기

따라 칠 때 지킬 것은 두 가지다.

- 코드를 복사해 붙이지 말고 직접 친다. 치면서 각 줄이 계약의 어느 문장을 지키는지 생각한다.
- 예측 할 일(4, 6, 8)에서는 반드시 노트에 먼저 적고 나서 실행한다. 예측이 틀렸으면 왜 틀렸는지 한 줄 덧붙인다. 틀린 예측이 이 단원에서 가장 쓸모 있는 기록이다.

### 3.1 전체 지도

목표 입력이 각 단계를 지나며 어떤 모양이 되는지가 이 단원의 전부다.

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

| 단계 | 받는 것 | 내놓는 것 | 이 단계가 거부하는 입력의 예 |
|---|---|---|---|
| 렉서 | 바이트 열 | 토큰 열 | `@`처럼 어떤 토큰도 될 수 없는 글자 |
| 파서 | 토큰 열 | AST | `return 2 }`처럼 토큰은 맞지만 순서가 틀린 입력 |
| 코드 생성기 | AST | 어셈블리 텍스트 | 이 단원에서는 없다 |

더 알고 싶으면: 「소스에서 실행 파일까지」 2--3절과 6절([reference/source-to-executable.md](../reference/source-to-executable.md)).

### 3.2 렉서

**데이터 모양.** 토큰 하나는 `src/lexer.h`의 `Token`이다.

| 필드 | 뜻 |
|---|---|
| `kind` | 토큰 종류. `TOK_KW_INT`, `TOK_IDENT` 같은 이름은 이 프로젝트가 붙인 것이다 |
| `text` | 소스 버퍼 안의 이 토큰 글자들. 복사하지 않고 **빌린다** |
| `pos` | 첫 글자의 줄과 열 |
| `value` | 정수 리터럴의 값. 다른 종류에서는 쓰지 않는다 |

`text`가 슬라이스인 이유가 할 일 1의 1번 문제다. 토큰 `return`의 여섯 바이트 뒤에는 NUL이 아니라 공백이 있다. 슬라이스는 소스 안의 그 구간을 복사 없이 가리킨다. 대신 토큰은 소스 버퍼보다 오래 살 수 없다. `main.c`는 버퍼를 프로그램 끝까지 유지한다.

**계약.** `lex`는 소스 전체를 토큰으로 나눠 동적 배열에 넣고, 마지막에 `TOK_EOF`를 하나 넣는다. EOF 토큰 덕분에 파서는 "입력이 끝났는가"를 따로 검사하지 않고 토큰 종류만 비교하면 된다.

**▶ 할 일 3.** 다음 코드를 `src/lexer.c`에 친다. 파일 전체다.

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

읽을 때 볼 것 네 가지.

1. **위치 추적은 `step` 한 곳에서만 한다.** 줄은 `'\n'`에서만 바뀐다. CRLF 파일에서 `'\r'`은 열을 하나 늘릴 뿐이고 바로 뒤 `'\n'`이 줄을 바꾸므로, 명세 2절의 "CRLF는 줄바꿈 하나"가 저절로 지켜진다. 탭도 열을 1만 늘린다(명세 2절).
2. **각 규칙은 가능한 한 길게 읽는다.** 숫자는 숫자가 아닌 글자가 나올 때까지, 식별자는 식별자 글자가 아닌 것이 나올 때까지 읽는다. 이것이 최장 일치(maximal munch)다.
3. **키워드는 식별자로 다 읽은 뒤 표에서 찾는다.** 그래서 `intx`는 `int`와 `x`로 잘리지 않고 식별자 하나가 된다. 길이가 같으면 키워드가 이긴다는 우선순위 규칙을 이렇게 구현한다.
4. **정수 값 변환은 0단계의 `slice_parse_i64`를 그대로 쓴다.** 범위를 넘으면 렉서가 거부한다. `010`은 C에서는 8진수 8이지만 Mini-C에서는 10진수 10이다(명세 3절). 그래서 `leading_zeros` 테스트는 clang 대신 `.exit` 파일에 정답 10을 적어 두었다.

**▶ 할 일 4.** 다음 두 입력의 토큰 열을 각 토큰의 `줄:열`과 함께 노트에 먼저 적는다. 입력 파일은 열어 봐도 된다. `layout.mc`는 토큰마다 줄을 바꾸고 탭으로 들여 쓴 파일이다. EOF 토큰의 위치도 예측한다. 그다음 실행해서 비교한다. 파서와 코드 생성기는 아직 스텁이지만 `--tokens`는 렉서만 쓰므로 동작한다.

```sh
make build/minic
build/minic --tokens tests/golden/unit01/valid/no_spaces.mc
build/minic --tokens tests/golden/unit01/valid/layout.mc
```

더 알고 싶으면: 최장 일치와 우선순위의 정식 설명은 「렉서 설계」 2절([reference/lexer-design.md](../reference/lexer-design.md)). 4단원에서 다시 쓰는 문서다.

### 3.3 파서

**문법.** 이 단원이 받아들이는 문법은 [LANGUAGE.md](../LANGUAGE.md) 4절의 아주 작은 부분집합이다.

```text
program    = function EOF ;
function   = "int" IDENT "(" ")" "{" statement "}" ;
statement  = "return" expression ";" ;
expression = INT_LITERAL ;
```

**문법에서 코드로.** 재귀 하강 파서는 문법 규칙 하나를 함수 하나로 옮긴다. 규칙의 오른쪽을 왼쪽부터 읽으며, 단말 기호는 `expect`로 소비하고 비단말 기호는 그 규칙의 함수를 부른다.

| 문법 규칙 | 함수 | 오른쪽의 각 기호가 되는 코드 |
|---|---|---|
| `program` | `parse` | `parse_function` 호출, `expect(TOK_EOF)` |
| `function` | `parse_function` | `expect` 다섯 번, `parse_statement` 호출, `expect` 한 번 |
| `statement` | `parse_statement` | `expect(TOK_KW_RETURN)`, `parse_expression` 호출, `expect(TOK_SEMICOLON)` |
| `expression` | `parse_expression` | `expect(TOK_INT_LITERAL)` |

이 단원의 문법에는 선택(`|`)도 반복(`{ }`)도 없어서 대응이 가장 단순한 꼴로 나온다. 2단원부터 선택과 반복이 들어온다.

**데이터 모양.** AST 노드는 `src/ast.h`의 `Node`다. `kind`가 노드 종류를 정하고, `as` 공용체(union) 안에서 그 종류의 멤버 하나만 유효하다. 이 방식을 꼬리표 붙은 공용체(tagged union)라고 한다. 노드는 전부 아레나에 할당하므로 노드마다 해제하지 않는다. 할 일 1의 3번 문제의 답이 이 설계다.

**▶ 할 일 5.** 다음 코드를 `src/parser.c`에 친다. 파일 전체다.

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

읽을 때 볼 것 세 가지.

1. **파서는 토큰 배열을 읽기만 한다.** `peek`이 `da_at`으로 받은 포인터를 `kw`, `name`처럼 함수 끝까지 들고 있다. 이것이 안전한 이유는 파싱 중에 배열이 성장하지 않기 때문이다. 할 일 1의 2번 문제의 규칙이 여기서 쓰인다.
2. **오류는 기대와 다른 토큰의 위치에서 낸다.** `return 2 }`에서는 `}`가 세미콜론 자리에 왔으므로 `}`의 위치를 보고한다.
3. **노드의 위치는 그 구문의 첫 토큰이다.** `Return` 노드의 위치는 `return` 키워드다. 이후 단원의 의미 오류가 이 위치를 쓴다.

**▶ 할 일 6.** 처음 두 입력은 진단 한 줄을 줄, 열, 단계, 메시지까지 노트에 예측해 적는다. 진단 형식은 `파일:줄:열: error[단계]: 메시지`다. 세 번째는 AST 출력을 예측한다. 그다음 실행해서 비교한다.

```sh
make build/minic
build/minic tests/golden/unit01/invalid/missing_semicolon.mc
build/minic tests/golden/unit01/invalid/missing_rbrace.mc
build/minic --ast tests/golden/unit01/valid/return_2.mc
```

더 알고 싶으면: 문법 규칙을 함수로 옮기는 일반적인 대응표는 「연산자 문법」 5.2절([reference/operator-grammar.md](../reference/operator-grammar.md)).

### 3.4 코드 생성기

**AArch64에서 이 단원에 필요한 것.** 이 단원은 다음 다섯 가지만 쓴다.

| 쓰는 것 | 뜻 |
|---|---|
| `x0` 레지스터 | 함수의 반환값을 두는 곳. 호출 규약(AAPCS64)이 정한다 |
| `mov x0, #2` | `x0`에 상수 2를 넣는다 |
| `ret` | 호출한 쪽으로 돌아간다 |
| `_main:` | 레이블. macOS에서는 C 함수 `main`이 기호 `_main`이 된다 |
| `.globl _main`, `.p2align 2` | 링커가 `_main`을 밖에서 찾을 수 있게 공개하고, 명령을 4바이트 경계에 맞춘다 |

**규칙 하나.** 이 코드 생성기는 "식을 계산한 값은 `x0`에 둔다"는 규칙을 쓴다. `return` 문은 식의 코드를 내보낸 뒤 `ret`만 붙이면 된다. 식이 복잡해지는 3단원에서 이 규칙을 확장한다.

**▶ 할 일 7.** 다음 코드를 `src/codegen.c`에 친다. 파일 전체다. 함수 구조가 AST의 노드 종류와 같은 모양이라는 점을 본다.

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

**▶ 할 일 8.** `return_2.mc`에 대해 나올 어셈블리 다섯 줄을 노트에 먼저 적고, 실행해서 비교한다.

```sh
make build/minic
build/minic tests/golden/unit01/valid/return_2.mc
```

### 3.5 어셈블러와 링커

`cc out.s -o prog` 한 줄이 두 가지 일을 한다. 어셈블러가 텍스트를 기계어 목적 파일로 바꾸고, 링커가 그것을 C 런타임 시작 코드와 묶어 실행 파일을 만든다. 시작 코드가 `_main`을 부르고 그 반환값으로 프로세스를 끝낸다.

**▶ 할 일 9.** 다음을 실행해 종료 코드 2를 확인한다.

```sh
build/minic tests/golden/unit01/valid/return_2.mc -o build/out.s
cc build/out.s -o build/prog
./build/prog; echo $?       # 2
```

더 알고 싶으면: 「소스에서 실행 파일까지」 6절.

## 4. 테스트 돌리고 실패 조사하기

**▶ 할 일 10.** 테스트 18개 중 몇 개가 통과할지, 어느 것이 실패할지 노트에 먼저 적는다. 테스트 이름과 입력은 `tests/golden/unit01/`에서 볼 수 있다. 그다음 실행한다.

```sh
make check
```

따라 친 코드가 정확하면 15개가 통과하고 3개가 실패한다. 다른 결과가 나오면 친 코드를 이 문서와 대조한다.

```text
FAIL tests/golden/unit01/valid/big_4294967298.mc: assembler or linker rejected the output
FAIL tests/golden/unit01/valid/big_70000.mc: assembler or linker rejected the output
FAIL tests/golden/unit01/invalid/digits_then_letters.mc: expected a diagnostic at 1:21 from stage 'lex'
golden: 15 passed, 3 failed
```

**▶ 할 일 11.** 실패한 두 종류를 직접 실행해 보고, 각각 "어느 단계가 무엇 때문에 실패했는가"를 노트에 한두 문장으로 적는다. 같은 큰 수인데 `int64_max`는 왜 통과했는지도 추측해 적는다.

```sh
build/minic tests/golden/unit01/valid/big_70000.mc -o build/out.s && cc build/out.s -o build/prog
build/minic tests/golden/unit01/invalid/digits_then_letters.mc
```

할 일 11을 노트에 적은 뒤에 5절을 읽는다. 5절이 할 일 11의 답이다.

## 5. 실패의 원인

**▶ 할 일 12.** 다음 두 절을 읽고, 할 일 11에 적은 내용과 다른 점이 있으면 노트에 한 줄 덧붙인다.

### 5.1 명령 하나에 넣을 수 있는 상수에는 한계가 있다

AArch64 명령은 모두 32비트 고정 길이다. 상수를 담을 칸은 그 안의 일부뿐이라서, `mov`가 한 번에 넣을 수 있는 상수는 정해진 꼴로 제한된다.

| 꼴 | 예 | 실제 명령 |
|---|---|---|
| 16비트 값, 0·16·32·48비트 위치 중 하나에 | `2`, `300`, `65535` | `movz` |
| 위 값의 비트를 뒤집은 값 | `-1` | `movn` |
| 비트 패턴이 반복되는 특정 값(bitmask immediate) | `0x7fffffffffffffff` | `orr` |

`mov`는 이 셋 중 맞는 것으로 바꿔 주는 별칭이다. INT64_MAX는 세 번째 꼴이라서 우연히 통과했고, 70000(`0x11170`)은 어느 꼴도 아니다.

어떤 64비트 값이든 넣는 일반적인 방법은 두 명령을 함께 쓰는 것이다.

| 명령 | 하는 일 |
|---|---|
| `movz x0, #a, lsl #s` | `x0`을 0으로 만들고, 16비트 값 `a`를 `s`비트 위치(0, 16, 32, 48 중 하나)에 넣는다 |
| `movk x0, #a, lsl #s` | `x0`의 나머지 비트는 그대로 두고, `s`비트 위치의 16비트만 `a`로 바꾼다 |

예를 들어 `0x0003_0000_0000_0005`는 다음 두 줄이 된다.

```text
movz x0, #5
movk x0, #3, lsl #48
```

0인 16비트 조각은 `movz`가 이미 0으로 만들었으므로 건너뛴다.

### 5.2 `123abc`는 누가 거부해야 하는가

따라 친 렉서는 최장 일치대로 숫자를 `123`까지 읽고 멈춘다. 다음 토큰은 식별자 `abc`가 된다. 파서는 정수 리터럴 뒤에 식별자가 온 것을 보고 "`;`가 와야 한다"고 말한다. 오류 위치도 `abc`다.

명세 3절은 이 입력을 "하나의 잘못된 숫자 lexeme"으로 진단하라고 정한다. 최장 일치와 우선순위만으로는 이 결정이 나오지 않는다. 두 원칙은 "어디서 자르는가"를 정할 뿐 "잘린 결과가 오류인가"를 정하지 않기 때문이다. 이 결정은 언어 설계자가 따로 내린 것이고, 그것을 지킬 수 있는 단계는 글자를 보는 렉서뿐이다. 파서에는 이미 토큰 두 개만 보인다.

## 6. 변형 과제

두 과제는 따라 칠 코드 없이 혼자 한다. 20--30분 안에 방향이 잡히지 않으면 힌트를 요청한다.

**▶ 할 일 13. V1. 정수 리터럴 전체 범위.**
- 계약: 0부터 INT64_MAX까지 모든 정수 리터럴에 대해, 그 값을 `x0`에 넣는 어셈블리를 낸다.
- 테스트: `big_70000`, `big_4294967298`. 이미 통과하던 `int64_max`도 계속 통과해야 한다.
- 고칠 곳: `src/codegen.c`의 `emit_expression`.
- 쓸 재료: 5.1절의 `movz`/`movk`.

**▶ 할 일 14. V2. 숫자 바로 뒤에 글자가 오는 경우.**
- 계약: 숫자 열 바로 뒤에 `[A-Za-z_]`가 붙으면 그 전체가 잘못된 정수 리터럴 하나다. 렉서가 첫 숫자의 위치에서 `error[lex]`로 보고한다.
- 테스트: `digits_then_letters`.
- 고칠 곳: `src/lexer.c`의 숫자 갈래.

**▶ 할 일 15.** 다음 두 명령이 모두 통과할 때까지 고친다.

```sh
make check
make sanitize
```

## 7. 형식화

**▶ 할 일 16.** 다음 네 문제를 노트에 푼다. 방금 만든 것을 이론의 언어로 다시 쓰는 단계다.

1. **구문 트리와 AST.** 3.3절의 문법으로 목표 입력의 구문 트리를 그린다. 구문 트리는 문법 규칙 하나를 적용할 때마다 노드 하나를 만들고, 토큰을 전부 잎으로 갖는 트리다. 그다음 `--ast` 출력과 비교해, AST가 버린 토큰을 모두 적고 각각 왜 버려도 되는지 한 줄씩 쓴다.
2. **토큰의 정규식.** 이 단원의 토큰 종류 중 `TOK_EOF`를 뺀 아홉 가지 각각에 정규식을 쓴다. 표기는 문자 그대로(`int`), 문자 집합(`[0-9]`), 하나 이상 반복(`+`), 0개 이상 반복(`*`)만 쓰면 된다. 예를 들어 이 단원에 없는 16진수 리터럴은 `0x[0-9a-f]+`다. 그 정규식들만으로 `int`, `intx`, `123abc`를 나누면 어떻게 되는지 쓰고, 셋 중 어느 것이 최장 일치로, 어느 것이 우선순위로, 어느 것이 명세의 별도 규칙으로 결정되는지 표시한다.
3. **손으로 하는 코드 생성.** 다음 값을 `x0`에 넣는 `movz`/`movk` 나열을 손으로 쓴다. `100000`, `2^32 + 5`, `2^48`.
4. **생략된 반환 식.** 10단원의 `void f() { return; }`에는 반환할 식이 없다. 지금의 `Node`로 이것을 나타내는 방법 두 가지를 제안한다. 각 방법에서 지금 짠 `parser.c`, `codegen.c`, `dump.c` 중 어디를 어떻게 고쳐야 하는지 쓴다.

더 알고 싶으면: 구문 트리와 AST의 차이는 「소스에서 실행 파일까지」 3.1절. 정규식의 정식 정의는 「정규 언어」([reference/regular-languages.md](../reference/regular-languages.md))이며, 4단원에서 본격적으로 다룬다.

## 8. 돌아보기

**▶ 할 일 17.** 다음 질문에 노트에 2--3문장으로 답한다.

- V2에서 `123abc`를 렉서에서 거부하도록 고쳤다. 같은 검사를 파서에 두었다면 진단이 어떻게 달라지는가? 이 결정을 일반화하면 "어떤 오류를 어느 단계가 보고해야 하는가"에 대해 무엇을 말할 수 있는가?

## 9. 리뷰 요청

**▶ 할 일 18.** 다음 세 가지를 보내 리뷰를 요청한다.

- `make check && make sanitize`의 마지막 출력
- `note/unit01.md`
- 따라 친 코드에서 이해가 안 된 줄이 있으면 그 줄

리뷰는 정확성 버그와 메모리 안전성만 지적하고, 지적마다 재현하는 반례를 붙인다.

## 다음 단원 시작 때 답할 질문

지금은 답하지 않는다. 2단원의 할 일 1에서 이 문서를 보지 않고 답한다.

1. 렉서, 파서, 코드 생성기가 각각 무엇을 받아 무엇을 내놓는가? 목표 입력으로 답한다.
2. `mov x0, #70000`은 왜 어셈블되지 않는가? 어떻게 고쳤는가?
3. `123abc`를 파서에 맡기면 어떤 진단이 나오는가? 왜 렉서가 거부하는 편이 나은가?
