/* 1단원 스텁. units/01-return-2.md의 풀이 예제를 따라 채운다. */
#include "lexer.h"

const char *token_kind_name(TokenKind kind) {
    (void)kind;
    return "?";
}

bool lex(StringSlice source, DynArray *tokens, Diag *diag) {
    (void)source;
    (void)tokens;
    (void)diag;
    return false;
}
