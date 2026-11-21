/* 제공물. 4단원 실습 src/symbol_dfa.c의 테스트.
   각 검사는 src/symbol_dfa.h의 계약 문장에 대응한다.
   토큰 종류는 token_kind_name의 문자열로 비교하므로 TokenKind의 이름은 자유다. */
#include <string.h>

#include "test_runner.h"
#include "../src/symbol_dfa.h"

/* input에서 길이 length짜리 토큰 name을 찾아야 한다. length가 0이면 못 찾아야 한다. */
static void expect_match(const char *input, size_t length, const char *name) {
    StringSlice in = slice_from_cstr(input);
    TokenKind kind = TOK_EOF;
    size_t got = symbol_dfa_match(in, &kind);
    if (got != length) {
        printf("FAIL \"%s\": length %zu, expected %zu\n", input, got, length);
        test_failures += 1;
        return;
    }
    if (length == 0) {
        if (kind != TOK_EOF) {
            printf("FAIL \"%s\": *kind was changed although nothing matched\n", input);
            test_failures += 1;
        }
        return;
    }
    if (strcmp(token_kind_name(kind), name) != 0) {
        printf("FAIL \"%s\": kind %s, expected %s\n", input, token_kind_name(kind), name);
        test_failures += 1;
    }
}

int main(void) {
    /* 한 글자 토큰 */
    expect_match("<", 1, "'<'");
    expect_match(">", 1, "'>'");
    expect_match("=", 1, "'='");
    expect_match("!", 1, "'!'");

    /* 두 글자 토큰 */
    expect_match("<=", 2, "'<='");
    expect_match(">=", 2, "'>='");
    expect_match("==", 2, "'=='");
    expect_match("!=", 2, "'!='");
    expect_match("&&", 2, "'&&'");
    expect_match("||", 2, "'||'");

    /* 최장 일치: 더 긴 토큰이 되면 긴 쪽, 안 되면 짧은 쪽 */
    expect_match("<=x", 2, "'<='");
    expect_match("<x", 1, "'<'");
    expect_match("<<", 1, "'<'");
    expect_match("===", 2, "'=='");
    expect_match("=!", 1, "'='");
    expect_match("!==", 2, "'!='");
    expect_match("!!", 1, "'!'");
    expect_match(">>=", 1, "'>'");
    expect_match("&&&", 2, "'&&'");
    expect_match("||=", 2, "'||'");

    /* 대상 토큰으로 시작하지 않는 입력 */
    expect_match("", 0, "");
    expect_match("x", 0, "");
    expect_match("x<=", 0, "");
    expect_match("+", 0, "");

    /* 단독 '&'와 '|'는 토큰이 아니다: 수락 상태를 한 번도 지나지 않는다 */
    expect_match("&", 0, "");
    expect_match("|", 0, "");
    expect_match("&x", 0, "");
    expect_match("&|", 0, "");
    expect_match("|&", 0, "");

    /* input.length를 넘어서 읽지 않는다: "<="의 앞 한 글자만 넘긴다 */
    {
        StringSlice one = { "<=", 1 };
        TokenKind kind = TOK_EOF;
        CHECK(symbol_dfa_match(one, &kind) == 1);
        CHECK(strcmp(token_kind_name(kind), "'<'") == 0);
    }
    {
        StringSlice one = { "&&", 1 };
        TokenKind kind = TOK_EOF;
        CHECK(symbol_dfa_match(one, &kind) == 0);
    }

    return test_summary();
}
