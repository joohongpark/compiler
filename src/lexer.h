#ifndef LEXER_H
#define LEXER_H

#include <stdbool.h>
#include <stdint.h>

#include "diag.h"
#include "dynarray.h"
#include "slice.h"

/* 토큰 종류. TOK_ 접두어와 각 이름은 이 프로젝트가 붙인 이름이며 표준 용어가 아니다.
   단원이 진행되면 종류가 늘어난다. */
typedef enum {
    /* EOF */
    TOK_EOF,
    /* 리터럴 */
    TOK_INT_LITERAL,
    /* 식별자 */
    TOK_IDENT,
    /* 키워드 */
    TOK_KW_INT,
    TOK_KW_BOOLEAN,
    TOK_KW_IF_COND,
    TOK_KW_ELSE_COND,
    TOK_KW_WHILE_COND,
    TOK_KW_TRUE,
    TOK_KW_FALSE,
    TOK_KW_VOID,
    TOK_KW_RETURN,
    /* 기호 */
    TOK_LPAREN,
    TOK_RPAREN,
    TOK_LBRACE,
    TOK_RBRACE,
    TOK_COMMA,
    TOK_SEMICOLON,
    TOK_PLUS,
    TOK_MINUS,
    TOK_ASTERISK,
    TOK_SLASH,
    TOK_PERCENT,
    TOK_EXCLAMATION,
    TOK_DOUBLE_AND,
    TOK_DOUBLE_PIPE,
    TOK_ASSIGN,
    TOK_EQUAL,
    TOK_NOT_EQUAL,
    TOK_LESS,
    TOK_LESS_EQUAL,
    TOK_BIGGER,
    TOK_BIGGER_EQUAL,
} TokenKind;

typedef struct {
    TokenKind kind;
    StringSlice text;   /* 소스 버퍼 안의 이 토큰 글자들을 빌린다. TOK_EOF는 길이 0 */
    SourcePos pos;      /* 첫 글자의 위치. TOK_EOF는 입력 끝 바로 다음 위치 */
    int64_t value;      /* TOK_INT_LITERAL일 때만 의미가 있다 */
} Token;

/* source 전체를 토큰으로 나눠 tokens 끝에 차례로 추가한다.
   tokens는 호출자가 da_init(tokens, sizeof(Token))으로 준비한다.
   성공하면 true이고 마지막 원소는 TOK_EOF다.
   토큰 text는 source의 저장 공간을 빌리므로 source보다 오래 쓸 수 없다.
   잘못된 입력을 만나면 diag에 STAGE_LEX로 보고하고 false. */
bool lex(StringSlice source, DynArray *tokens, Diag *diag);

/* 진단과 덤프에 쓰는 이름. 예: TOK_SEMICOLON -> "';'" */
const char *token_kind_name(TokenKind kind);

#endif
