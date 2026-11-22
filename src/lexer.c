/* 1단원 스텁. units/01-return-2.md의 풀이 예제를 따라 채운다. */
#include <ctype.h>

#include "lexer.h"

static const struct {
    const char *word; TokenKind kind;
} token_keyword_to_kind[] = {
    {"int", TOK_KW_INT},
    {"bool", TOK_KW_BOOLEAN},
    {"if", TOK_KW_IF_COND},
    {"else", TOK_KW_ELSE_COND},
    {"while", TOK_KW_WHILE_COND},
    {"true", TOK_KW_TRUE},
    {"false", TOK_KW_FALSE},
    {"void", TOK_KW_VOID},
    {"return", TOK_KW_RETURN},
};

const char *token_kind_name(TokenKind kind) {
    switch(kind) {
        case TOK_EOF:
            return "end of file";
        case TOK_INT_LITERAL:
            return "integer literal";
        case TOK_IDENT:
            return "identifier";
        case TOK_KW_INT:
            return "'int'";
        case TOK_KW_BOOLEAN:
            return "'bool'";
        case TOK_KW_IF_COND:
            return "'if'";
        case TOK_KW_ELSE_COND:
            return "'else'";
        case TOK_KW_WHILE_COND:
            return "'while'";
        case TOK_KW_TRUE:
            return "'true'";
        case TOK_KW_FALSE:
            return "'false'";
        case TOK_KW_VOID:
            return "'void'";
        case TOK_KW_RETURN:
            return "'return'";
        case TOK_LPAREN:
            return "'('";
        case TOK_RPAREN:
            return "')'";
        case TOK_LBRACE:
            return "'{'";
        case TOK_RBRACE:
            return "'}'";
        case TOK_COMMA:
            return "','";
        case TOK_SEMICOLON:
            return "';'";
        case TOK_PLUS:
            return "'+'";
        case TOK_MINUS:
            return "'-'";
        case TOK_ASTERISK:
            return "'*'";
        case TOK_SLASH:
            return "'/'";
        case TOK_PERCENT:
            return "'%'";
        case TOK_EXCLAMATION:
            return "'!'";
        case TOK_DOUBLE_AND:
            return "'&&'";
        case TOK_DOUBLE_PIPE:
            return "'||'";
        case TOK_ASSIGN:
            return "'='";
        case TOK_EQUAL:
            return "'=='";
        case TOK_NOT_EQUAL:
            return "'!='";
        case TOK_LESS:
            return "'<'";
        case TOK_LESS_EQUAL:
            return "'<='";
        case TOK_BIGGER:
            return "'>'";
        case TOK_BIGGER_EQUAL:
            return "'>='";
    }
    return "?";
}

/* 렉서 타입. 렉서가 읽고 있는 위치를 표현함. */
typedef struct {
    /* 소스 */
    StringSlice src;
    /* 오프셋 */
    size_t offset;
    /* 행 */
    size_t line;
    /* 열 */
    size_t column;
} Lexer;

/* 끝인지 여부 */
static bool at_end(const Lexer *lx) {
    return lx->offset >= lx->src.length;
}

/* 현재 문자 */
static char current(const Lexer *lx) {
    return lx->src.data[lx->offset];
}

/* (diag.h 내에 정의된 SourcePos 타입으로) Lexer가 소스코드 내 가리키는 대상 위치 반환 */
static SourcePos here(const Lexer *lx) {
    return (SourcePos){ lx-> offset, lx->line, lx->column };
}

/* 소스코드에서 한글자 전진 */
static void step(Lexer *lx) {
    /* 줄바꿈인 경우 line수도 증가 */
    if (current(lx) == '\n') {
        lx->line += 1;
        lx->column = 1;
    } else {
        lx->column += 1;
    }
    lx->offset += 1;
}

/* 입력이 남아 있고 지금 글자가 c이면, 그 글자를 소비하고 true를 돌려준다.
   아니면 아무것도 소비하지 않고 false를 돌려준다. */
static bool match(Lexer *lx, char c) {
    if (!at_end(lx) && current(lx) == c) {
        step(lx);
        return true;
    }
    return false;
}

/* 숫자인가? */
static bool is_digit(char c) {
    return c >= '0' && c <= '9';
}

