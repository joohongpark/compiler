/* 제공물. 진단 출력 형식을 한곳에 고정한다. */
#include <stdarg.h>
#include <stdio.h>

#include "diag.h"

static const char *stage_name(Stage stage) {
    switch (stage) {
    case STAGE_LEX:
        return "lex";
    case STAGE_PARSE:
        return "parse";
    case STAGE_TYPE:
        return "type";
    }
    return "?";
}

void diag_init(Diag *d, const char *path) {
    d->path = path;
    d->error_count = 0;
}

void diag_error(Diag *d, Stage stage, SourcePos pos, const char *fmt, ...) {
    va_list args;
    fprintf(stderr, "%s:%zu:%zu: error[%s]: ", d->path, pos.line, pos.column, stage_name(stage));
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fputc('\n', stderr);
    d->error_count += 1;
}
