/* 과제 A 테스트 스위트. 각 테스트는 assignments/01-c-foundations.md의
   계약 문장 하나에 대응한다. 전부 통과하는 것이 과제 A의 완료 기준이다. */
#include <stdint.h>
#include <string.h>

#include "test_runner.h"
#include "../src/slice.h"

/* ---- slice_from_cstr ---- */

static void from_cstr_borrows_whole_string(void) {
    const char *s = "return";
    StringSlice v = slice_from_cstr(s);
    CHECK(v.data == s);
    CHECK(v.length == 6);
}

static void from_cstr_empty_string(void) {
    StringSlice v = slice_from_cstr("");
    CHECK(v.length == 0);
}

/* ---- slice_eq ---- */

static void eq_same_bytes_same_length(void) {
    StringSlice a = { "answer", 6 }, b = { "answer", 6 };
    CHECK(slice_eq(a, b));
}

static void eq_same_length_different_byte(void) {
    StringSlice a = { "answer", 6 }, b = { "answEr", 6 };
    CHECK(!slice_eq(a, b));
}

static void eq_prefix_is_not_equal(void) {
    /* 계약: 길이가 다르면 한쪽이 접두사여도 false */
    StringSlice a = { "foo", 3 }, b = { "fo", 2 };
    CHECK(!slice_eq(a, b));
    CHECK(!slice_eq(b, a));
}

static void eq_both_empty_ignores_data_pointer(void) {
    StringSlice a = { "", 0 }, b = { "x", 0 };
    CHECK(slice_eq(a, b));
}

/* ---- slice_starts_with ---- */

static void starts_with_true_and_false(void) {
    StringSlice s = { "return", 6 };
    StringSlice re = { "re", 2 }, ra = { "ra", 2 };
    CHECK(slice_starts_with(s, re));
    CHECK(!slice_starts_with(s, ra));
}

static void starts_with_prefix_longer_than_s(void) {
    /* 계약: prefix가 s보다 길면 false (범위 밖을 읽지 않아야 한다) */
    StringSlice s = { "re", 2 }, p = { "ret", 3 };
    CHECK(!slice_starts_with(s, p));
}

static void starts_with_empty_prefix(void) {
    StringSlice s = { "foo", 3 }, empty = { "", 0 };
    StringSlice empty_s = { "", 0 };
    CHECK(slice_starts_with(s, empty));
    CHECK(slice_starts_with(empty_s, empty));
}

static void starts_with_equal_slices(void) {
    StringSlice a = { "int", 3 }, b = { "int", 3 };
    CHECK(slice_starts_with(a, b));
}

/* ---- slice_sub ---- */

static void sub_middle_range(void) {
    StringSlice s = { "return answer;", 14 };
    StringSlice out = { NULL, 0 };
    CHECK(slice_sub(s, 7, 6, &out));
    CHECK(out.data == s.data + 7);
    CHECK(out.length == 6);
    CHECK(memcmp(out.data, "answer", 6) == 0);
}

static void sub_empty_tail_is_valid(void) {
    /* 계약: start == s.length, length == 0은 유효한 빈 구간 */
    StringSlice s = { "abc", 3 };
    StringSlice out = { NULL, 99 };
    CHECK(slice_sub(s, 3, 0, &out));
    CHECK(out.length == 0);
}

static void sub_out_of_range_leaves_out_untouched(void) {
    StringSlice s = { "abc", 3 };
    const char *sentinel = "sentinel";
    StringSlice out = { sentinel, 8 };
    CHECK(!slice_sub(s, 1, 3, &out));
    CHECK(out.data == sentinel);
    CHECK(out.length == 8);
}

static void sub_start_beyond_length(void) {
    StringSlice s = { "abc", 3 };
    StringSlice out = { NULL, 0 };
    CHECK(!slice_sub(s, 4, 0, &out));
}

static void sub_rejects_size_t_wraparound(void) {
    /* 계약: start + length가 size_t에서 감기는 경우도 false */
    StringSlice s = { "abc", 3 };
    const char *sentinel = "sentinel";
    StringSlice out = { sentinel, 8 };
    CHECK(!slice_sub(s, 2, SIZE_MAX - 1, &out));
    CHECK(out.data == sentinel);
}

/* ---- slice_parse_i64 ---- */

static bool parse(const char *text) {
    int64_t unused;
    return slice_parse_i64(slice_from_cstr(text), &unused);
}

static void parse_simple_values(void) {
    int64_t v = -1;
    CHECK(slice_parse_i64(slice_from_cstr("0"), &v));
    CHECK(v == 0);
    CHECK(slice_parse_i64(slice_from_cstr("42"), &v));
    CHECK(v == 42);
}

static void parse_leading_zeros_allowed(void) {
    int64_t v = -1;
    CHECK(slice_parse_i64(slice_from_cstr("007"), &v));
    CHECK(v == 7);
}

static void parse_int64_max_boundary(void) {
    int64_t v = 0;
    CHECK(slice_parse_i64(slice_from_cstr("9223372036854775807"), &v));
    CHECK(v == INT64_MAX);
}

static void parse_rejects_int64_max_plus_one(void) {
    CHECK(!parse("9223372036854775808"));
}

static void parse_rejects_twenty_digits(void) {
    CHECK(!parse("99999999999999999999"));
}

static void parse_rejects_empty(void) {
    CHECK(!parse(""));
}

static void parse_rejects_sign(void) {
    /* 계약: 부호는 리터럴의 일부가 아니다 */
    CHECK(!parse("-5"));
    CHECK(!parse("+5"));
}

static void parse_rejects_non_digit_anywhere(void) {
    CHECK(!parse("12a"));
    CHECK(!parse(" 12"));
    CHECK(!parse("1 2"));
}

static void parse_failure_leaves_out_untouched(void) {
    int64_t v = 12345;
    CHECK(!slice_parse_i64(slice_from_cstr("12a"), &v));
    CHECK(v == 12345);
    CHECK(!slice_parse_i64(slice_from_cstr("9223372036854775808"), &v));
    CHECK(v == 12345);
}

int main(void) {
    from_cstr_borrows_whole_string();
    from_cstr_empty_string();

    eq_same_bytes_same_length();
    eq_same_length_different_byte();
    eq_prefix_is_not_equal();
    eq_both_empty_ignores_data_pointer();

    starts_with_true_and_false();
    starts_with_prefix_longer_than_s();
    starts_with_empty_prefix();
    starts_with_equal_slices();

    sub_middle_range();
    sub_empty_tail_is_valid();
    sub_out_of_range_leaves_out_untouched();
    sub_start_beyond_length();
    sub_rejects_size_t_wraparound();

    parse_simple_values();
    parse_leading_zeros_allowed();
    parse_int64_max_boundary();
    parse_rejects_int64_max_plus_one();
    parse_rejects_twenty_digits();
    parse_rejects_empty();
    parse_rejects_sign();
    parse_rejects_non_digit_anywhere();
    parse_failure_leaves_out_untouched();

    return test_summary();
}