/* 식별자로 올 수 있는 시작 문자인가? */
static bool is_ident_start(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

/* 식별자를 구성할 수 있는 문자인가? */
static bool is_ident_rest(char c) {
    return is_ident_start(c) || is_digit(c);
}

/* 키워드인지 식별자인지 확인 */
static TokenKind keyword_or_ident(StringSlice text) {
    size_t len = sizeof token_keyword_to_kind / sizeof token_keyword_to_kind[0];
    for (size_t i = 0; i < len; i++) {
        if (slice_eq(text, slice_from_cstr(token_keyword_to_kind[i].word))) {
            return token_keyword_to_kind[i].kind;
        }
    }
    return TOK_IDENT;
}
/* 한줄주석 스킵 */
static void skip_line_comment(Lexer *lx) {
    // 개행 만날때까지 소비
    while (!at_end(lx) && current(lx) != '\n') {
        step(lx);
    }
}

/* 블록주석 스킵. 닫는 기호를 찾으면 true, 입력이 끝나면 false */
static bool skip_block_comment(Lexer *lx) {
    while (true) {
        if (at_end(lx)) {
            /* 개행 닫히지 않은 상태로 EOF */
            return false;
        } else if (current(lx) == '*') {
            step(lx);
            /* * 다음 / 인 경우 완결처리 */
            if (match(lx, '/')) {
                return true;
            }
        } else {
            step(lx);
        }
    }
    return true;
}

/* 한글자 이상의 문자 종류 식별 */
static bool multiple_char_kind(char c, TokenKind *kind, Lexer *lx) {
    switch (c) {
        case '&':
            step(lx);
            if (match(lx, '&')) {
                *kind = TOK_DOUBLE_AND;
                return true;
            }
            return false;
        case '|':
            step(lx);
            if (match(lx, '|')) {
                *kind = TOK_DOUBLE_PIPE;
                return true;
            }
            return false;
        case '=':
            step(lx);
            *kind = match(lx, '=') ? TOK_EQUAL : TOK_ASSIGN;
            return true;
        case '!':
            step(lx);
            *kind = match(lx, '=') ? TOK_NOT_EQUAL : TOK_EXCLAMATION;
            return true;
        case '<':
            step(lx);
            *kind = match(lx, '=') ? TOK_LESS_EQUAL : TOK_LESS;
            return true;
        case '>':
            step(lx);
            *kind = match(lx, '=') ? TOK_BIGGER_EQUAL : TOK_BIGGER;
            return true;
        default:
            return false;
    }
}

/* 한글자 문자 종류 식별 */
static bool single_char_kind(char c, TokenKind *kind) {
    switch (c) {
        case '(':
            *kind = TOK_LPAREN;
            return true;
        case ')':
            *kind = TOK_RPAREN;
            return true;
        case '{':
            *kind = TOK_LBRACE;
            return true;
        case '}':
            *kind = TOK_RBRACE;
            return true;
        case ';':
            *kind = TOK_SEMICOLON;
            return true;
        case '+':
            *kind = TOK_PLUS;
            return true;
        case '-':
            *kind = TOK_MINUS;
            return true;
        case '*':
            *kind = TOK_ASTERISK;
            return true;
        case '%':
            *kind = TOK_PERCENT;
            return true;
        case ',':
            *kind = TOK_COMMA;
            return true;
        default:
            return false;
    }
}

bool lex(StringSlice source, DynArray *tokens, Diag *diag) {
    /* 행, 열 1, 소스코드 오프셋 0 */
    Lexer lx = { source, 0, 1, 1 };
    /* 소스코드 다 읽을 떄까지 반복 */
    while (!at_end(&lx)) {
        /* 현재 가리키는 문자 하나 가져옴. */
        char c = current(&lx);
        SourcePos start = here(&lx);
        Token t = { TOK_EOF, { NULL, 0 }, start, 0 };

        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            /* 공백, 탭 등은 무시하고 넘김 */
            step(&lx);
            continue;
        } else if (c == '/') {
            /* / 연산자일시 식별. 또는 주석일시 넘김 */
            step(&lx);
            t.kind = TOK_SLASH;
            if (match(&lx, '/')) {
                skip_line_comment(&lx);
                continue;
            }
            if (match(&lx, '*')) {
                if (!skip_block_comment(&lx)) {
                    diag_error(diag, STAGE_LEX, start, "주석 닫히지 않음");
                    return false;
                }
                continue;
            }
        } else if (is_digit(c)) {
            /* 숫자인 경우 식별자를 구성하는 문자를 끝날때까지 읽음. 숫자가 아닌 경우는 이후 판단. */
            while (!at_end(&lx) && is_ident_rest(current(&lx))) {
                step(&lx);
            }
            t.kind = TOK_INT_LITERAL;
        } else if (is_ident_start(c)) {
            /* 식별자인 경우 식별자를 구성하는 문자열 끝날때까지 읽음 */
            while (!at_end(&lx) && is_ident_rest(current(&lx))) {
                step(&lx);
            }
            t.kind = TOK_IDENT;
        } else if (multiple_char_kind(c, &t.kind, &lx)) {
            /* 한글자 이상의 문자열 식별 */
        } else if (single_char_kind(c, &t.kind)) {
            /* 공백, 숫자, 식별자가 아닌 경우 그 외 문자 식별 */
            step(&lx);
        } else if (isprint((unsigned char)c)) {
            /* 화면에 출력 가능한 문자인지 확인 */
            diag_error(diag, STAGE_LEX, start, "unexpected character '%c'", c);
            return false;
        } else {
            /* 그 외 미정의 */
            diag_error(diag, STAGE_LEX, start, "unexpected byte 0x%02x", (unsigned)(unsigned char)c);
            return false;
        }

        /* 위 과정에서 읽어온 코드의 텍스트를 StringSlice로 추출 */
        t.text = (StringSlice){ source.data + start.offset, lx.offset - start.offset };
        if (t.kind == TOK_IDENT) {
            /* 읽은 토큰이 식별자라면 키워드에 속하는지 확인해서, kind만 바꿈. */
            t.kind = keyword_or_ident(t.text);
        }
        if (t.kind == TOK_INT_LITERAL && !slice_parse_i64(t.text, &t.value)) {
            /* 정수 리터럴이 파싱 가능한지 체크 */
            diag_error(diag, STAGE_LEX, start, "integer literal is too large or not an integer");
            return false;
        }
        if (!da_push(tokens, &t)) {
            /* OOM 발생 체크 */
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
