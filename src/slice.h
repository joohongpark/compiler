#ifndef SLICE_H
#define SLICE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* 소유하지 않는 문자열 뷰. data가 가리키는 저장 공간은 다른 누군가의 것이며,
   슬라이스는 그 공간의 수명에 의존한다. NUL 종료를 가정하지 않는다. */
typedef struct {
    const char *data;
    size_t length;
} StringSlice;

/* NUL 종료 문자열 s 전체를 빌린다. data는 s 자신, length는 strlen(s).
   반환 슬라이스는 s가 살아 있는 동안만 유효하다. s가 지역 배열이면 그 블록을
   벗어나는 순간, 힙이면 free 이후 무효다. 해제 책임은 s의 소유자에게 있다. */
StringSlice slice_from_cstr(const char *s);

/* 길이가 같고 모든 바이트가 같을 때만 true. 둘 다 길이 0이면 data와 무관하게 true. */
bool slice_eq(StringSlice a, StringSlice b);

/* s의 처음 prefix.length 바이트가 prefix와 같으면 true. 빈 prefix는 항상 true. */
bool slice_starts_with(StringSlice s, StringSlice prefix);

/* s의 [start, start+length) 구간을 *out에 쓰고 true.
   *out은 s와 같은 저장 공간을 빌리므로 s의 원본과 수명이 같다.
   구간이 s를 벗어나면(start+length의 덧셈이 감기는 경우 포함) false이고
   *out은 건드리지 않는다. start == s.length, length == 0은 유효한 빈 구간이다. */
bool slice_sub(StringSlice s, size_t start, size_t length, StringSlice *out);

/* 십진 숫자 [0-9]만으로 된 길이 1 이상의 슬라이스를 int64_t로 바꿔 *out에 쓰고 true.
   값 범위는 Mini-C INT_LITERAL과 같다(0..INT64_MAX, LANGUAGE.md 3절). 선행 0은 허용.
   빈 슬라이스, 부호, 숫자 아닌 문자, INT64_MAX 초과는 false이고 *out은 건드리지 않는다. */
bool slice_parse_i64(StringSlice s, int64_t *out);

#endif
