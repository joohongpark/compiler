#include <string.h>

#include "slice.h"

StringSlice slice_from_cstr(const char *s) {
    size_t s_len = strlen(s);
    return (StringSlice) {
        .data = s,
        .length = s_len
    };
}

bool slice_eq(StringSlice a, StringSlice b) {
    size_t idx = 0;
    if (a.length != b.length) {
        return false;
    }
    while (idx < a.length && idx < b.length) {
        if (a.data[idx] == b.data[idx]) {
            idx++;
        } else {
            return false;
        }
    }
    return true;
}

bool slice_starts_with(StringSlice s, StringSlice prefix) {
    size_t idx = 0;
    if (s.length < prefix.length) {
        return false;
    }
    while (idx < prefix.length) {
        if (s.data[idx] == prefix.data[idx]) {
            idx++;
        } else {
            return false;
        }
    }
    return true;
}

bool slice_sub(StringSlice s, size_t start, size_t length, StringSlice *out) {
    if (s.length < length || s.length - length < start) {
        return false;
    }
    out->length = length;
    out->data = s.data + start;
    return true;
}

bool slice_parse_i64(StringSlice s, int64_t *out) {
    int64_t val = 0;
    if (s.length == 0) {
        return false;
    }
    for (size_t i = 0; i < s.length; i++) {
        char c = s.data[i];
        char d = c - '0';
        if (0 > d || 9 < d) {
            return false;
        }
        if (val > INT64_MAX / 10) {
            return false;
        }
        if (val == (INT64_MAX / 10)) {
            if (d > INT64_MAX % 10) {
                return false;
            }
        }
        val = val * 10 + d;
    }
    *out = val;
    return true;
}