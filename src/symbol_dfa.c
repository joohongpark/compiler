#include "symbol_dfa.h"

/* 문자 (<, =, &, 기타), 표의 행렬 번호용 */
typedef enum { C_LT, C_EQ, C_AND, C_OTHER, C_COUNT } CharClass;

/* DFA 상태 (시작, <, <=, =, ==), 표의 행렬 번호용 */
typedef enum { S_START, S_LT, S_LE, S_ASSIGN, S_EQ, S_AND1, S_AND2, S_COUNT } State;

#define NO_STATE (-1)


static CharClass class_of(char c) {
    switch (c) {
        case '<':
            return C_LT;
        case '=':
            return C_EQ;
        case '&':
            return C_AND;
        default:
            return C_OTHER;
    }
}

/* next_state[상태][문자 묶음] = 다음 상태 */
static const int next_state[S_COUNT][C_COUNT] = {
    /*              '<'       '='       '&'       그 밖    */
    [S_START]  = { S_LT,     S_ASSIGN,  S_AND1,   NO_STATE },
    [S_LT]     = { NO_STATE, S_LE,      NO_STATE, NO_STATE },
    [S_LE]     = { NO_STATE, NO_STATE,  NO_STATE, NO_STATE },
    [S_ASSIGN] = { NO_STATE, S_EQ,      NO_STATE, NO_STATE },
    [S_EQ]     = { NO_STATE, NO_STATE,  NO_STATE, NO_STATE },
    [S_AND1]   = { NO_STATE, NO_STATE,  S_AND2,   NO_STATE },
    [S_AND2]   = { NO_STATE, NO_STATE,  NO_STATE, NO_STATE },
};

/* 수락 상태이면 그 상태가 뜻하는 토큰 종류. 수락 상태가 아니면 TOK_EOF */
static const TokenKind accept_kind[S_COUNT] = {
    [S_START]  = TOK_EOF,
    [S_LT]     = TOK_LESS,
    [S_LE]     = TOK_LESS_EQUAL,
    [S_ASSIGN] = TOK_ASSIGN,
    [S_EQ]     = TOK_EQUAL,
    [S_AND1]   = TOK_EOF,
    [S_AND2]   = TOK_DOUBLE_AND,
};

size_t symbol_dfa_match(StringSlice input, TokenKind *kind) {
    int state = S_START;
    size_t last_accept_length = 0;
    for (size_t i = 0; i < input.length; i++) {
        int next = next_state[state][class_of(input.data[i])];
        if (next == NO_STATE) {
            break;
        }
        state = next;
        if (accept_kind[state] != TOK_EOF) {
            last_accept_length = i + 1;
            *kind = accept_kind[state];
        }
    }
    return last_accept_length;
}